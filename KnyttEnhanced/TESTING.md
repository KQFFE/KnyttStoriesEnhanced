# Testing Guide for Knytt Stories Enhanced

## Pre-Testing Checklist

- [ ] Project built successfully in Release mode
- [ ] `KnyttEnhanced.dll` exists in Release folder
- [ ] `KnyttEnhancedLauncher.exe` exists in Release folder
- [ ] Gamepad is connected to computer
- [ ] Knytt Stories game executable is in the same directory as launcher
- [ ] Debug output visible (via DebugView or Visual Studio debugger)

## Test Suites

### 1. Launcher & DLL Injection Tests

**Test 1.1: Launcher Starts Game**
```
1. Run KnyttEnhancedLauncher.exe
2. Expected: Knytt Stories window opens
3. Check: Console output shows "[KnyttEnhanced Launcher] Process created with PID: ..."
```

**Test 1.2: DLL Successfully Injected**
```
1. Run game via launcher
2. Open Windows DebugView (or attach Visual Studio debugger)
3. Expected: See "[KnyttEnhanced] DLL attached" in debug output
4. Expected: See "[KnyttEnhanced] Config loaded"
5. Expected: See "[KnyttEnhanced] Hooks installed"
```

**Test 1.3: Launcher Creates INI File**
```
1. Run game via launcher and play briefly
2. Close game
3. Check for KnyttEnhanced.ini in game directory
4. File should contain [Audio], [Display], [Graphics], [Input] sections
```

### 2. Gamepad Detection & Input Tests

**Test 2.1: Gamepad Connected**
```
Prerequisites:
- Gamepad plugged in and recognized by Windows
- Play any game that supports gamepad (like Windows Minesweeper game)

Steps:
1. Run Knytt Stories with enhanced launcher
2. Open DebugView
3. Expected: See "[KnyttEnhanced] Gamepad initialized successfully" in output
4. If not, check that gamepad shows in Devices/Game Controllers
```

**Test 2.2: Movement Input (Analog Stick)**
```
1. Start a Knytt Stories level
2. Move left analog stick up/down/left/right
3. Expected: Character moves accordingly
4. Expected: Smooth analog movement (not digital)
```

**Test 2.3: Movement Input (D-Pad)**
```
1. During gameplay
2. Press D-Pad up/down/left/right
3. Expected: Character moves in corresponding direction
4. Alternative to analog stick
```

**Test 2.4: Jump Button**
```
1. During gameplay
2. Press A button (green button on Xbox controller)
3. Expected: Character jumps
4. Verify jump works when moving
```

**Test 2.5: Dash/Interaction Button**
```
1. During gameplay
2. Press B button (red button on Xbox controller)
3. Expected: Character performs dash or interaction
```

### 3. Settings Menu Tests

**Test 3.1: Open Settings Menu**
```
1. During gameplay
2. Press Y button (yellow button on Xbox controller)
3. Expected: Game pauses or settings menu appears
4. Expected: Menu shows current settings
```

**Test 3.2: Close Settings Menu**
```
1. With settings menu open
2. Press Y button again
3. Expected: Menu closes
4. Expected: Game resumes
```

**Test 3.3: Navigate Menu**
```
1. Settings menu is open
2. Press D-Pad Up/Down (or move left analog stick)
3. Expected: Selection moves between options
4. Visual feedback shows which option is selected
```

### 4. Volume Control Tests

**Test 4.1: Volume Slider**
```
1. Settings menu open, Volume option selected
2. Press D-Pad Left to decrease volume
3. Expected: Volume indicator shows decrease (0-100%)
4. Expected: Game audio becomes quieter
5. Press D-Pad Right to increase volume
6. Expected: Volume indicator increases
7. Expected: Game audio becomes louder
```

**Test 4.2: Trigger-Based Volume Control**
```
1. Settings menu open, Volume option selected
2. Press Left Trigger
3. Expected: Volume decreases
4. Press Right Trigger
5. Expected: Volume increases
```

**Test 4.3: Volume Persistence**
```
1. Set volume to 50%
2. Close settings menu
3. Close game
4. Reopen game
5. Open settings menu
6. Expected: Volume still shows 50%
```

### 5. Display Mode Tests

**Test 5.1: Cycle Display Modes**
```
1. Settings menu open, Display option selected
2. Press D-Pad Right
3. Expected: Display mode changes (Windowed → Fullscreen → Borderless)
4. Expected: Game window changes accordingly
5. Press D-Pad Left
6. Expected: Cycles backward through modes
```

**Test 5.2: Windowed Mode**
```
1. Set Display mode to "Windowed"
2. Close menu and play
3. Expected: Game runs in a window (not fullscreen)
4. Expected: Can see taskbar
5. Expected: Window can be moved/resized
```

**Test 5.3: Fullscreen Mode**
```
1. Set Display mode to "Fullscreen"
2. Close menu and play
3. Expected: Game takes up entire screen
4. Expected: No window borders visible
5. Expected: Alt+Tab switches to other apps
```

**Test 5.4: Borderless Fullscreen Mode**
```
1. Set Display mode to "Borderless"
2. Close menu and play
3. Expected: Game covers entire screen
4. Expected: No window title bar or borders
5. Expected: Can click taskbar to switch windows
6. Expected: Smoother alt-tab than fullscreen
```

**Test 5.5: Display Mode Persistence**
```
1. Set display mode to "Borderless"
2. Close game
3. Reopen game
4. Expected: Game starts in borderless mode
```

### 6. Graphics Quality Tests

**Test 6.1: Legacy Graphics Mode**
```
1. Settings menu open, Graphics option selected
2. Set to "Legacy"
3. Close menu and play
4. Expected: Original game graphics
5. Expected: No upscaling or filtering
6. Expected: Crisp pixel art at original resolution
```

