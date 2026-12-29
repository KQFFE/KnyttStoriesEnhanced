# Architecture Overview

## System Diagram

```
┌─────────────────────────────────────────────────────────────────┐
│                     Knytt Stories Enhanced                      │
│                     System Architecture                         │
└─────────────────────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────────────────────┐
│                    User / Developer                             │
└───────────────────┬─────────────────────────────────────────────┘
                    │
        ┌───────────┴─────────────┐
        │                         │
        v                         v
   End User              Developer
   (Just Play)        (Build & Modify)
        │                    │
        └────────┬───────────┘
                 │
                 v
    ┌────────────────────────────┐
    │  KnyttEnhancedLauncher.exe │  Standalone launcher
    │  (20-50 KB)                │  - Starts game process
    │  - Injects DLL             │  - Injects enhancement DLL
    └───────────┬────────────────┘  - Resumes game thread
                │
                │ DLL Injection
                │ CreateRemoteThread()
                │
                v
    ┌────────────────────────────────────────────────┐
    │        Knytt Stories.exe (Game Process)        │
    │                                                │
    │  ┌──────────────────────────────────────────┐  │
    │  │       KnyttEnhanced.dll (Injected)       │  │
    │  │                                          │  │
    │  │  ┌──────────────────────────────────┐   │  │
    │  │  │    DLL Main (dllmain.cpp)       │   │  │
    │  │  │                                  │   │  │
    │  │  │  - Initialize on attach         │   │  │
    │  │  │  - Load configuration           │   │  │
    │  │  │  - Create module instances      │   │  │
    │  │  │  - Install hooks                │   │  │
    │  │  │                                  │   │  │
    │  │  └──────────────────────────────┘   │  │
    │  │            │                        │  │
    │  │  ┌─────────┼─────────┬──────────┐   │  │
    │  │  │         │         │          │   │  │
    │  │  v         v         v          v   │  │
    │  │
    │  │  ┌─────────────────┐  ┌──────────────┐
    │  │  │  Config Module  │  │ Input Module │
    │  │  │                 │  │              │
    │  │  │ config.cpp/h    │  │input_hook.   │
    │  │  │                 │  │cpp/h         │
    │  │  │ INI File I/O    │  │              │
    │  │  │ Persistence     │  │DirectInput8  │
    │  │  │ Validation      │  │Enumeration   │
    │  │  └────────┬────────┘  │Detection     │
    │  │           │            │Read state   │
    │  │  ┌────────v─────────┐  │Simulation   │
    │  │  │                  │  └──────┬───────┘
    │  │  │ KnyttEnhanced.   │         │
    │  │  │ ini              │         │
    │  │  │ [Audio]          │         │ DirectInput
    │  │  │ [Display]        │         │ Gamepad
    │  │  │ [Graphics]       │         │
    │  │  │ [Input]          │         │
    │  │  │                  │         │
    │  │  └──────────────────┘  ┌──────v──────────┐
    │  │                        │Graphics Module  │
    │  │                        │                 │
    │  │                        │graphics_hook.   │
    │  │                        │cpp/h            │
    │  │                        │                 │
    │  │                        │DirectX 9 Hooks  │
    │  │                        │Upscaling        │
    │  │                        │Sharpening       │
    │  │                        │                 │
    │  │       ┌────────────────┴─────────────┐   │  │
    │  │       │                              │   │  │
    │  │       v                              v   │  │
    │  │
    │  │  ┌─────────────────────────────────────┐  │
    │  │  │      Settings Menu Module           │  │
    │  │  │                                     │  │
    │  │  │      settings_menu.cpp/h            │  │
    │  │  │                                     │  │
    │  │  │      Volume Control                 │  │
    │  │  │      Display Mode Selection         │  │
    │  │  │      Graphics Quality Toggle        │  │
    │  │  │      Menu UI Rendering              │  │
    │  │  │      Input Handling                 │  │
    │  │  │                                     │  │
    │  │  └─────────────────────────────────────┘  │
    │  │                                            │
    │  └────────────────────────────────────────────┘
    │
    │
    │  Game's DirectInput ◄─────────┐
    │  Game's DirectX 9 ◄───────────┤ Hooks intercept
    │  Game's Audio    ◄────────────┘
    │
    └────────────────────────────────────────────────┘
            │                              │
            │                              │
            v                              v
    DirectInput Device                Graphics Output
    (Gamepad Input)                   (Screen Display)
```

## Module Interaction Diagram

