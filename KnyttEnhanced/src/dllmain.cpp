#include <windows.h>
#include <dinput.h>
#include <d3d9.h>
#include <vector>
#include <cmath>

#pragma comment(lib, "dinput8.lib")
#pragma comment(lib, "dxguid.lib")
#pragma comment(lib, "d3d9.lib")
#pragma comment(lib, "winmm.lib")

// Forward declarations
class Config;
class InputHook;
class GraphicsHook;
class SettingsMenu;

// Global instances
Config* g_config = nullptr;
InputHook* g_inputHook = nullptr;
GraphicsHook* g_graphicsHook = nullptr;
SettingsMenu* g_settingsMenu = nullptr;

// Include headers
#include "config.h"
#include "input_hook.h"
#include "graphics_hook.h"
#include "settings_menu.h"

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved)
{
    switch (ul_reason_for_call)
    {
        case DLL_PROCESS_ATTACH:
        {
            DisableThreadLibraryCalls(hModule);
            
            OutputDebugStringA("[KnyttEnhanced] DLL attached\n");
            
            // Initialize configuration
            g_config = new Config("KnyttEnhanced.ini");
            g_config->Load();
            
            OutputDebugStringA("[KnyttEnhanced] Config loaded\n");
            
            // Initialize hooks
            g_inputHook = new InputHook(g_config);
            g_graphicsHook = new GraphicsHook(g_config);
            g_settingsMenu = new SettingsMenu(g_config);
            
            // Install hooks
            g_inputHook->Install();
            g_graphicsHook->Install();
            
            OutputDebugStringA("[KnyttEnhanced] Hooks installed\n");
            break;
        }
        case DLL_PROCESS_DETACH:
        {
            if (g_settingsMenu) {
                delete g_settingsMenu;
                g_settingsMenu = nullptr;
            }
            if (g_graphicsHook) {
                delete g_graphicsHook;
                g_graphicsHook = nullptr;
            }
            if (g_inputHook) {
                delete g_inputHook;
                g_inputHook = nullptr;
            }
            if (g_config) {
                g_config->Save();
                delete g_config;
                g_config = nullptr;
            }
            OutputDebugStringA("[KnyttEnhanced] DLL detached\n");
            break;
        }
        case DLL_THREAD_ATTACH:
        case DLL_THREAD_DETACH:
            break;
    }
    return TRUE;
}

// Export function to get current settings
extern "C" __declspec(dllexport) void GetSettings(float* volume, int* displayMode, int* graphicsQuality)
{
    if (g_config) {
        *volume = g_config->GetVolume();
        *displayMode = g_config->GetDisplayMode();
        *graphicsQuality = g_config->GetGraphicsQuality();
    }
}

// Export function to update settings
extern "C" __declspec(dllexport) void SetSettings(float volume, int displayMode, int graphicsQuality)
{
    if (g_config) {
        g_config->SetVolume(volume);
        g_config->SetDisplayMode(displayMode);
        g_config->SetGraphicsQuality(graphicsQuality);
        g_config->Save();
    }
}
