# Building Knytt Stories Enhanced

## Prerequisites

You need the following installed on your system:

1. **Visual Studio 2019 or later** (Community Edition is free)
   - During installation, select the "Desktop development with C++" workload
   - This includes MSVC compiler, CMake, and Windows SDK

2. **Windows SDK 10.0+**
   - Usually installed automatically with Visual Studio
   - Includes DirectX headers (d3d9.h, dinput.h)

3. **Git** (optional, for version control)

## Build Steps

### Method 1: Using Visual Studio IDE (Recommended)

1. Navigate to `D:\Spel\Knytt Stories\KnyttEnhanced\`
2. Double-click `KnyttEnhanced.sln` to open in Visual Studio
3. In Visual Studio, select Build > Build Solution (or Ctrl+Shift+B)
4. Select `Release` configuration for optimized builds
5. Wait for compilation to complete (should take a minute or two)

**Output files will be in:**
- `D:\Spel\Knytt Stories\KnyttEnhanced\Release\KnyttEnhanced.dll`
- `D:\Spel\Knytt Stories\KnyttEnhanced\Release\KnyttEnhancedLauncher.exe`

### Method 2: Using Command Line

```powershell
# Navigate to project directory
cd "D:\Spel\Knytt Stories\KnyttEnhanced"

# Build both projects
msbuild KnyttEnhanced.sln /p:Configuration=Release /p:Platform=Win32 /verbosity:minimal

# Or build individual projects
msbuild KnyttEnhanced.vcxproj /p:Configuration=Release /p:Platform=Win32
msbuild KnyttEnhancedLauncher.vcxproj /p:Configuration=Release /p:Platform=Win32
```

## Compilation Notes

### Expected Compiler Flags

The project is configured with:
- **Platform**: Win32 (32-bit) - Required for Knytt Stories compatibility
- **Configuration**: Release with optimizations enabled
- **Runtime**: Multi-threaded DLL
- **Character Set**: MBCS (Multi-byte Character Set)

### Common Build Issues

**Issue**: "Cannot find dinput8.lib" or "d3d9.lib"
- **Solution**: Ensure Windows SDK is installed. Visual Studio installer should handle this.
- **Manual Fix**: Right-click project > Properties > VC++ Directories > ensure SDK paths are included

**Issue**: "CLR not supported in this configuration"
- **Solution**: This project uses native C++, not managed C++. No special action needed.

**Issue**: "LNK1104: cannot open file 'kernel32.lib'"
- **Solution**: Visual Studio setup issue. Repair Visual Studio via Add/Remove Programs.

## Project Structure Explained

```
KnyttEnhanced/
├── src/
│   ├── dllmain.cpp        - DLL initialization & global exports
│   ├── config.cpp/h       - Settings INI file handling
│   ├── input_hook.cpp/h   - DirectInput gamepad hooking
│   ├── graphics_hook.cpp/h - DirectX graphics modifications
│   ├── settings_menu.cpp/h - Settings menu implementation
│   └── launcher.cpp       - Standalone launcher executable
├── KnyttEnhanced.vcxproj       - DLL project configuration
├── KnyttEnhancedLauncher.vcxproj - Launcher project configuration
└── KnyttEnhanced.sln           - Visual Studio solution file
```

## Linking & Dependencies

### KnyttEnhanced.dll (Main Hook DLL)

**Linked Libraries:**
- `dinput8.lib` - DirectInput for gamepad input
- `dxguid.lib` - DirectX GUIDs
- `d3d9.lib` - Direct3D 9 graphics
- `winmm.lib` - Windows multimedia
- `shlwapi.lib` - Shell API (file path utilities)

### KnyttEnhancedLauncher.exe (Launcher)

**Linked Libraries:**
- `kernel32.lib` - Windows kernel (process creation)
- `tlhelp32.lib` - Toolhelp library (process enumeration)

## Testing the Build

### Quick Validation

```powershell
# Check if DLL was created
Test-Path "D:\Spel\Knytt Stories\KnyttEnhanced\Release\KnyttEnhanced.dll"

# Check if launcher was created
Test-Path "D:\Spel\Knytt Stories\KnyttEnhanced\Release\KnyttEnhancedLauncher.exe"

# Get file information
Get-Item "D:\Spel\Knytt Stories\KnyttEnhanced\Release\*.dll"
Get-Item "D:\Spel\Knytt Stories\KnyttEnhanced\Release\*.exe"
```

### Running the Game

**Option 1: Using the Launcher**
```powershell
cd "D:\Spel\Knytt Stories\KnyttEnhanced\Release"
.\KnyttEnhancedLauncher.exe
```

**Option 2: Manual DLL Injection**
```powershell
# Copy DLL to game directory
Copy-Item "KnyttEnhanced.dll" "D:\Spel\Knytt Stories\"

# Then run the game normally
cd "D:\Spel\Knytt Stories"
.\Knytt Stories.exe
```

## Debug vs Release Builds

### Release Build (Recommended)
- **Configuration**: Release
- **Optimizations**: Enabled (/O2 - maximize speed)
- **Size**: Smaller DLL file (~50-100 KB)
- **Performance**: Optimal
- **Debug Info**: Limited
- **Use when**: Testing features, distributing to others

### Debug Build
- **Configuration**: Debug
- **Optimizations**: Disabled
- **Size**: Larger DLL file (~200-300 KB)
- **Performance**: Slower
- **Debug Info**: Full (/Zi - generate PDB files)
- **Use when**: Developing, troubleshooting crashes

## Next Steps

After building:

1. **Test the launcher** - Verify DLL injection works
2. **Test gamepad input** - Connect a gamepad and verify controls
3. **Test settings menu** - Press Y button to open settings
4. **Verify volume control** - Change volume setting
5. **Test graphics modes** - Toggle between Legacy and Upscaled
6. **Check persistence** - Close game and reopen, settings should persist

See [TESTING.md](TESTING.md) for detailed testing procedures.
