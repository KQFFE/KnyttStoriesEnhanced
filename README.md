# Knytt Stories Enhanced

An experimental enhancement project for Knytt Stories. The original game can be launched with `Knytt Stories.exe`.

## Project status

Xbox controller input is experimental. Movement and jumping have been checked in-game; the other mappings need further testing. An in-game settings menu, volume and display controls, and upscaling and sharpening are not implemented.

The documents in `KnyttEnhanced` may describe planned behavior rather than working features.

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

## 📖 Documentation

- [KnyttEnhanced/00-START-HERE.md](KnyttEnhanced/00-START-HERE.md) — Project overview
- [KnyttEnhanced/BUILD.md](KnyttEnhanced/BUILD.md) — Build instructions
- [KnyttEnhanced/TESTING.md](KnyttEnhanced/TESTING.md) — Test procedures
- [KnyttEnhanced/QUICKSTART.md](KnyttEnhanced/QUICKSTART.md) — Quick reference
- [KnyttEnhanced/ARCHITECTURE.md](KnyttEnhanced/ARCHITECTURE.md) — System design

## 📁 Repository Structure

```
├── KnyttEnhanced/          Enhancement mod source code
│   ├── src/                C++ implementation
│   ├── KnyttEnhanced.sln   Visual Studio solution
│   └── [documentation]
├── Data/                   Game assets
├── Worlds/                 Game levels
└── [game executables]
```

## 📄 License

**Original Game:** Knytt Stories by Nifflas (Freeware)  
**Enhancement:** Educational reverse engineering project
