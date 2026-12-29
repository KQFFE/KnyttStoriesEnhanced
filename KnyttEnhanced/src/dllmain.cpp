#include <windows.h>
#include <new>
#include "config.h"
#include "input_hook.h"

namespace
{
    INIT_ONCE configOnce = INIT_ONCE_STATIC_INIT;
    Config* config = nullptr;

    BOOL CALLBACK InitializeConfig(PINIT_ONCE, PVOID, PVOID*)
    {
        config = new (std::nothrow) Config("KnyttEnhanced.ini");
        if (!config) return FALSE;
        config->Load();
        return TRUE;
    }

    bool EnsureConfig()
    {
        return InitOnceExecuteOnce(&configOnce, InitializeConfig, nullptr, nullptr) != FALSE;
    }
}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH) DisableThreadLibraryCalls(module);
    return TRUE;
}

extern "C" __declspec(dllexport) DWORD WINAPI StartController(LPVOID context)
{
    return ControllerInput::Run(context);
}

extern "C" __declspec(dllexport) void GetSettings(float* volume, int* displayMode, int* graphicsQuality)
{
    if (!volume || !displayMode || !graphicsQuality || !EnsureConfig()) {
        OutputDebugStringW(L"[KnyttEnhanced] Unable to read settings.\n");
        return;
    }
    *volume = config->GetVolume();
    *displayMode = config->GetDisplayMode();
    *graphicsQuality = config->GetGraphicsQuality();
}

extern "C" __declspec(dllexport) void SetSettings(float volume, int displayMode, int graphicsQuality)
{
    if (!EnsureConfig()) {
        OutputDebugStringW(L"[KnyttEnhanced] Unable to update settings.\n");
        return;
    }
    config->SetVolume(volume);
    config->SetDisplayMode(displayMode);
    config->SetGraphicsQuality(graphicsQuality);
    config->Save();
}
