# Roadmap

Items below are planned unless marked otherwise.

## Graphics: frame pacing and VSync

1. Identify and instrument the actual gameplay presentation path. DirectDraw was observed in the tested game runtime; the existing Direct3D 9 code is only a placeholder.
2. Add selectable FPS caps of 60, 144, 240 and uncapped. Preserve game speed and timing; an uncapped setting must not be presented as removing an independent engine limit unless verified.
3. Add VSync tied to the refresh of the monitor displaying the game. With VSync enabled, the frame rate must not exceed the monitor refresh rate; a lower selected FPS cap still applies.
4. Measure frame pacing and effective rates for every option, including VSync and cap combinations, monitor changes, and focus changes. Report unsupported presentation modes rather than silently pretending VSync is active.

## Graphics: upscaling

Begin after frame pacing and VSync have been implemented and tested.

- Provide 1920 x 1080, 2560 x 1440 and 3840 x 2160 output options while retaining the legacy mode.
- Preserve the original game's aspect ratio and pixel art; evaluate the requested sharpened appearance without degrading text or sprites.
- Test visual output, aspect ratio, performance, display changes and restoration to legacy mode.

## Settings and gameplay

- Implement an accessible in-game settings menu with keyboard and controller navigation, including graphics settings.
- Implement game volume control and windowed, fullscreen and borderless display modes.
- Persist and validate settings across game launches.
- Verify all controller bindings, disconnect/reconnect behavior and input release when focus changes.

## Potential later improvements

- Custom controller bindings, video preset profiles and optional per-world settings.
- Additional upscaling algorithms or shaders, if useful.
- Mouse support or a richer overlay for the settings menu.