```
┌──────────────────────────────────────────────────────────────┐
│                   Component Interaction                       │
└──────────────────────────────────────────────────────────────┘

                     Global Instances
                     (dllmain.cpp)
                            │
        ┌───────────┬────────┼────────┬──────────┐
        │           │        │        │          │
        v           v        v        v          v
     g_config   g_inputHook g_graphics... g_settings...
     (Config)   (InputHook) (GraphicsHook) (SettingsMenu)
        │           │        │          │
        │           │        │          │
        │       ┌───┴────────┤          │
        │       │            │          │
        │  Game Loop (Each Frame)       │
        │       │                       │
        │   Update() called             │
        │       │                       │
        │   ┌───v────────────┐          │
        │   │ GetGamepadState│          │
        │   │ From DirectInput          │
        │   └────────────────┘          │
        │       │                       │
        │   ┌───v─────────────────┐    │
        │   │ If Menu Open?       │    │
        │   └────────────────────┘    │
        │       ├─ Yes: Handle Menu   │
        │       │   Input (Y,D-Pad)   │
        │       └─ No: Simulate Game  │
        │           Keyboard Input    │
        │                │            │
        │                v            │
        │  ┌──────────────────────┐   │
        │  │Settings Updated?     │   │
        │  │ Volume              │   │
        │  │ Display Mode        │   │
        │  │ Graphics Quality    │   │
        │  └──────────────────────┘   │
        │                │            │
        │                v            │
        └──────────► Save to INI ◄────┘
                     on game close
```

## Data Flow Diagram

```
┌────────────────────────────────────────────────────────────┐
│                 Configuration Data Flow                    │
└────────────────────────────────────────────────────────────┘

Game Start
    │
    v
DLL Attached (DllMain)
    │
    v
Config::Load()
    │
    ├─ Read KnyttEnhanced.ini
    │
    ├─ GetPrivateProfileString() for each setting
    │
    ├─ Validate ranges
    │  - Volume: 0.0-1.0
    │  - DisplayMode: 0-2
    │  - GraphicsQuality: 0-1
    │
    v
Settings loaded into g_config
    │
    ├─► InputHook gets settings
    │
    ├─► GraphicsHook gets settings
    │
    └─► SettingsMenu gets settings
        │
        v
    During Gameplay
        │
        ├─ User changes Volume
        │   │
        │   v
        │   Config::SetVolume(0.75)
        │   (Value validated & stored)
        │
        ├─ User changes Display
        │   │
        │   v
        │   Config::SetDisplayMode(2)  // Borderless
        │   (Window mode updated)
        │
        └─ User changes Graphics
            │
            v
            Config::SetGraphicsQuality(1)  // Upscaled
            (Rendering pipeline modified)

Game Closed
    │
    v
DLL Detached (DllMain)
    │
    v
Config::Save()
    │
    ├─ WritePrivateProfileString() for each setting
    │
    └─► KnyttEnhanced.ini updated

Next Game Start
    │
    v
Config::Load()
    │
    └─► Settings restored (cycle repeats)
```

## Input Processing Pipeline

```
┌────────────────────────────────────────────────────────────┐
│              Input Processing Pipeline                     │
└────────────────────────────────────────────────────────────┘

Gamepad (Connected to Computer)
    │
    v
Windows DirectInput
    │
    v
Game Process
    │
    ├─► InputHook::Update() [Each Frame]
    │       │
    │       v
    │   UpdateGamepadState()
    │       │
    │       ├─ Query DirectInput device
    │       │
    │       ├─ Read DIJOYSTATE2 structure
    │       │   - Analog sticks (X, Y, Z, Rz)
    │       │   - Triggers (VX, VY)
    │       │   - D-Pad (POV)
    │       │   - Buttons [0-7]
    │       │
    │       └─ Normalize to GamepadState
    │           - Sticks: -1.0 to 1.0
    │           - Triggers: 0.0 to 1.0
    │           - Buttons: true/false
    │           - D-Pad: individual bools
    │
    v
Check Button State
    │
    ├─► Y Button Pressed?
    │   │  Yes: Toggle Settings Menu
    │   │
    │   └─► Menu::Toggle()
    │
    └─► Menu Open?
           │
           ├─ Yes: Menu Input Handler
           │   - D-Pad Up/Down: Select option
           │   - D-Pad Left/Right: Adjust value
           │   - Triggers: Fine adjustment
           │
           └─ No: Game Input Handler
               - Convert gamepad to keyboard
               - Send to game via API

Output to Game
    │
    └─► Keyboard Input Simulation or
        Direct game state modification
        (depending on game architecture)
```

## Graphics Processing Pipeline

```
┌────────────────────────────────────────────────────────────┐
│              Graphics Processing Pipeline                  │
└────────────────────────────────────────────────────────────┘

Game Rendering Code
    │
    v
DirectX 9 Calls
    │
    ├─► Direct3DCreate9()
    │   │
    │   └─► Hooked by GraphicsHook
    │
    ├─► IDirect3D9::CreateDevice()
    │   │
    │   └─► Hooked - modify parameters
    │
    ├─► IDirect3DDevice9::Present()
    │   │
    │   └─► Hooked - modify rendering
    │
    v
Check Graphics Quality Setting
    │
    ├─ Quality = 0 (Legacy)
    │  │
    │  └─► Use original rendering
    │      No filters applied
    │
    └─ Quality = 1 (Upscaled & Sharpened)
        │
        v
    Apply Upscaling Filter
        │
        ├─ Create intermediate texture (50% res)
        │
        ├─ Render to this texture
        │
        ├─ Apply bicubic filtering
        │
        └─ Render to screen at full res
            │
            v
        Apply Sharpening Kernel
            │
            ├─ Read pixel and neighbors
            │
            ├─ Apply kernel:
            │   [-1 -1 -1]
            │   [-1 17 -1]
            │   [-1 -1 -1]
            │
            └─ Write sharpened pixel
                │
                v
            Display on Screen
```

