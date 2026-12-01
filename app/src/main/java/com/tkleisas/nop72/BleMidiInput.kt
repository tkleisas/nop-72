package com.tkleisas.nop72

import android.Manifest
import android.bluetooth.BluetoothAdapter
import android.bluetooth.BluetoothDevice
import android.bluetooth.BluetoothGatt
import android.bluetooth.BluetoothGattCallback
import android.bluetooth.BluetoothGattCharacteristic
import android.bluetooth.BluetoothGattDescriptor
import android.bluetooth.BluetoothManager
import android.bluetooth.BluetoothProfile
import android.bluetooth.le.ScanCallback
import android.bluetooth.le.ScanFilter
import android.bluetooth.le.ScanResult
import android.bluetooth.le.ScanSettings
import android.content.Context
import android.content.pm.PackageManager
import android.os.Build
import android.os.Handler
import android.os.Looper
import android.os.ParcelUuid
import androidx.annotation.RequiresApi
import androidx.core.content.ContextCompat
import java.util.UUID

/** BLE-MIDI GATT transport. Connects to the first device advertising the
 *  standard BLE-MIDI service after an explicit user-initiated scan. */
class BleMidiInput(context: Context, private val native: Native) {
    private val appContext = context.applicationContext
    private val handler = Handler(Looper.getMainLooper())
    private val bluetoothManager =
        appContext.getSystemService(Context.BLUETOOTH_SERVICE) as? BluetoothManager

    private var running = false
    private var gatt: BluetoothGatt? = null
    private var onNote: ((Int, Boolean) -> Unit)? = null
    private var onStatus: ((String) -> Unit)? = null
    private var onAllNotesOff: (() -> Unit)? = null

    private val midiParser = MidiMessageParser(object : MidiMessageParser.Listener {
        override fun noteOn(note: Int, velocity: Float) {
            handler.post {
                native.noteOn(note, velocity)
                onNote?.invoke(note, true)
            }
        }

        override fun noteOff(note: Int) {
            handler.post {
                native.noteOff(note)
                onNote?.invoke(note, false)
            }
        }

        override fun allNotesOff() {
            handler.post {
                native.allNotesOff()
                onAllNotesOff?.invoke()
            }
        }
    })
    private val packetParser = BleMidiPacketParser(midiParser)

    private val scanTimeout = Runnable {
        if (running && gatt == null) {
            stopScan()
            onStatus?.invoke("NO BLE MIDI DEVICE")
            running = false
        }
    }

    private val scanCallback = object : ScanCallback() {
        override fun onScanResult(callbackType: Int, result: ScanResult) {
            if (!running || gatt != null) return
            val device = result.device ?: return
            stopScan()
            handler.removeCallbacks(scanTimeout)
            connect(device)
        }

        override fun onScanFailed(errorCode: Int) {
            stopScan()
            running = false
            onStatus?.invoke("BLE SCAN FAILED")
        }
    }

    private val gattCallback = object : BluetoothGattCallback() {
        override fun onConnectionStateChange(
            connection: BluetoothGatt, status: Int, newState: Int
        ) {
            if (!running) {
                connection.close()
                return
            }
            if (status == BluetoothGatt.GATT_SUCCESS &&
                newState == BluetoothProfile.STATE_CONNECTED) {
                connection.requestMtu(247)
                connection.discoverServices()
                onStatus?.invoke("BLE MIDI CONNECTED")
            } else if (newState == BluetoothProfile.STATE_DISCONNECTED) {
                connection.close()
                if (gatt === connection) gatt = null
                running = false
                onStatus?.invoke("BLE MIDI DISCONNECTED")
            }
        }

        override fun onServicesDiscovered(
            connection: BluetoothGatt, status: Int
        ) {
            if (!running || status != BluetoothGatt.GATT_SUCCESS) return
            val service = connection.getService(SERVICE_UUID) ?: run {
                onStatus?.invoke("NO BLE MIDI SERVICE")
                connection.disconnect()
                return
            }
            val characteristic =
                service.getCharacteristic(CHARACTERISTIC_UUID) ?: run {
                    onStatus?.invoke("NO BLE MIDI CHARACTERISTIC")
                    connection.disconnect()
                    return
                }
            connection.setCharacteristicNotification(characteristic, true)
            val descriptor = characteristic.getDescriptor(CCCD_UUID)
            if (descriptor == null) {
                onStatus?.invoke("BLE MIDI NOTIFY FAILED")
                connection.disconnect()
                return
            }
            if (Build.VERSION.SDK_INT >= 33) {
                connection.writeDescriptor(
                    descriptor,
                    BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE)
            } else {
                @Suppress("DEPRECATION")
                descriptor.value = BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE
                @Suppress("DEPRECATION")
                connection.writeDescriptor(descriptor)
            }
        }

        override fun onDescriptorWrite(
            connection: BluetoothGatt,
            descriptor: BluetoothGattDescriptor,
            status: Int
        ) {
            if (!running) return
            if (status == BluetoothGatt.GATT_SUCCESS) {
                gatt = connection
                val name = try {
                    connection.device.name ?: "BLE DEVICE"
                } catch (_: SecurityException) {
                    "BLE DEVICE"
                }
                onStatus?.invoke("BLE MIDI: $name")
            } else {
                onStatus?.invoke("BLE MIDI NOTIFY FAILED")
            }
        }

        @Deprecated("Deprecated in Java")
        override fun onCharacteristicChanged(
            connection: BluetoothGatt,
            characteristic: BluetoothGattCharacteristic
        ) {
            @Suppress("DEPRECATION")
            val value = characteristic.value ?: return
            if (characteristic.uuid == CHARACTERISTIC_UUID) {
                packetParser.feed(value)
            }
        }

        @RequiresApi(33)
        override fun onCharacteristicChanged(
            connection: BluetoothGatt,
            characteristic: BluetoothGattCharacteristic,
            value: ByteArray
        ) {
            if (characteristic.uuid == CHARACTERISTIC_UUID) {
                packetParser.feed(value)
            }
        }
    }

