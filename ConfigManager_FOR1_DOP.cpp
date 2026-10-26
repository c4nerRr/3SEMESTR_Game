//
// Created by c4ner on 9/18/2026.
//

#include "ConfigManager_FOR1_DOP.h"

#include <cmath>
#include <fstream>
using namespace std;

ConfigManager_FOR1_DOP::ConfigManager_FOR1_DOP(Logger& logger) : log(logger) {
    _commands["MinSpeed"] = [this](float key) {
        if (key <= 0.1f || key > 10.0f) {
            log.Log("ERROR: ConfigManager -> MinSpeed must be <= 0.1 and >= 10" );
            return false;
        }
        return true;
    };

    _commands["MaxSpeed"] = [this](float key) {
        if ((key <= 10.0f || key > 40.0f)) {
            log.Log("ERROR: ConfigManager -> MaxSpeed must be <= 10 and >= 40.0" );
            return false;
        }
        return true;
    };
    _commands["SpawnPeriod"] = [this](float key) {
        if (key < 0.1f || key > 20.0f) {
            log.Log("ERROR: ConfigManager -> SpawnPeriod must be min 0.1, max 20" );
            return false;
        }
        return true;
    };

    _commands["MaxEnemies"] = [this](float key) {
        if (key < 1 || key > 100) {
            log.Log("ERROR: ConfigManager -> MaxEnemies must be >= 1 and <= 100");
            return false;
        }
        if (key - std::floor(key) != 0.0f ) {
            log.Log("ERROR: ConfigManager -> MaxEnemies must be a whole number!");
            return false;
        }
        return true;
    };

    _commands["LogLifeTime"] = [this](float key) {
        if (key <= 2.0f || key > 10.0f) {
            log.Log("ERROR: ConfigManager -> LogLifeTime must be <= 2 and >= 10" );
            return false;
        }
        return true;
    };
}

ConfigManager_FOR1_DOP::~ConfigManager_FOR1_DOP() = default;

bool ConfigManager_FOR1_DOP::Load(const std::string& file) {
    ifstream _file(file);
    if (!_file.is_open()) {
        log.Log("ERROR: ConfigManager -> Cannot open file");
        return false;
    }
    std::string line;
    std::unordered_map<std::string, float> _tempMap;


    while (getline(_file, line)) {
        istringstream ss(line);
        string key;
        string strvalue;

        if (!(ss >> key >> strvalue)) { //строка пуста або нема 2 слів - скіііп
           continue;
        }
        if (!_commands.contains(key)) {
            log.Log("ERROR: ConfigManager -> Invalid key found: " + key);
            return false;
        }

        try {
            size_t pos;
            float value = std::stof(strvalue, &pos); //конв текст у число

            if (pos != strvalue.length()) {
                log.Log("ERROR: ConfigManager -> Trash after number in key ->  " + strvalue);
                return false;
            }

            if (!_commands[key](value)) {
                return false;
            }

            _tempMap[key] = value;
        }
        catch (const std::invalid_argument&) {
            log.Log("ERROR: ConfigManager -> Value is not a number " + key); //не число
            return false;
        }
        catch (const std::out_of_range&) {
            log.Log("ERROR: ConfigManager -> Value is out of range: " + key); //велике число
            return false;
        }

    }
    _file.close();

    if (_tempMap.size() != 5) {
        log.Log("ERROR: ConfigManager -> Missing parameters in config!!!!!!");
        return false;
    }
    txtFile = std::move(_tempMap);
    return true;
}

float ConfigManager_FOR1_DOP::Get(const std::string &key) {
    if (!txtFile.contains(key)) {
        log.Log("ERROR: ConfigManager -> Cannot find key");
        return 0;
    }
    return txtFile[key];
}