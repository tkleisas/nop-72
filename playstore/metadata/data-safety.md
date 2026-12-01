# Google Play Data safety answers

Use these answers for NOP-72 0.1.2.

## Data collection and sharing

- Does your app collect or share any of the required user data types? **No.**
- Is all of the user data collected by your app encrypted in transit? **Not applicable.**
- Do you provide a way for users to request that their data be deleted? **Not applicable — no server-side data.**
- Does your app use advertising or analytics SDKs? **No.**
- Does your app create an account? **No.**

## Data types

Do not select any data type: no personal info, location, financial info,
health, messages, photos/videos, audio files, files/docs, calendar, contacts,
app activity, web browsing, app info/performance, or device/other IDs are
collected or shared by NOP-72.

## Local data

The app writes projects, tape PCM, WAV samples, presets and a crash-recovery
journal into its private Android storage. Export archives are written only to
a destination the user chooses through the Android document picker. The app
has no network permission and no server component.

## Permissions used

- `BLUETOOTH_SCAN` / `BLUETOOTH_CONNECT` — optional BLE-MIDI controllers.
  `neverForLocation` is declared.
- Legacy `BLUETOOTH` / `BLUETOOTH_ADMIN` / `ACCESS_FINE_LOCATION` — Android
  11 and older BLE discovery only.
- `MODIFY_AUDIO_SETTINGS` — low-latency audio output.
- USB host feature (not a runtime permission) — optional USB-MIDI controllers.
- No internet permission is declared.

## Privacy policy

https://tkleisas.github.io/nop-72/privacy/
