# Knytt Stories Enhanced

An experimental enhancement project for Knytt Stories. The original game can be launched with `Knytt Stories.exe`.

## Project status

Xbox controller input, position smoothing and borderless upscaling are experimental. Movement and jumping have been checked in-game; the other controller mappings need further testing. A native **Enhanced** menu offers frame-limit and borderless settings. VSync, volume controls and additional resolution presets are not implemented. See the [roadmap](ROADMAP.md) for remaining work.

The tested runtime is configured for 50 game updates per second. The enhanced renderer adds presentations between updates and interpolates eligible foreground sprite positions, defaulting to 120 FPS. It does not generate additional animation artwork: background, hidden, owner-drawn and some other sprites are not interpolated. The renderer is specific to the tested 32-bit runtime; unsupported versions fall back to the original renderer with a warning.

### Frame limit

Start a level and use **Enhanced** in the game's menu bar to choose 60, 120, 144, 240 FPS or uncapped. The selection is saved as `FrameLimit` under `[Graphics]` in `KnyttEnhanced.ini` in the game root; `0` means uncapped. The default is 120. An invalid value prevents smoothing from starting and produces a warning.

In one level, 10-second measurements recorded approximately 50 game updates per second at the 60, 120, 144, 240 and uncapped settings, and approximately 60, 120, 144 and 238 presentation calls per second at the capped settings. These are calls to the game's presentation function, not measurements of frames physically displayed by the monitor. Actual pacing and gameplay behavior can differ across systems and scenes. Uncapped repeatedly renders as fast as possible and can consume substantial CPU; use a cap if that is a concern. VSync is not available, so tearing may occur.

### FPS counter

Set `ShowFps=1` under `[Display]` in `KnyttEnhanced.ini` (default `0`) to append the measured presentation rate to the window title once per second, e.g. `Knytt Stories - 120 FPS`. This counts calls to the game's presentation function, like the measurements above. In borderless mode the title bar is hidden, so the value is visible in the taskbar or Alt+Tab preview, or by switching to windowed mode with F11.

### Borderless fullscreen

The enhanced launcher defaults to borderless fullscreen at the current monitor's desktop resolution, without changing its display mode. On a 2560 × 1440 monitor, the game's 600 × 240 image is scaled to 2560 × 1024, with black bars above and below to preserve its aspect ratio. The renderer uses the runtime's existing scaling path; it does not add image detail.

Press **F11** to switch between borderless and the original windowed mode. In windowed mode, **Enhanced → Borderless fullscreen** also switches modes. The choice is saved as `Borderless=1` or `Borderless=0` under `[Display]` in `KnyttEnhanced.ini`. Use the enhanced borderless mode rather than the game's original fullscreen option, which can change the monitor resolution. If needed, set `Borderless=0` while the game is closed to start windowed.

The game and its menus have been checked on a 2560 × 1440 display, including mouse input, movement, jumping and an F11 round trip. One earlier F11 attempt produced an error that could not be reproduced in subsequent testing. Other displays, DPI settings, monitor changes, and focus transitions need further testing.

To disable the graphics hooks for troubleshooting, set `KNYTT_ENHANCED_SMOOTHING=0` in the environment before launching. This disables both position smoothing and enhanced borderless mode; the controller bridge remains enabled.

## 🏗️ Building

### Requirements
- Visual Studio or Build Tools with C++ build tools and a Windows SDK

### Build Command
From a Visual Studio Developer PowerShell with the v143 toolset installed:

```powershell
cd KnyttEnhanced
msbuild KnyttEnhanced.sln /p:Configuration=Release /p:Platform=Win32 /p:PlatformToolset=v143
```

This builds the launcher and DLL in `KnyttEnhanced\Release`.

## Experimental Xbox controller support

Run `KnyttEnhanced\Release\KnyttEnhancedLauncher.exe` with `KnyttEnhanced.dll` alongside it. The launcher starts the original game from the repository root and loads the controller bridge into its runtime. Keep the game focused for controller input.

The current mapping sends these keyboard keys:

| Xbox control | Key |
| --- | --- |
| Left stick / D-pad | Arrow keys |
| A | S |
| X / RB | A |
| B | D |
| Y | W |
| LB | Q |
| View / Back | M |
| Menu / Start | Escape |

This is limited to XInput controllers. Compatibility with other controllers has not been verified.

### Controller mapping tests

From a Visual Studio Developer PowerShell in `KnyttEnhanced`:

```powershell
cl /nologo /EHsc /std:c++17 /Fe:controller-tests.exe tests\input_tests.cpp src\input_hook.cpp src\graphics_hook.cpp user32.lib gdi32.lib
.\controller-tests.exe
```

These tests cover button mappings, the stick deadzone, diagonal movement, and conflicting directions.

### Graphics tests

From the same directory and developer environment:

```powershell
cl /nologo /EHsc /std:c++17 /Fe:graphics-tests.exe tests\graphics_tests.cpp src\graphics_hook.cpp user32.lib gdi32.lib
.\graphics-tests.exe
```

These tests cover sprite matching, position interpolation, teleports, reused identities, reset, capacity, aspect-ratio fitting and mouse-coordinate scaling. They do not validate actual presentation or visual output; check those in-game.

### Manual controller checks

Connect an Xbox controller, launch the game through the enhanced launcher and open a level. Check movement, jumping and each mapped button. Also check keyboard input, switching focus, and disconnecting and reconnecting the controller.

If the game fails to start, ensure the DLL is next to the launcher and the original executable is in the game root. If the controller does not respond, check that Windows detects it and the game window is focused.

## 📁 Repository Structure

```
├── KnyttEnhanced/          Enhancement mod source code
│   ├── src/                C++ implementation
│   ├── KnyttEnhanced.sln   Visual Studio solution
│   └── tests/              Controller and interpolation tests
├── Data/                   Game assets
├── Worlds/                 Game levels
├── ROADMAP.md              Planned enhancements
└── [game executables]
```

## 📄 License

**Original Game:** Knytt Stories by Nifflas (Freeware)  
**Enhancement:** Educational reverse engineering project
