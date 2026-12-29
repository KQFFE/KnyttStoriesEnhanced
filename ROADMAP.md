# Roadmap

Items below are planned unless marked otherwise.

## Graphics: frame pacing and VSync

- Implemented experimentally: interpolate eligible foreground sprite positions between the original 50 Hz updates, with a default target of 120 FPS. Original animation artwork is unchanged.
- Implemented experimentally: native menu with 60, 120, 144, 240 and uncapped presentation targets, persisted in `KnyttEnhanced.ini`. Measurements in one level are documented in the README; uncapped can use substantial CPU.
- Add VSync tied to the refresh of the monitor displaying the game. With VSync enabled, the frame rate must not exceed the monitor refresh rate; a lower selected FPS cap still applies.
- Further test frame pacing and effective display rates for every option, including VSync and cap combinations, monitor changes, and focus changes. Report unsupported presentation modes rather than silently pretending VSync is active. Check position smoothing and sprite lifecycle, scrolling, collisions and gameplay speed against the original across levels.

## Graphics: upscaling

- Implemented experimentally: borderless output at the monitor's desktop resolution, preserving the game aspect ratio, with F11 to return to windowed mode. The 2560 x 1440 desktop mode has been checked in-game.
- Investigate the one reported F11 error if it recurs, and test additional displays, DPI settings, monitor changes, focus changes and level transitions.
- Add explicit 1920 x 1080, 2560 x 1440 and 3840 x 2160 output options while retaining the legacy mode.
- Preserve the original game's aspect ratio and pixel art; evaluate the requested sharpened appearance without degrading text or sprites.
- Test visual output, aspect ratio, performance, display changes and restoration to legacy mode.

## Settings and gameplay

- Expand the native frame-limit menu into accessible in-game settings with keyboard and controller navigation.
- Implement game volume control and additional display modes.
- Persist and validate settings across game launches.
- Verify all controller bindings, disconnect/reconnect behavior and input release when focus changes.

## Potential later improvements

- Custom controller bindings, video preset profiles and optional per-world settings.
- Additional upscaling algorithms or shaders, if useful.
- Mouse support or a richer overlay for the settings menu.
