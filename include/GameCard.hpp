#pragma once

#include <string>

class GameCard
{
public:
    GameCard(std::string gameName, std::string gamePath)
    {
        g_name = gameName;
        g_path = gamePath;
    }
    
    const std::string& getGameName() const { return g_name; }
    const std::string& getGamePath() const { return g_path; }


private:
    std::string g_name;
    std::string g_path;
};