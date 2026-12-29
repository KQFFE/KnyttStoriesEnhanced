#include "../src/input_hook.h"
#include <cstdio>

namespace
{
    bool Check(const char* name, unsigned int actual, unsigned int expected)
    {
        if (actual == expected) return true;
        std::printf("%s: expected %u, got %u\n", name, expected, actual);
        return false;
    }
}

int main()
{
    using namespace ControllerInput;
    bool ok = true;
    XINPUT_GAMEPAD pad = {};
    ok &= Check("neutral", MapGamepad(pad), 0);

    pad.sThumbLX = XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE;
    ok &= Check("deadzone boundary", MapGamepad(pad), 0);
    ++pad.sThumbLX;
    pad.sThumbLY = -XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE - 1;
    ok &= Check("diagonal stick", MapGamepad(pad), Right | Down);

    pad = {};
    pad.wButtons = XINPUT_GAMEPAD_DPAD_LEFT | XINPUT_GAMEPAD_DPAD_UP | XINPUT_GAMEPAD_A;
    ok &= Check("dpad and jump", MapGamepad(pad), Left | Up | Jump);

    pad.sThumbLX = XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE + 1;
    ok &= Check("opposed directions", MapGamepad(pad), Up | Jump);

    pad = {};
    pad.wButtons = XINPUT_GAMEPAD_A | XINPUT_GAMEPAD_B | XINPUT_GAMEPAD_X |
        XINPUT_GAMEPAD_Y | XINPUT_GAMEPAD_LEFT_SHOULDER | XINPUT_GAMEPAD_BACK |
        XINPUT_GAMEPAD_START;
    ok &= Check("action buttons", MapGamepad(pad), Jump | Umbrella | Walk | Hologram | Info | Map | Pause);

    pad = {};
    pad.wButtons = XINPUT_GAMEPAD_RIGHT_SHOULDER;
    ok &= Check("alternate walk button", MapGamepad(pad), Walk);
    if (ok) std::puts("Controller mapping tests passed.");
    return ok ? 0 : 1;
}
