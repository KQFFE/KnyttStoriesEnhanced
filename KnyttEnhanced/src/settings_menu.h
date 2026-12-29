#pragma once
#include <windows.h>
#include "config.h"

class SettingsMenu
{
public:
    SettingsMenu(Config* config);
    ~SettingsMenu();

    void Render();
    void Update();
    
    void Open() { m_isOpen = true; }
    void Close() { m_isOpen = false; }
    void Toggle() { m_isOpen = !m_isOpen; }
    bool IsOpen() const { return m_isOpen; }

private:
    Config* m_config;
    bool m_isOpen;
    int m_selectedOption;
    
    float m_tempVolume;
    int m_tempDisplayMode;
    int m_tempGraphicsQuality;

    void RenderVolumeOption();
    void RenderDisplayOption();
    void RenderGraphicsOption();
    void HandleInput();
};