**Test 6.2: Upscaled & Sharpened Graphics Mode**
```
1. Settings menu open, Graphics option selected
2. Set to "Upscaled & Sharpened"
3. Close menu and play
4. Expected: Graphics appear smoother/less pixelated
5. Expected: Text and sprites are sharpened
6. Expected: Performance slightly reduced (if applicable)
```

**Test 6.3: Toggle Graphics Modes**
```
1. Set graphics to Legacy
2. Play and observe quality
3. Set graphics to Upscaled & Sharpened
4. Expected: Visible difference in visual quality
5. Toggle back to Legacy
6. Expected: Can switch seamlessly during gameplay
```

**Test 6.4: Graphics Persistence**
```
1. Set graphics to "Upscaled & Sharpened"
2. Close game
3. Reopen game
4. Expected: Graphics setting still "Upscaled & Sharpened"
```

### 7. Settings File Tests

**Test 7.1: Check INI File Format**
```
1. Run game and change all settings
2. Close game
3. Open KnyttEnhanced.ini in Notepad
4. Expected: File contains sections:
   - [Audio] with Volume=X.XX
   - [Display] with Mode=0/1/2
   - [Graphics] with Quality=0/1
   - [Input] with GamepadEnabled=1
5. Expected: All values are correct
```

**Test 7.2: Edit INI Manually**
```
1. Close game
2. Open KnyttEnhanced.ini in text editor
3. Change Volume=1.00 to Volume=0.50
4. Save file
5. Run game
6. Open settings menu
7. Expected: Volume shows 50%
```

### 8. Stress & Edge Case Tests

**Test 8.1: Rapid Button Presses**
```
1. During gameplay
2. Rapidly press gamepad buttons
3. Expected: No crashes
4. Expected: Responsive input
```

**Test 8.2: Menu Spam Open/Close**
```
1. During gameplay
2. Rapidly press Y button
3. Expected: Menu toggles smoothly
4. Expected: No duplicate menus
5. Expected: Game state preserved
```

**Test 8.3: Hold Analog Stick**
```
1. During gameplay
2. Hold analog stick in one direction for 30+ seconds
3. Expected: Character continues moving smoothly
4. Expected: No input lag or stalling
```

**Test 8.4: Disconnect/Reconnect Gamepad**
```
1. During gameplay
2. Unplug gamepad
3. Expected: Game still playable with keyboard
4. Reconnect gamepad
5. Expected: Gamepad input works again
```

**Test 8.5: Long Play Session**
```
1. Play game for 30+ minutes
2. Change settings multiple times
3. Close and reopen game several times
4. Expected: No memory leaks
5. Expected: Consistent performance
6. Expected: Settings preserved correctly
```

## Performance Testing

**Test Performance.1: CPU Usage**
```
1. Run game with enhanced DLL
2. Open Task Manager
3. Check CPU usage for game process
4. Expected: Normal usage (similar to unmodded game)
5. Settings menu should not cause lag
```

**Test Performance.2: Memory Usage**
```
1. Start game - note memory usage
2. Play for 10 minutes
3. Expected: Memory usage stable (no constant growth)
4. Expected: No memory leaks
```

**Test Performance.3: FPS Impact**
```
1. Play level in original game, note approximate FPS
2. Play same level with enhanced DLL
3. Expected: Similar FPS
4. Graphics upscaling may reduce FPS slightly
```

## Compatibility Testing

**Test Compatibility.1: Different Worlds**
```
1. Test with different Knytt Stories worlds/levels
2. Expected: Controls work consistently across all levels
3. Expected: Settings apply to all worlds
```

**Test Compatibility.2: Windowed Switching**
```
1. Play in windowed mode
2. Switch to other window
3. Switch back to game
4. Expected: Game pauses/resumes correctly
5. Expected: Audio continues/stops appropriately
```

## Bug Report Template

If you find an issue, please document it:

```
Title: [Brief description of issue]

Steps to Reproduce:
1. 
2. 
3. 

Expected Behavior:
[What should happen]

Actual Behavior:
[What actually happens]

Environment:
- Knytt Stories version: 
- Gamepad model: 
- Windows version: 
- Video card: 
- .NET Framework version: 

Debug Output:
[Paste relevant lines from DebugView]

Attachments:
- KnyttEnhanced.ini (if settings-related)
- Screenshots/video if visual issue
```

## Troubleshooting

### "Game won't start"
- Verify launcher and DLL are in Release folder
- Ensure Knytt Stories.exe is in same directory as launcher
- Check if Windows Defender is blocking DLL injection
- Try running launcher as Administrator

### "Gamepad not detected"
- Verify gamepad is working in Windows Game Controllers settings
- Restart the launcher/game
- Try different USB port
- Update gamepad drivers

### "Settings menu doesn't appear"
- Verify Y button is not being used by game for other function
- Check if button mapping is inverted
- Try a different gamepad

### "Volume doesn't change"
- Ensure game audio is not muted in Windows
- Check if volume change applies only during gameplay
- Verify volume setting saved in INI file

### "Display mode doesn't apply"
- Some games may override display settings
- Try setting display before starting gameplay
- Restart game to apply changes

## Sign-Off Checklist

Before declaring testing complete:

- [ ] All basic functionality works (gamepad, menu, settings)
- [ ] No crashes during extended play
- [ ] Settings persist across game restarts
- [ ] Multiple display modes work correctly
- [ ] Graphics options render without corruption
- [ ] No significant performance impact
- [ ] INI file format is correct
- [ ] No debug spam in output
