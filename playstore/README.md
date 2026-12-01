# NOP-72 Google Play release kit

Everything needed for the Google Play listing lives here. The app is version
**0.1.0** (`versionCode` 1) and GPL-3.0-only.

## Contents

| Path | Purpose |
|---|---|
| `graphics/icon-512.png` | Play Store icon, 512 × 512 PNG |
| `graphics/feature-graphic-1024x500.png` | Play Store feature graphic |
| `screenshots/phone/` | Eight 1920 × 1080 phone screenshots |
| `video/nop-72-promo-90s.mp4` | 90-second 1080p promo video |
| `listing/en-US/` | Title, short/full description, release notes |
| `metadata/` | Data safety, content rating, permissions and checklist |
| `site/` | Source for `https://tkleisas.github.io/nop-72/` |
| `release/` | Upload-keystore instructions and build helper (secrets ignored) |
| `artifacts/` | Locally generated signed AAB/APK (ignored by git) |

## Store URLs

- Google Play package: `com.tkleisas.nop72`
- Store listing: `https://play.google.com/store/apps/details?id=com.tkleisas.nop72`
- Privacy policy: `https://tkleisas.github.io/nop-72/privacy/`
- Website: `https://tkleisas.github.io/nop-72/`
- Source: `https://github.com/tkleisas/nop-72`
- Contact: `tasos.kleisas@gmail.com`

## Rebuild the artwork

```bash
python3 playstore/tools/make_graphics.py
python3 playstore/tools/make_video.py
```

The video script synthesizes its own 90-second soundtrack, so no third-party
music licence is involved.

## Rebuild the signed bundle

See [`release/README.md`](release/README.md). A local upload keystore is kept
outside git in `playstore/release/`. **Back it up before uploading to Play
Console.** Losing it means a Play App Signing key reset.
