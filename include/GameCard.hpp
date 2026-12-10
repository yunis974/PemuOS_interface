#pragma once

#include <string>

class GameCard
{
public:
    GameCard(std::string gameName, std::string gamePath, std::string iconPath)
    {
        g_name = gameName;
        g_path = gamePath;
        g_icon = iconPath;
    }

    const std::string& getGameName() const { return g_name; }
    const std::string& getGamePath() const { return g_path; }
    const std::string& getIconPath() const { return g_icon; }   // "" = pas d'icône


private:
    std::string g_name;
    std::string g_path;
    std::string g_icon;
};
