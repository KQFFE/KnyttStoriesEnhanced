#pragma once

#include <windows.h>
#include <Xinput.h>

namespace ControllerInput
{
    enum Key : unsigned int {
        Up = 1u << 0,
        Down = 1u << 1,
        Left = 1u << 2,
        Right = 1u << 3,
        Jump = 1u << 4,
        Walk = 1u << 5,
        Umbrella = 1u << 6,
        Hologram = 1u << 7,
        Info = 1u << 8,
        Map = 1u << 9,
        Pause = 1u << 10
    };

    unsigned int MapGamepad(const XINPUT_GAMEPAD& gamepad);
    DWORD WINAPI Run(LPVOID);
}
