#include "input_hook.h"
#include <cmath>
#include <cstring>

#pragma comment(lib, "dinput8.lib")
#pragma comment(lib, "dxguid.lib")

InputHook::InputHook(Config* config)
    : m_config(config)
    , m_directInput(nullptr)
    , m_gamepadDevice(nullptr)
    , m_settingsMenuOpen(false)
    , m_deviceCount(0)
{
    ZeroMemory(&m_gamepadState, sizeof(m_gamepadState));
}

InputHook::~InputHook()
{
    if (m_gamepadDevice) {
        m_gamepadDevice->Unacquire();
        m_gamepadDevice->Release();
    }
    if (m_directInput) {
        m_directInput->Release();
    }
}

void InputHook::Install()
{
    if (!m_config->IsGamepadEnabled()) {
        return;
    }

    HRESULT hr = DirectInput8Create(GetModuleHandleA(nullptr), DIRECTINPUT_VERSION,
                                    IID_IDirectInput8A, (void**)&m_directInput, nullptr);
    if (SUCCEEDED(hr)) {
        InitializeGamepad();
    }
}

BOOL CALLBACK InputHook::EnumGamepadsCallback(const DIDEVICEINSTANCEA* pdidInstance, VOID* pContext)
{
    InputHook* pThis = static_cast<InputHook*>(pContext);
    
    // Look for a joystick/gamepad
    if (GET_DIDEVICE_TYPE(pdidInstance->dwDevType) == DI8DEVTYPE_GAMEPAD ||
        GET_DIDEVICE_TYPE(pdidInstance->dwDevType) == DI8DEVTYPE_JOYSTICK)
    {
        pThis->m_deviceCount++;
        return DIENUM_STOP;
    }
    
    return DIENUM_CONTINUE;
}

bool InputHook::InitializeGamepad()
{
    if (!m_directInput) return false;

    m_deviceCount = 0;
    m_directInput->EnumDevices(DI8DEVCLASS_GAMECTRL, EnumGamepadsCallback, this, DIEDFL_ATTACHEDONLY);

    if (m_deviceCount == 0) {
        OutputDebugStringA("[KnyttEnhanced] No gamepad found\n");
        return false;
    }

    HRESULT hr = m_directInput->CreateDevice(GUID_Joystick, &m_gamepadDevice, nullptr);
    if (FAILED(hr)) {
        OutputDebugStringA("[KnyttEnhanced] Failed to create gamepad device\n");
        return false;
    }

    hr = m_gamepadDevice->SetDataFormat(&c_dfDIJoystick2);
    if (FAILED(hr)) {
        OutputDebugStringA("[KnyttEnhanced] Failed to set gamepad data format\n");
        m_gamepadDevice->Release();
        m_gamepadDevice = nullptr;
        return false;
    }

    hr = m_gamepadDevice->SetCooperativeLevel(GetForegroundWindow(), DISCL_FOREGROUND | DISCL_NONEXCLUSIVE);
    if (FAILED(hr)) {
        OutputDebugStringA("[KnyttEnhanced] Failed to set cooperative level\n");
    }

    m_gamepadDevice->Acquire();

    DIPROPRANGE diprg;
    diprg.diph.dwSize = sizeof(DIPROPRANGE);
    diprg.diph.dwHeaderSize = sizeof(DIPROPHEADER);
    diprg.diph.dwHow = DIPH_BYOFFSET;
    diprg.lMin = -1000;
    diprg.lMax = 1000;

    m_gamepadDevice->SetProperty(DIPROP_RANGE, &diprg.diph);

    OutputDebugStringA("[KnyttEnhanced] Gamepad initialized successfully\n");
    return true;
}

void InputHook::UpdateGamepadState()
{
    if (!m_gamepadDevice) return;

    DIJOYSTATE2 js;
    HRESULT hr = m_gamepadDevice->GetDeviceState(sizeof(DIJOYSTATE2), &js);

    if (FAILED(hr)) {
        m_gamepadDevice->Acquire();
        return;
    }

    m_gamepadState.leftStickX = js.lX / 1000.0f;
    m_gamepadState.leftStickY = -js.lY / 1000.0f;
    m_gamepadState.rightStickX = js.lZ / 1000.0f;
    m_gamepadState.rightStickY = -js.lRz / 1000.0f;

    m_gamepadState.leftTrigger = (js.lVX + 1000.0f) / 2000.0f;
    m_gamepadState.rightTrigger = (js.lVY + 1000.0f) / 2000.0f;

    m_gamepadState.dpadUp = (js.rgdwPOV[0] == 0 || js.rgdwPOV[0] == 4500 || js.rgdwPOV[0] == 31500);
    m_gamepadState.dpadDown = (js.rgdwPOV[0] == 18000 || js.rgdwPOV[0] == 13500 || js.rgdwPOV[0] == 22500);
    m_gamepadState.dpadLeft = (js.rgdwPOV[0] == 27000 || js.rgdwPOV[0] == 22500 || js.rgdwPOV[0] == 31500);
    m_gamepadState.dpadRight = (js.rgdwPOV[0] == 9000 || js.rgdwPOV[0] == 4500 || js.rgdwPOV[0] == 13500);

    m_gamepadState.buttonA = (js.rgbButtons[0] & 0x80) != 0;
    m_gamepadState.buttonB = (js.rgbButtons[1] & 0x80) != 0;
    m_gamepadState.buttonX = (js.rgbButtons[2] & 0x80) != 0;
    m_gamepadState.buttonY = (js.rgbButtons[3] & 0x80) != 0;
    m_gamepadState.buttonLB = (js.rgbButtons[4] & 0x80) != 0;
    m_gamepadState.buttonRB = (js.rgbButtons[5] & 0x80) != 0;
    m_gamepadState.buttonBack = (js.rgbButtons[6] & 0x80) != 0;
    m_gamepadState.buttonStart = (js.rgbButtons[7] & 0x80) != 0;
}

void InputHook::Update()
{
    UpdateGamepadState();

    if (m_gamepadState.buttonY) {
        ToggleSettingsMenu();
    }

    if (m_settingsMenuOpen) {
        return;
    }

    SimulateKeyboardInput(m_gamepadState);
}

void InputHook::SimulateKeyboardInput(const GamepadState& state)
{
    bool moveUp = (state.leftStickY > 0.3f) || (state.dpadUp);
    bool moveDown = (state.leftStickY < -0.3f) || (state.dpadDown);
    bool moveLeft = (state.leftStickX < -0.3f) || (state.dpadLeft);
    bool moveRight = (state.leftStickX > 0.3f) || (state.dpadRight);
}
