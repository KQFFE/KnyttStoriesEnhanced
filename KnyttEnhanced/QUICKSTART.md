# Quick Start Guide - Knytt Stories Enhanced

## For End Users (Just Want to Play)

### Installation

1. **Download the latest build**
   - `KnyttEnhancedLauncher.exe`
   - `KnyttEnhanced.dll`

2. **Place files in Knytt Stories directory**
   - Should be: `D:\Spel\Knytt Stories\`
   - Both files go in same directory as `Knytt Stories.exe`

3. **Run the launcher**
   - Double-click `KnyttEnhancedLauncher.exe`
   - Game will launch with enhancements enabled

### Controls

**Gamepad (while playing):**
- **Left Stick / D-Pad** - Move character
- **A Button** - Jump
- **B Button** - Dash/Interaction
- **Y Button** - Open Settings Menu (hold to keep menu open)
- **LT/RT** - Volume control in menu

**Keyboard (alternative):**
- Arrow keys still work for movement
- Original keyboard controls still available

### Settings Menu

Press **Y Button** to open the menu:

1. **Volume**
   - Use D-Pad Left/Right or Triggers to adjust
   - Range: 0% (silent) to 100% (full volume)

2. **Display Mode**
   - Use D-Pad Left/Right to cycle:
     - **Windowed** - Game in a window
     - **Fullscreen** - Game takes entire screen
     - **Borderless** - Fullscreen without borders (smooth alt-tab)

3. **Graphics Quality**
   - Use D-Pad Left/Right to toggle:
     - **Legacy** - Original sharp pixel art
     - **Upscaled & Sharpened** - Smoother, modern look

All settings automatically save to `KnyttEnhanced.ini`

---

## For Developers (Building from Source)

### Quick Build

```powershell
cd "D:\Spel\Knytt Stories\KnyttEnhanced"
msbuild KnyttEnhanced.sln /p:Configuration=Release /p:Platform=Win32
```

**Output files:**
- `Release\KnyttEnhanced.dll`
- `Release\KnyttEnhancedLauncher.exe`

### Project Organization

```
KnyttEnhanced/
├── src/                         # Source code
│   ├── dllmain.cpp             # DLL entry point
│   ├── config.cpp/h            # Settings management
│   ├── input_hook.cpp/h        # Gamepad input
│   ├── graphics_hook.cpp/h     # Graphics modifications
│   ├── settings_menu.cpp/h     # Menu UI
│   └── launcher.cpp            # Game launcher
├── KnyttEnhanced.vcxproj       # DLL project
├── KnyttEnhancedLauncher.vcxproj # Launcher project
├── KnyttEnhanced.sln           # Solution file
├── README.md                   # Project overview
├── BUILD.md                    # Detailed build instructions
├── TESTING.md                  # Testing procedures
├── IMPLEMENTATION.md           # Architecture details
└── QUICKSTART.md              # This file
```

### Code Architecture

**Three main modules:**

1. **Config Module** (`config.cpp/h`)
   - Handles INI file reading/writing
   - Stores volume, display mode, graphics quality
   - Persists settings between game sessions

2. **Input Module** (`input_hook.cpp/h`)
   - Detects DirectInput gamepad
   - Maps gamepad buttons to game inputs
   - Handles menu open/close (Y button)

3. **Graphics Module** (`graphics_hook.cpp/h`)
   - Hooks DirectX 9 rendering
   - Implements upscaling filter
   - Applies sharpening kernel

**Menu Module** (`settings_menu.cpp/h`)
- Renders overlay menu
- Handles menu navigation
- Displays current settings

**Main DLL** (`dllmain.cpp`)
- Entry point for all modules
- Initializes everything on game startup
- Cleans up on game shutdown

### Key APIs Used

- **DirectInput 8** - Gamepad input detection & handling
- **DirectX 9** - Graphics/rendering hooks
- **Windows API** - Process management, INI files
- **C++ Standard Library** - String handling, containers

### Common Modifications

**To add a new setting:**

1. Add variable to `Config` class in `config.h`
2. Add getter/setter methods in `config.h`
3. Add Load/Save logic in `config.cpp`
4. Add menu option in `settings_menu.cpp`
5. Add export function in `dllmain.cpp`

**To add a new gamepad button:**

1. Add button to `GamepadState` struct in `input_hook.h`
2. Add detection logic in `InputHook::UpdateGamepadState()` in `input_hook.cpp`
3. Add input simulation in `InputHook::SimulateKeyboardInput()` in `input_hook.cpp`

**To improve graphics filtering:**

1. Enhance `GraphicsHook::ApplyUpscalingFilter()` in `graphics_hook.cpp`
2. Can add pixel shaders for custom filtering
3. Adjust scaling factor or algorithm as needed

### Building in Debug Mode

```powershell
msbuild KnyttEnhanced.sln /p:Configuration=Debug /p:Platform=Win32
```

**Debug build includes:**
- Full debug symbols (.pdb files)
- No optimizations (easier to debug)
- More detailed error messages
- Useful for development/troubleshooting

### Visual Studio Tips

- **Set breakpoints:** Click in left margin of editor
- **Step through code:** F10 (step over) or F11 (step into)
- **Watch variables:** Debug > Windows > Watch
- **Call stack:** Debug > Windows > Call Stack
- **Output window:** View > Output (shows debug output)

---

## Directory Mapping

```
D:\Spel\Knytt Stories\                  - Game root
├── Knytt Stories.exe                   - Main game
├── Level Editor.exe                    - World editor
├── KnyttEnhanced/                      - Project folder (this)
│   └── Release/
│       ├── KnyttEnhanced.dll           - Hook DLL (copy here)
│       └── KnyttEnhancedLauncher.exe   - Launcher (copy here)
├── Data/                               - Game assets
├── Worlds/                             - Game worlds/levels
└── Saves/                              - Save files
```

---

## Troubleshooting Quick Reference

| Problem | Solution |
|---------|----------|
| Game won't start | Ensure DLL is in Release folder, launcher can find exe |
| Gamepad not detected | Check Windows Game Controllers, restart launcher |
| Settings menu won't open | Verify Y button not used by game, check gamepad is working |
| Settings don't persist | Check KnyttEnhanced.ini permissions, ensure game closed properly |
| Compilation fails | Install Visual Studio with C++ workload and Windows SDK |

---

## Contributing

To improve this project:

1. **Report bugs** - Use TESTING.md bug report template
2. **Submit improvements** - Code changes with explanation
3. **Test thoroughly** - Use TESTING.md procedures
4. **Document changes** - Update relevant .md files

---

## License & Credits

**Knytt Stories** - Original game by Nifflas
**KnyttEnhanced** - Reverse-engineered enhancement module

This project demonstrates:
- DirectInput hooking and gamepad integration
- DirectX 9 graphics manipulation
- Windows process injection techniques
- Configuration file handling in C++

---

## Next Steps

1. **Build the project** - Follow BUILD.md
2. **Test features** - Use TESTING.md procedures
3. **Play the game** - Enjoy with gamepad support!
4. **Report issues** - Help improve the mod

For detailed information, see:
- [README.md](README.md) - Project overview
- [BUILD.md](BUILD.md) - Detailed build instructions
- [TESTING.md](TESTING.md) - Testing procedures
- [IMPLEMENTATION.md](IMPLEMENTATION.md) - Architecture details
