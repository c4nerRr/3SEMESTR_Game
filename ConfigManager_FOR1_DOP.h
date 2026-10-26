//
// Created by c4ner on 9/18/2026.
//

#ifndef INC_1_SEMESTR_CONFIGMANAGER_FOR1_DOP_H
#define INC_1_SEMESTR_CONFIGMANAGER_FOR1_DOP_H
#include <unordered_map>
#include <sstream>

#include "Logger.h"
#include <functional>


class ConfigManager_FOR1_DOP {
    private:
    using CommandAction = std::function<bool(float)>;
    std::unordered_map<std::string, CommandAction> _commands;

    std::unordered_map<std::string, float> txtFile;
    Logger& log;

    public:
    explicit ConfigManager_FOR1_DOP(Logger& logger);

    ~ConfigManager_FOR1_DOP();

    bool Load(const std::string& file);
    float Get(const std::string& key);

};


#endif //INC_1_SEMESTR_CONFIGMANAGER_FOR1_DOP_H