## State Machine: Settings Menu

```
┌────────────────────────────────────────────────────────────┐
│          Settings Menu State Machine                        │
└────────────────────────────────────────────────────────────┘

                    [Menu Closed]
                           │
                           │ Y Button Pressed
                           v
                    [Menu Opening]
                           │
                           │ Render menu
                           v
                    [Menu Open]
                      /    |    \
                     /     |     \
                    /      |      \
        D-Pad Up   /       │       \  D-Pad Down
                 /         │         \
                v          │          v
        Select Previous  │  Select Next
        Option           │  Option
                \        │        /
                 \       │       /
                  \      │      /
                   \     │     /
                    \    │    /
                     \   │   /
                      v  │  v
                    [Menu Open - Option Selected]
                           │
                   D-Pad Left/Right
                   Or Trigger Press
                           │
                           v
                   Adjust Setting Value
                   (Volume, Display, Graphics)
                           │
                           v
                      Config::Set*()
                   (Value validated & stored)
                           │
                           │ Y Button Pressed
                           v
                      [Menu Closing]
                           │
                           │ Hide menu
                           v
                      [Menu Closed]
                      (Resume Game)
```

## Module Dependency Graph

```
┌────────────────────────────────────────────────────────────┐
│          Module Dependencies                               │
└────────────────────────────────────────────────────────────┘

dllmain.cpp
    │
    ├─► Includes: config.h, input_hook.h, graphics_hook.h, settings_menu.h
    │
    └─► Exports: GetSettings(), SetSettings()

config.h/cpp
    │
    ├─► Uses: Windows API (GetPrivateProfileString, etc.)
    │
    ├─► Uses: shlwapi.lib (file path utilities)
    │
    └─► No dependencies on other modules

input_hook.h/cpp
    │
    ├─► Depends on: config.h (for getting gamepad enabled state)
    │
    ├─► Uses: dinput8.lib (DirectInput)
    │
    └─► Uses: Windows API

graphics_hook.h/cpp
    │
    ├─► Depends on: config.h (for graphics quality setting)
    │
    ├─► Uses: d3d9.lib (Direct3D 9)
    │
    └─► Uses: Windows API

settings_menu.h/cpp
    │
    ├─► Depends on: config.h (for getting/setting values)
    │
    └─► Uses: Windows API for console output

External Dependencies:
    │
    ├─► dinput8.lib (DirectInput 8)
    ├─► d3d9.lib (Direct3D 9)
    ├─► dxguid.lib (DirectX GUIDs)
    ├─► kernel32.lib (Windows kernel)
    ├─► shlwapi.lib (Shell API)
    └─► winmm.lib (Multimedia)
```

## Threading Model

```
┌────────────────────────────────────────────────────────────┐
│          Threading Architecture                            │
└────────────────────────────────────────────────────────────┘

Launcher Process
    │
    └─ Main Thread
        │
        └─► CreateProcessA()
            └─ Game Process (Suspended)
                │
                ├─ Main Thread (Suspended)
                │
                ├─► CreateRemoteThread()
                │   │
                │   └─ Remote Thread (In game process)
                │       │
                │       └─► LoadLibraryA("KnyttEnhanced.dll")
                │           │
                │           └─► DllMain() on Remote Thread
                │               ├─ Initialize globals
                │               └─ DisableThreadLibraryCalls()
                │
                └─► ResumeThread()
                    │
                    └─ Main Thread (Running)
                        │
                        └─► Game Loop
                            └─ Calls hooks installed by DLL
```

## Exception Handling & Error Recovery

```
┌────────────────────────────────────────────────────────────┐
│          Error Handling Strategy                           │
└────────────────────────────────────────────────────────────┘

Launcher Errors:
    │
    ├─► CreateProcessA fails
    │   └─ MessageBox: "Failed to start Knytt Stories.exe"
    │
    └─► DLL Injection fails
        └─ MessageBox: "Failed to inject KnyttEnhanced.dll"
           └─ TerminateProcess() game and exit

DLL Initialization Errors:
    │
    ├─► Config file read fails
    │   └─ Use default values, continue
    │
    ├─► Gamepad not found
    │   └─ Gamepad disabled, keyboard still works
    │
    ├─► DirectX hooks fail
    │   └─ Graphics upscaling disabled, continue
    │
    └─► Settings menu init fails
        └─ Menu unavailable, game still playable

Runtime Errors:
    │
    ├─► DirectInput read fails
    │   └─ Gamepad unacquired - reacquire on next Update()
    │
    ├─► Config save fails
    │   └─ Log error, continue
    │
    └─► Menu rendering fails
        └─ Menu closes, game resumes
```

---

**Last Updated:** 2026-12-29
