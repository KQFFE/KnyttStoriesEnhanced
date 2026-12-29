#include "config.h"
#include <shlwapi.h>
#include <cstdio>
#include <cstdlib>

#pragma comment(lib, "shlwapi.lib")

Config::Config(const std::string& filename)
    : m_filename(filename)
    , m_volume(1.0f)
    , m_displayMode(0) // windowed by default
    , m_graphicsQuality(0) // legacy by default
    , m_gamepadEnabled(true)
{
}

Config::~Config()
{
}

std::string Config::GetConfigPath() const
{
    char buffer[MAX_PATH];
    GetModuleFileNameA(nullptr, buffer, MAX_PATH);
    PathRemoveFileSpecA(buffer);
    PathCombineA(buffer, buffer, m_filename.c_str());
    return std::string(buffer);
}

void Config::Load()
{
    std::string path = GetConfigPath();
    
    m_volume = GetPrivateProfileFloat("Audio", "Volume", 1.0f);
    m_displayMode = GetPrivateProfileInt("Display", "Mode", 0);
    m_graphicsQuality = GetPrivateProfileInt("Graphics", "Quality", 0);
    m_gamepadEnabled = GetPrivateProfileInt("Input", "GamepadEnabled", 1) != 0;
}

void Config::Save()
{
    char volumeStr[32];
    sprintf_s(volumeStr, "%.2f", m_volume);
    
    WritePrivateProfileString("Audio", "Volume", volumeStr);
    WritePrivateProfileInt("Display", "Mode", m_displayMode);
    WritePrivateProfileInt("Graphics", "Quality", m_graphicsQuality);
    WritePrivateProfileInt("Input", "GamepadEnabled", m_gamepadEnabled ? 1 : 0);
}

void Config::SetVolume(float volume)
{
    m_volume = (volume < 0.0f) ? 0.0f : (volume > 1.0f) ? 1.0f : volume;
}

void Config::SetDisplayMode(int mode)
{
    m_displayMode = (mode < 0) ? 0 : (mode > 2) ? 2 : mode;
}

void Config::SetGraphicsQuality(int quality)
{
    m_graphicsQuality = (quality < 0) ? 0 : (quality > 1) ? 1 : quality;
}

void Config::SetGamepadEnabled(bool enabled)
{
    m_gamepadEnabled = enabled;
}

std::string Config::GetPrivateProfileString(const char* section, const char* key, const char* defaultValue)
{
    std::string path = GetConfigPath();
    char buffer[256] = {0};
    ::GetPrivateProfileStringA(section, key, defaultValue, buffer, sizeof(buffer), path.c_str());
    return std::string(buffer);
}

int Config::GetPrivateProfileInt(const char* section, const char* key, int defaultValue)
{
    std::string path = GetConfigPath();
    return ::GetPrivateProfileIntA(section, key, defaultValue, path.c_str());
}

float Config::GetPrivateProfileFloat(const char* section, const char* key, float defaultValue)
{
    std::string str = GetPrivateProfileString(section, key, "");
    if (str.empty()) return defaultValue;
    return static_cast<float>(atof(str.c_str()));
}

void Config::WritePrivateProfileString(const char* section, const char* key, const char* value)
{
    std::string path = GetConfigPath();
    ::WritePrivateProfileStringA(section, key, value, path.c_str());
}

void Config::WritePrivateProfileInt(const char* section, const char* key, int value)
{
    char buffer[32];
    sprintf_s(buffer, "%d", value);
    WritePrivateProfileString(section, key, buffer);
}

void Config::WritePrivateProfileFloat(const char* section, const char* key, float value)
{
    char buffer[32];
    sprintf_s(buffer, "%.2f", value);
    WritePrivateProfileString(section, key, buffer);
}
