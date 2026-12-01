package com.tkleisas.nop72

import android.app.PendingIntent
import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.hardware.usb.UsbDevice
import android.hardware.usb.UsbManager
import android.media.midi.MidiDevice
import android.media.midi.MidiDeviceInfo
import android.media.midi.MidiManager
import android.media.midi.MidiOutputPort
import android.media.midi.MidiReceiver
import android.os.Handler
import android.os.Looper
import androidx.core.content.ContextCompat
import androidx.core.os.BundleCompat

/** USB / virtual MIDI input. Connects to the first available output port. */
class MidiInput(context: Context, private val native: Native) {
    private val appContext = context.applicationContext
    private val handler = Handler(Looper.getMainLooper())
    private val midiManager =
        appContext.getSystemService(Context.MIDI_SERVICE) as? MidiManager
    private val usbManager =
        appContext.getSystemService(Context.USB_SERVICE) as? UsbManager
    private val permissionAction = "${appContext.packageName}.USB_MIDI_PERMISSION"

    private var running = false
    private var device: MidiDevice? = null
    private var outputPort: MidiOutputPort? = null
    private var currentInfo: MidiDeviceInfo? = null
    private var pendingPermission = mutableMapOf<String, MidiDeviceInfo>()
    private val deniedPermission = mutableSetOf<String>()
    private var onNote: ((Int, Boolean) -> Unit)? = null
    private var onStatus: ((String) -> Unit)? = null
    private var onAllNotesOff: (() -> Unit)? = null

    private val parser = MidiMessageParser(object : MidiMessageParser.Listener {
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

    private val receiver = object : MidiReceiver() {
        override fun onSend(msg: ByteArray, offset: Int, count: Int,
                            timestamp: Long) {
            parser.feed(msg, offset, count)
        }

        override fun onFlush() {
            parser.reset()
        }
    }

    private val permissionReceiver = object : BroadcastReceiver() {
        override fun onReceive(context: Context, intent: Intent) {
            if (intent.action != permissionAction) return
            val extras = intent.extras ?: return
            val usb = BundleCompat.getParcelable(
                extras, UsbManager.EXTRA_DEVICE, UsbDevice::class.java)
                ?: return
            val info = pendingPermission.remove(usb.deviceName) ?: return
            if (intent.getBooleanExtra(
                    UsbManager.EXTRA_PERMISSION_GRANTED, false)) {
                open(info)
            } else {
                deniedPermission.add(usb.deviceName)
                onStatus?.invoke("MIDI PERMISSION DENIED")
            }
        }
    }

    private val deviceCallback = object : MidiManager.DeviceCallback() {
        override fun onDeviceAdded(device: MidiDeviceInfo) {
            if (device.outputPortCount > 0) connect(device)
        }

        override fun onDeviceRemoved(device: MidiDeviceInfo) {
            if (currentInfo?.id == device.id) {
                closeDevice()
                handler.post {
                    if (!running) return@post
                    for (info in midiManager?.devices ?: emptyArray()) {
                        if (info.outputPortCount > 0) {
                            connect(info)
                            break
                        }
                    }
                }
            }
        }
    }

    fun start(
        onNote: (Int, Boolean) -> Unit,
        onStatus: (String) -> Unit,
        onAllNotesOff: () -> Unit,
    ) {
        if (running || midiManager == null) return
        running = true
        this.onNote = onNote
        this.onStatus = onStatus
        this.onAllNotesOff = onAllNotesOff
        ContextCompat.registerReceiver(
            appContext, permissionReceiver,
            IntentFilter(permissionAction),
            ContextCompat.RECEIVER_NOT_EXPORTED)
        midiManager.registerDeviceCallback(deviceCallback, handler)
        for (info in midiManager.devices) {
            if (info.outputPortCount > 0) {
                connect(info)
                break
            }
        }
    }

    fun stop() {
        if (!running) return
        running = false
        parser.releaseAll()
        closeDevice()
        pendingPermission.clear()
        midiManager?.unregisterDeviceCallback(deviceCallback)
        try {
            appContext.unregisterReceiver(permissionReceiver)
        } catch (_: IllegalArgumentException) {
        }
        onNote = null
        onStatus = null
        onAllNotesOff = null
    }

    private fun connect(info: MidiDeviceInfo) {
        if (!running || currentInfo != null) return
        val usb = BundleCompat.getParcelable(
            info.properties, MidiDeviceInfo.PROPERTY_USB_DEVICE,
            UsbDevice::class.java)
        if (usb != null && usbManager != null &&
            !usbManager.hasPermission(usb)) {
            if (deniedPermission.contains(usb.deviceName)) return
            pendingPermission[usb.deviceName] = info
            val intent = Intent(permissionAction).setPackage(appContext.packageName)
            val pending = PendingIntent.getBroadcast(
                appContext, 0, intent,
                PendingIntent.FLAG_UPDATE_CURRENT or PendingIntent.FLAG_MUTABLE)
            usbManager.requestPermission(usb, pending)
            return
        }
        open(info)
    }

    private fun open(info: MidiDeviceInfo) {
        if (!running || currentInfo != null) return
        onStatus?.invoke("CONNECTING MIDI")
        midiManager?.openDevice(info, { opened ->
            if (!running) {
                opened?.close()
                return@openDevice
            }
            if (opened == null) {
                onStatus?.invoke("MIDI OPEN FAILED")
                return@openDevice
            }
            val port = opened.openOutputPort(0)
            if (port == null) {
                opened.close()
                onStatus?.invoke("MIDI NO OUTPUT PORT")
                return@openDevice
            }
            port.connect(receiver)
            device = opened
            outputPort = port
            currentInfo = info
            val name = info.properties.getString(MidiDeviceInfo.PROPERTY_PRODUCT)
                ?: info.properties.getString(MidiDeviceInfo.PROPERTY_NAME)
                ?: "MIDI"
            onStatus?.invoke("MIDI: $name")
        }, handler)
    }

    private fun closeDevice() {
        try {
            outputPort?.disconnect(receiver)
        } catch (_: Exception) {
        }
        try {
            outputPort?.close()
        } catch (_: Exception) {
        }
        try {
            device?.close()
        } catch (_: Exception) {
        }
        outputPort = null
        device = null
        currentInfo = null
    }
}
