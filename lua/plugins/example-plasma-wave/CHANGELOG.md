# Changelog

## 1.1.0
- The sound comes through the `audio` input. Version 1.0.0 read `bbfx.audio.getBands()`, which
  does not exist, and never reacted to it.
- The wave follows the tempo by itself; the `time` input is gone.
- The shader works in a `ShaderFxNode`, and the "plasma_wave" preset shows it.

## 1.0.0
- First release.
