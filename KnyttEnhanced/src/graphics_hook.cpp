#include "graphics_hook.h"

#pragma comment(lib, "d3d9.lib")
#pragma comment(lib, "dxguid.lib")

GraphicsHook::GraphicsHook(Config* config)
    : m_config(config)
    , m_d3d9(nullptr)
    , m_device(nullptr)
    , m_upscaleTexture(nullptr)
    , m_isInstalled(false)
{
}

GraphicsHook::~GraphicsHook()
{
    Shutdown();
}

void GraphicsHook::Install()
{
    m_isInstalled = true;
    OutputDebugStringA("[KnyttEnhanced] Graphics hook installed\n");
}

void GraphicsHook::Shutdown()
{
    if (m_upscaleTexture) {
        m_upscaleTexture->Release();
        m_upscaleTexture = nullptr;
    }
    m_isInstalled = false;
}

void GraphicsHook::ApplyUpscalingFilter()
{
    if (m_config->GetGraphicsQuality() != 1) {
        return;
    }
}

void GraphicsHook::ApplyDisplayMode()
{
    int mode = m_config->GetDisplayMode();
    
    switch (mode) {
        case 0:
            break;
        case 1:
            break;
        case 2:
            break;
    }
}
