#pragma once
#include <windows.h>
#include <dinput.h>
#include "config.h"

class InputHook
{
public:
    InputHook(Config* config);
    ~InputHook();

    void Install();
    void Update();

    // Gamepad state
    struct GamepadState
    {
        float leftStickX;
        float leftStickY;
        float rightStickX;
        float rightStickY;
        float leftTrigger;
        float rightTrigger;
        
        bool buttonA;
        bool buttonB;
        bool buttonX;
        bool buttonY;
        bool buttonLB;
        bool buttonRB;
        bool buttonStart;
        bool buttonBack;
        bool buttonLeftThumb;
        bool buttonRightThumb;
        bool dpadUp;
        bool dpadDown;
        bool dpadLeft;
        bool dpadRight;
    };

    const GamepadState& GetGamepadState() const { return m_gamepadState; }
    bool IsSettingsMenuOpen() const { return m_settingsMenuOpen; }
    void ToggleSettingsMenu() { m_settingsMenuOpen = !m_settingsMenuOpen; }

private:
    Config* m_config;
    LPDIRECTINPUT8 m_directInput;
    LPDIRECTINPUTDEVICE8 m_gamepadDevice;
    GamepadState m_gamepadState;
    bool m_settingsMenuOpen;
    int m_deviceCount;

    static BOOL CALLBACK EnumGamepadsCallback(const DIDEVICEINSTANCEA* pdidInstance, VOID* pContext);
    bool InitializeGamepad();
    void UpdateGamepadState();
    void SimulateKeyboardInput(const GamepadState& state);
};
