# Knytt Stories Enhanced

A reverse-engineered enhancement mod for Knytt Stories with gamepad support, settings menu, and graphics improvements.

## ✨ Features

- **Gamepad Support** — Xbox/DirectInput controller integration with full button mapping
- **Settings Menu** — Adjust volume, display mode (windowed/fullscreen/borderless), and graphics quality
- **Graphics Options** — Toggle between Legacy and Upscaled & Sharpened rendering
- **Configuration Persistence** — All settings saved to INI file

## 🎮 Controls

**Gamepad:**
- Left Stick / D-Pad: Move
- A Button: Jump
- B Button: Dash/Interaction
- Y Button: Toggle Settings Menu
- LT/RT: Volume adjustment

**Keyboard:**
- Arrow keys: Move
- Space: Jump
- Z: Dash/Interaction

## 🏗️ Building

### Requirements
- Visual Studio 2019+ (Community Edition)
- Windows SDK 10.0+
- C++ workload

### Build Command
```powershell
cd KnyttEnhanced
msbuild KnyttEnhanced.sln /p:Configuration=Release /p:Platform=Win32
```

Output: `KnyttEnhanced\Release\KnyttEnhanced.dll` and `KnyttEnhancedLauncher.exe`

See [KnyttEnhanced/BUILD.md](KnyttEnhanced/BUILD.md) for detailed instructions.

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
