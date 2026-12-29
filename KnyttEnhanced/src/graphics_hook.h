#pragma once
#include <windows.h>
#include <d3d9.h>
#include "config.h"

class GraphicsHook
{
public:
    GraphicsHook(Config* config);
    ~GraphicsHook();

    void Install();
    void Shutdown();

private:
    Config* m_config;
    IDirect3D9* m_d3d9;
    IDirect3DDevice9* m_device;
    IDirect3DTexture9* m_upscaleTexture;
    bool m_isInstalled;

    void ApplyUpscalingFilter();
    void ApplyDisplayMode();
};
