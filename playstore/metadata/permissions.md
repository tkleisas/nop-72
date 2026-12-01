# Permission and feature notes

| Declaration | Why |
|---|---|
| `android.hardware.audio.output` (required) | The app is an audio instrument. |
| `android.hardware.usb.host` (optional) | USB-MIDI keyboard input. |
| `android.hardware.bluetooth_le` (optional) | BLE-MIDI keyboard input. |
| `BLUETOOTH_SCAN` | Find BLE-MIDI devices on Android 12+. `neverForLocation`. |
| `BLUETOOTH_CONNECT` | Connect to a selected BLE-MIDI device. |
| `BLUETOOTH`, `BLUETOOTH_ADMIN`, `ACCESS_FINE_LOCATION` (max SDK 30) | BLE discovery on Android 11 and older. |
| `MODIFY_AUDIO_SETTINGS` | Request a low-latency output stream. |

There is **no** `INTERNET` permission. The app does not make network
requests. Export/import uses the system document picker and a local cache
file that is deleted after the operation.
