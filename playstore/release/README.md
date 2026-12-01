# Upload keystore

The Play upload key is generated locally and **must never be committed**.

Files (both gitignored):

- `nop-72-upload.jks` — 4096-bit RSA upload key, valid until 2054.
- `keystore.properties` — store/key passwords and alias.

The Gradle build reads `playstore/release/keystore.properties` if it exists
and signs `bundleRelease` and `assembleRelease` with it. Without the file the
release build is unsigned.

**Back these files up now.** Upload
`playstore/artifacts/NOP-72-0.1.0.aab` to Play Console and enable Play App
Signing. If the upload key is lost, use the Play Console upload-key reset
flow; the app-signing key remains with Google.

## Rebuild

```bash
export JAVA_HOME=/home/tkleisas/Apps/android-studio/jbr
./gradlew :app:bundleRelease :app:assembleRelease
cp app/build/outputs/bundle/release/app-release.aab \
   playstore/artifacts/NOP-72-0.1.0.aab
cp app/build/outputs/apk/release/app-release.apk \
   playstore/artifacts/NOP-72-0.1.0.apk
sha256sum playstore/artifacts/* > playstore/artifacts/SHA256SUMS
```

## Upload key details

- Alias: `nop72-upload`
- Algorithm: RSA 4096
- Certificate: `CN=NOP-72, OU=Android, O=tkleisas, L=Athens, C=GR`
- SHA-256: see `keytool -list -v -keystore ...`
