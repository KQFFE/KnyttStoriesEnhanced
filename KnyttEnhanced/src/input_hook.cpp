#include "input_hook.h"
#include "graphics_hook.h"

#pragma comment(lib, "xinput.lib")

namespace
{
    struct KeyBinding {
        unsigned int mask;
        WORD virtualKey;
        bool extended;
    };

    const KeyBinding bindings[] = {
        { ControllerInput::Up, VK_UP, true },
        { ControllerInput::Down, VK_DOWN, true },
        { ControllerInput::Left, VK_LEFT, true },
        { ControllerInput::Right, VK_RIGHT, true },
        { ControllerInput::Jump, 'S', false },
        { ControllerInput::Walk, 'A', false },
        { ControllerInput::Umbrella, 'D', false },
        { ControllerInput::Hologram, 'W', false },
        { ControllerInput::Info, 'Q', false },
        { ControllerInput::Map, 'M', false },
        { ControllerInput::Pause, VK_ESCAPE, false }
    };

    bool SendKey(const KeyBinding& binding, bool pressed)
    {
        INPUT input = {};
        input.type = INPUT_KEYBOARD;
        input.ki.wScan = static_cast<WORD>(MapVirtualKeyW(binding.virtualKey, MAPVK_VK_TO_VSC));
        if (input.ki.wScan == 0) {
            OutputDebugStringW(L"[KnyttEnhanced] Could not map a keyboard scan code.\n");
            return false;
        }
        input.ki.dwFlags = KEYEVENTF_SCANCODE |
            (binding.extended ? KEYEVENTF_EXTENDEDKEY : 0) |
            (pressed ? 0 : KEYEVENTF_KEYUP);
        if (SendInput(1, &input, sizeof(input)) != 1) {
            OutputDebugStringW(L"[KnyttEnhanced] SendInput failed.\n");
            return false;
        }
        return true;
    }

    bool UpdateKeys(unsigned int desired, unsigned int& current)
    {
        for (const KeyBinding& binding : bindings) {
            const bool wasDown = (current & binding.mask) != 0;
            const bool isDown = (desired & binding.mask) != 0;
            if (wasDown != isDown) {
                if (!SendKey(binding, isDown)) return false;
                if (isDown) current |= binding.mask;
                else current &= ~binding.mask;
            }
        }
        return true;
    }
}

unsigned int ControllerInput::MapGamepad(const XINPUT_GAMEPAD& gamepad)
{
    constexpr SHORT deadzone = XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE;
    const WORD buttons = gamepad.wButtons;
    bool up = (buttons & XINPUT_GAMEPAD_DPAD_UP) || gamepad.sThumbLY > deadzone;
    bool down = (buttons & XINPUT_GAMEPAD_DPAD_DOWN) || gamepad.sThumbLY < -deadzone;
    bool left = (buttons & XINPUT_GAMEPAD_DPAD_LEFT) || gamepad.sThumbLX < -deadzone;
    bool right = (buttons & XINPUT_GAMEPAD_DPAD_RIGHT) || gamepad.sThumbLX > deadzone;

    unsigned int keys = 0;
    if (up && !down) keys |= Up;
    if (down && !up) keys |= Down;
    if (left && !right) keys |= Left;
    if (right && !left) keys |= Right;
    if (buttons & XINPUT_GAMEPAD_A) keys |= Jump;
    if (buttons & (XINPUT_GAMEPAD_X | XINPUT_GAMEPAD_RIGHT_SHOULDER)) keys |= Walk;
    if (buttons & XINPUT_GAMEPAD_B) keys |= Umbrella;
    if (buttons & XINPUT_GAMEPAD_Y) keys |= Hologram;
    if (buttons & XINPUT_GAMEPAD_LEFT_SHOULDER) keys |= Info;
    if (buttons & XINPUT_GAMEPAD_BACK) keys |= Map;
    if (buttons & XINPUT_GAMEPAD_START) keys |= Pause;
    return keys;
}

DWORD WINAPI ControllerInput::Run(LPVOID)
{
    unsigned int pressed = 0;
    for (;;) {
        if (const wchar_t* message = GraphicsHook::TakeFailure()) {
            MessageBoxW(nullptr, message, L"Knytt Enhanced", MB_OK | MB_ICONWARNING);
        }
        DWORD foregroundProcess = 0;
        HWND foreground = GetForegroundWindow();
        if (foreground) GetWindowThreadProcessId(foreground, &foregroundProcess);

        unsigned int desired = 0;
        if (foregroundProcess == GetCurrentProcessId()) {
            for (DWORD i = 0; i < XUSER_MAX_COUNT; ++i) {
                XINPUT_STATE state = {};
                if (XInputGetState(i, &state) == ERROR_SUCCESS) {
                    desired = MapGamepad(state.Gamepad);
                    break;
                }
            }
        }

        if (!UpdateKeys(desired, pressed)) {
            UpdateKeys(0, pressed);
            MessageBoxW(nullptr, L"Controller input could not be sent. Restart the game and check that it is not running as administrator.",
                        L"Knytt Enhanced", MB_OK | MB_ICONERROR);
            return 1;
        }
        Sleep(8);
    }
}