    fun start(
        onNote: (Int, Boolean) -> Unit,
        onStatus: (String) -> Unit,
        onAllNotesOff: () -> Unit,
    ): Boolean {
        if (running) return true
        if (!hasPermissions()) {
            onStatus("BLUETOOTH PERMISSION REQUIRED")
            return false
        }
        val adapter = bluetoothManager?.adapter
        if (adapter == null || !adapter.isEnabled) {
            onStatus("BLUETOOTH OFF")
            return false
        }
        val scanner = adapter.bluetoothLeScanner ?: run {
            onStatus("BLE SCANNER UNAVAILABLE")
            return false
        }
        this.onNote = onNote
        this.onStatus = onStatus
        this.onAllNotesOff = onAllNotesOff
        running = true
        val filter = ScanFilter.Builder()
            .setServiceUuid(ParcelUuid(SERVICE_UUID))
            .build()
        val settings = ScanSettings.Builder()
            .setScanMode(ScanSettings.SCAN_MODE_LOW_LATENCY)
            .build()
        try {
            scanner.startScan(listOf(filter), settings, scanCallback)
        } catch (_: SecurityException) {
            running = false
            onStatus("BLUETOOTH PERMISSION REQUIRED")
            return false
        }
        handler.postDelayed(scanTimeout, 15000)
        onStatus("SCANNING BLE MIDI")
        return true
    }

    fun stop() {
        running = false
        handler.removeCallbacks(scanTimeout)
        stopScan()
        midiParser.releaseAll()
        midiParser.reset()
        try {
            gatt?.disconnect()
        } catch (_: SecurityException) {
        }
        try {
            gatt?.close()
        } catch (_: SecurityException) {
        }
        gatt = null
        onNote = null
        onStatus = null
        onAllNotesOff = null
    }

    private fun stopScan() {
        val adapter = bluetoothManager?.adapter ?: return
        try {
            adapter.bluetoothLeScanner?.stopScan(scanCallback)
        } catch (_: SecurityException) {
        }
    }

    private fun connect(device: BluetoothDevice) {
        onStatus?.invoke("CONNECTING BLE MIDI")
        try {
            gatt = device.connectGatt(
                appContext, false, gattCallback,
                BluetoothDevice.TRANSPORT_LE)
        } catch (_: SecurityException) {
            onStatus?.invoke("BLUETOOTH PERMISSION REQUIRED")
            running = false
        }
    }

    private fun hasPermissions(): Boolean {
        return if (Build.VERSION.SDK_INT >= 31) {
            ContextCompat.checkSelfPermission(
                appContext, Manifest.permission.BLUETOOTH_SCAN) ==
                PackageManager.PERMISSION_GRANTED &&
                ContextCompat.checkSelfPermission(
                    appContext, Manifest.permission.BLUETOOTH_CONNECT) ==
                PackageManager.PERMISSION_GRANTED
        } else {
            ContextCompat.checkSelfPermission(
                appContext, Manifest.permission.ACCESS_FINE_LOCATION) ==
                PackageManager.PERMISSION_GRANTED
        }
    }

    companion object {
        val SERVICE_UUID: UUID =
            UUID.fromString("03B80E5A-EDE8-4B33-A751-6CE34EC4C700")
        val CHARACTERISTIC_UUID: UUID =
            UUID.fromString("7772E5DB-3868-4112-A1A9-F2669D106BF3")
        val CCCD_UUID: UUID =
            UUID.fromString("00002902-0000-1000-8000-00805F9B34FB")
    }
}
