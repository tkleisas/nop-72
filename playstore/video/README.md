# Promo video

- `nop-72-promo-90s.mp4` — final 90-second 1080p film, 22 MB.
- `storyboard.md` — scene-by-scene timeline and publishing notes.

Regenerate after changing screenshots:

```bash
python3 playstore/tools/make_video.py
```

The script writes the original 90-second soundtrack and scene frames as
intermediates; both are gitignored. It requires `ffmpeg`, `numpy` and Pillow.
The generated video is deterministic for the current screenshots and script.
