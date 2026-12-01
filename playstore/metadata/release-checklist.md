# Google Play release checklist — NOP-72 0.1.2

## Before upload

- [x] Package name: `com.tkleisas.nop72`
- [x] Version name: `0.1.2`; version code: `3`
- [x] GPL-3.0-only licence in `LICENSE`
- [x] Privacy policy published at `https://tkleisas.github.io/nop-72/privacy/`
- [x] Store listing copy in `listing/en-US/`
- [x] 512 × 512 icon and 1024 × 500 feature graphic
- [x] Eight 1920 × 1080 phone screenshots
- [x] 90-second promo video
- [x] Signed AAB generated with the local upload key
- [x] Data safety and content rating answers prepared
- [ ] Play Console developer account and app entry created
- [ ] App content declarations completed (ads, data safety, content rating)
- [ ] Upload AAB to an internal testing track
- [ ] Verify install and core audio/MIDI on a clean device
- [ ] Closed testing completed (20 testers / 14 days if required by account)
- [ ] Store listing reviewed on phone and tablet layouts
- [ ] Countries/pricing selected
- [ ] Production rollout submitted

## Upload

1. Open Play Console → NOP-72 → Testing → Internal testing → Create release.
2. Upload `playstore/artifacts/NOP-72-0.1.2.aab`.
3. Add the `0.1.2` release notes from `listing/en-US/release-notes/0.1.2.txt`.
4. Roll out to internal testers, install from the opt-in link, and verify:
   - launch and audio output
   - all seven synth engines
   - TAPE playback and BITS/BREAK
   - USB or BLE-MIDI if hardware is available
   - project export/import
5. Promote to closed testing, then production after review.

## Signing

The upload key is **not** committed. It lives at
`playstore/release/nop-72-upload.jks` with credentials in
`playstore/release/keystore.properties`. Back up both files in a password
manager or encrypted vault before the first upload. Play App Signing will
hold the app-signing key.

## Notes

- The app is arm64-v8a only; no 32-bit native library is shipped.
- The Play Store video field takes a YouTube URL, not the MP4. Upload
  `video/nop-72-promo-90s.mp4` to YouTube and paste the public URL.
- `playstore/artifacts/` and signing secrets are gitignored.
