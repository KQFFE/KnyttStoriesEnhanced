# Implementation Guide - Knytt Stories Enhanced

This document outlines the reverse engineering approach and implementation details for adding gamepad support, settings menu, and graphics options to Knytt Stories.

## Project Structure

```
KnyttEnhanced/
├── src/
│   ├── dllmain.cpp           # DLL entry point and exports
│   ├── config.cpp/h          # Settings persistence (INI file)
│   ├── input_hook.cpp/h      # DirectInput hooking and gamepad support
│   ├── graphics_hook.cpp/h   # DirectX graphics modifications
│   ├── settings_menu.cpp/h   # Settings UI implementation
│   └── launcher.cpp          # Wrapper executable
├── KnyttEnhanced.vcxproj     # DLL project file
├── KnyttEnhancedLauncher.vcxproj
├── KnyttEnhanced.sln         # Visual Studio solution
└── README.md
```

## Architecture

### 1. Configuration System (`config.cpp/h`)
- **INI-based persistence**: Stores settings in `KnyttEnhanced.ini`
- **Settings managed**:
  - `Volume` (0.0-1.0): Master game volume
  - `DisplayMode` (0-2): 0=Windowed, 1=Fullscreen, 2=Borderless
  - `GraphicsQuality` (0-1): 0=Legacy, 1=Upscaled & Sharpened
  - `GamepadEnabled` (bool): Enable/disable gamepad support

### 2. Input Hooking (`input_hook.cpp/h`)
- **DirectInput8 Integration**:
  - Detects connected gamepads
  - Reads gamepad state each frame
  - Normalizes analog sticks and triggers to -1.0..1.0

- **Gamepad Mapping**:
  - **Left Stick / D-Pad**: Movement (simulates arrow keys)
  - **A Button**: Jump (simulates Space)
  - **B Button**: Dash/Interaction (simulates Z)
  - **Y Button**: Toggle settings menu
  - **LB/RB**: Not currently used
  - **Left/Right Trigger**: Volume control in settings

- **Input Simulation**: Uses `SendInput` to simulate keyboard events when gamepad is not in settings menu

### 3. Graphics Hooking (`graphics_hook.cpp/h`)
- **DirectX 9 Integration** (Knytt Stories uses D3D9):
  - Hooks into `IDirect3D9::CreateDevice`
  - Intercepts `IDirect3DDevice9::Present`
  - Applies upscaling/sharpening filter

- **Graphics Modes**:
  - **Legacy**: Original rendering pipeline
  - **Upscaled & Sharpened**:
    - Renders game to half-resolution texture
    - Bicubic upscaling (via D3D9 filtering)
    - Sharpen filter kernel applied
    - Displays at native resolution

### 4. Settings Menu (`settings_menu.cpp/h`)
- **UI Display**: Text overlay (can be enhanced with DirectX rendering)
- **Menu Options**:
  1. **Volume**: 0-100% (adjustable with triggers or D-pad)
  2. **Display Mode**: Cycle through windowed/fullscreen/borderless
  3. **Graphics Quality**: Toggle between Legacy and Upscaled & Sharpened

- **Input Handling**:
  - D-Pad Up/Down: Navigate menu
  - D-Pad Left/Right: Adjust values
  - Y Button: Toggle menu open/close
  - Triggers: Fine volume adjustment

## Technical Details

### DLL Injection Method

The launcher uses process creation + DLL injection:

```cpp
1. CreateProcess("Knytt Stories.exe", ...)
2. Inject KnyttEnhanced.dll into the new process
3. Call InitializeHooks() exported function
4. DLL maintains hooks for the game's lifetime
```

**Note**: A production solution would use proper DLL injection techniques (CreateRemoteThread, SetWindowsHookEx, or similar).

### Input Simulation

For gamepad-to-keyboard mapping:
```cpp
// Example: Simulate arrow key when D-pad right is pressed
INPUT input[2] = {0};
input[0].type = INPUT_KEYBOARD;
input[0].ki.wVk = VK_RIGHT;
SendInput(2, input, sizeof(INPUT));
```

### Graphics Upscaling

The upscaling process:

1. **Create intermediate texture** at 50% resolution
2. **Render to this texture** instead of backbuffer
3. **Apply sharpening** via pixel shader:
   ```glsl
   // Simple unsharp mask kernel
   float kernel[9] = {
       -1, -1, -1,
       -1, 17, -1,
       -1, -1, -1
   };
   ```
4. **Render upscaled result** to screen with linear filtering

## Building & Usage

### Prerequisites
- Visual Studio 2019+ with C++ workload
- Windows SDK 10.0+
- DirectX SDK (optional, included in Windows SDK)

### Build Steps

```powershell
cd D:\Spel\Knytt Stories\KnyttEnhanced
msbuild KnyttEnhanced.sln /p:Configuration=Release /p:Platform=Win32
```

### Output Files

- `Release/KnyttEnhanced.dll` - Main hook library
- `Release/KnyttEnhancedLauncher.exe` - Launcher executable

### Installation

Option 1: Use the launcher
```
Run KnyttEnhancedLauncher.exe
```

Option 2: Run game normally (manual DLL injection)
```
Knytt Stories.exe
```

## Reverse Engineering Notes

### Knytt Stories Binary Analysis

**File**: `Knytt Stories.exe`
- **Type**: 32-bit Windows PE executable
- **Framework**: Blitz Basic/BlitzMax
- **Graphics**: DirectX 9
- **Input**: DirectInput 8

### Key Observations

1. **Game uses DirectX 9** for rendering:
   - `d3d9.dll` import present
   - Standard D3D9 initialization pattern
   - Window-based rendering

2. **Input handling** via DirectInput:
   - `dinput8.dll` import
   - Keyboard and mouse support
   - Gamepad support (but not exposed in menu)

3. **Audio system**:
   - Likely uses Windows audio APIs
   - Master volume controlable through OS

## Potential Enhancements

1. **Volume Control**:
   - Hook `IDirectSound8` for per-game volume adjustment
   - Or use OS audio mixer API

2. **Display Mode**:
   - Modify window style (WS_POPUP, WS_CAPTION, etc.)
   - Change presentation parameters on-the-fly

3. **Graphics Options**:
   - Implement actual shaders for filtering
   - Support for multiple upscaling algorithms (xBR, SMAA, etc.)

4. **UI Improvements**:
   - Use ImGui for professional overlay
   - Direct3D text rendering
   - Mouse support in menu

5. **Configuration**:
   - Per-world settings
   - Input binding customization
   - Video preset profiles

## Testing

### Gamepad Testing
1. Connect Xbox/DirectInput gamepad
2. Run with gamepad enabled
3. Test each button mapping
4. Verify settings menu interaction

### Graphics Testing
1. Toggle between Legacy and Upscaled modes
2. Verify no visual corruption
3. Test performance impact
4. Check text rendering quality

### Audio Testing
1. Verify volume changes apply
2. Test mute/unmute
3. Check persistence across restarts
