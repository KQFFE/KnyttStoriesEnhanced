# Knytt Stories Enhanced

An experimental enhancement project for Knytt Stories. The original game can be launched with `Knytt Stories.exe`.

## Project status

Xbox controller input is experimental. Movement and jumping have been checked in-game; the other mappings need further testing. FPS caps, VSync, upscaling, an in-game settings menu, volume controls and display modes are not implemented. See the [roadmap](ROADMAP.md) for planned work.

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
cl /nologo /EHsc /std:c++17 /Fe:controller-tests.exe tests\input_tests.cpp src\input_hook.cpp user32.lib
.\controller-tests.exe
```

These tests cover button mappings, the stick deadzone, diagonal movement, and conflicting directions.

### Manual controller checks

Connect an Xbox controller, launch the game through the enhanced launcher and open a level. Check movement, jumping and each mapped button. Also check keyboard input, switching focus, and disconnecting and reconnecting the controller.

If the game fails to start, ensure the DLL is next to the launcher and the original executable is in the game root. If the controller does not respond, check that Windows detects it and the game window is focused.

## 📁 Repository Structure

```
├── KnyttEnhanced/          Enhancement mod source code
│   ├── src/                C++ implementation
│   ├── KnyttEnhanced.sln   Visual Studio solution
│   └── tests/              Controller mapping tests
├── Data/                   Game assets
├── Worlds/                 Game levels
├── ROADMAP.md              Planned enhancements
└── [game executables]
```

## 📄 License

**Original Game:** Knytt Stories by Nifflas (Freeware)  
**Enhancement:** Educational reverse engineering project
