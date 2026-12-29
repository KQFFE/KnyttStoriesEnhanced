#pragma once
#include <string>
#include <windows.h>

class Config
{
public:
    Config(const std::string& filename);
    ~Config();

    void Load();
    void Save();

    // Getters
    float GetVolume() const { return m_volume; }
    int GetDisplayMode() const { return m_displayMode; }
    int GetGraphicsQuality() const { return m_graphicsQuality; }
    bool IsGamepadEnabled() const { return m_gamepadEnabled; }

    // Setters
    void SetVolume(float volume);
    void SetDisplayMode(int mode); // 0=windowed, 1=fullscreen, 2=borderless
    void SetGraphicsQuality(int quality); // 0=legacy, 1=upscaled+sharpened
    void SetGamepadEnabled(bool enabled);

    // Helper to get relative path
    std::string GetConfigPath() const;

private:
    std::string m_filename;
    float m_volume;
    int m_displayMode;
    int m_graphicsQuality;
    bool m_gamepadEnabled;

    // INI file helpers
    std::string GetPrivateProfileString(const char* section, const char* key, const char* defaultValue);
    int GetPrivateProfileInt(const char* section, const char* key, int defaultValue);
    float GetPrivateProfileFloat(const char* section, const char* key, float defaultValue);
    void WritePrivateProfileString(const char* section, const char* key, const char* value);
    void WritePrivateProfileInt(const char* section, const char* key, int value);
    void WritePrivateProfileFloat(const char* section, const char* key, float value);
};
