//
// Created by c4ner on 9/21/2026.
//

#include "Console.h"
#include <sstream>


void Console::ExecuteCommand(const std::string &command) {
    std::istringstream stream(command);
    std::string key;
    if (!(stream >> key)) {
        return;
    }
    if (key == "ReloadConfig") {
        if (_config.Load("config.txt")) {
            float newMinSpeed = _config.Get("MinSpeed");
            float newMaxSpeed = _config.Get("MaxSpeed");
            auto newMaxEnemies = static_cast<unsigned int>( _config.Get("MaxEnemies"));
            float newSpawnTime = _config.Get("SpawnPeriod");
            float logLife = _config.Get("LogLifeTime");

            _spawner.SetSpeed(newMinSpeed, newMaxSpeed);
            _spawner.SetSpawnTime(newSpawnTime);
            _spawner.SetMaxEnemies(newMaxEnemies);
            _logger.SetMaxLifeTime(logLife);

            _logger.Log("Config reloaded successfully!");
        }
        else
        {
            _logger.Log("Config reloaded failed!");
        }
        return;
    }


    float value{};
    if (!(stream >> value)) {
        _logger.Log("ERROR: Missing or invalid value for " + key);
        return;
    }

    if (_commands.contains(key)) {
        _commands[key](value);
    }
    else {
        _logger.Log("ERROR: Unknown key!" + key);
    }
}


//---------------------------------------------------


Console::Console(InputManager &inputManager, Spawner &spawner, ConfigManager_FOR1_DOP &config, Logger &logger) : _inputManager(inputManager), _spawner(spawner), _config(config),_logger(logger)
{
    _commands["MinSpeed"] = [this](const float value) {
      if (value < 0.1f || value > 10.0f) {
          _logger.Log("ERROR: Invalid value! MinSpeed must be >0 && <10");
          return;
      }
        _spawner.SetSpeed(value, _spawner.GetMaxSpeed());
        _logger.Log("MinSpeed set to " + std::to_string(value));
    };
    _commands["MaxSpeed"] = [this](const float value) {
        if (value < 10.0f || value > 40.0f) {
                _logger.Log("ERROR: Invalid value! Max speed must be >10 && <40");
                return;
        }
        _spawner.SetSpeed(_spawner.GetMinSpeed(), value);
        _logger.Log("MaxSpeed set to " + std::to_string(value));
    };
    _commands["SpawnPeriod"] = [this](const float value) {
        if (value < 0.1f || value > 20.0f) {
            _logger.Log("ERROR: Invalid value! SpawnPeriod must be >0 && <20");
            return;
        }
        _spawner.SetSpawnTime(value);
        _logger.Log("SpawnPeriod set to " + std::to_string(value));
    };
    _commands["MaxEnemies"] = [this](const float value) {
        const auto floatValue = static_cast<unsigned int>(value);
        if (floatValue < 1 || floatValue > 100) {
            _logger.Log("ERROR: MaxEnemy must be >1 && <100");
            return;
        }
        _spawner.SetMaxEnemies(floatValue);
        _logger.Log("MaxEnemies set to " + std::to_string(floatValue));
    };
    _commands["LogLifeTime"] = [this](const float value) {
        if (value <= 2.0f || value > 10.0f) {
            _logger.Log("ERROR: Invalid value! LogLifeTime must be >=2 && <10");
            return;
        }
        _logger.SetMaxLifeTime(value);
        _logger.Log("LogLifeTime set to " + std::to_string(value));
    };
}

Console::~Console() = default;

void Console::Draw() const {
    if (!_isShow) {
        return;
    }
    DrawRectangle(0,0,GetScreenWidth(), static_cast<int>(GetScreenHeight() * 0.5), Fade(BLACK, 0.3f));
    constexpr unsigned int thickness = 3;
    int y = static_cast<int>(GetScreenHeight() * 0.5) - 30;
    DrawRectangleLinesEx(
        (Rectangle){0,0,static_cast<float>(GetScreenWidth()), static_cast<float>(GetScreenHeight() * 0.5)}, thickness, Fade(GREEN, 0.7f));
    DrawText(_inputBuffer.c_str(), 10, y,20, GREEN);

    int baseX = static_cast<int>(GetScreenWidth() * 0.5f) + 150; //NOLINT
    int baseY = static_cast<int>(GetScreenHeight() * 0.5f) -330; //NOLINT

    DrawText("You have 5 parameters: ", baseX, baseY, 20, GREEN);

    DrawText(TextFormat("1) MinSpeed  [%.2f]", _spawner.GetMinSpeed()), baseX, baseY + 30, 18, GREEN);
    DrawText(TextFormat("2) MaxSpeed [%.2f]", _spawner.GetMaxSpeed()), baseX, baseY + 60, 18, GREEN);
    DrawText(TextFormat("3) MaxEnemies [%.u]", _spawner.GetMaxEnemies()) ,baseX, baseY + 90, 18, GREEN);
    DrawText(TextFormat("4) SpawnPeriod [%.2f]", _spawner.GetSpawnTime()), static_cast<int>(GetScreenWidth() * 0.5) + 150, static_cast<int>(GetScreenHeight() * 0.5) - 210, 18, GREEN);
    DrawText(TextFormat("5) LogLifeTime [%.2f] ", _logger.GetMaxLifeTime()), static_cast<int>(GetScreenWidth() * 0.5) + 150, static_cast<int>(GetScreenHeight() * 0.5) - 180, 18, GREEN);
    DrawText("YOU CAN CHANGE ONLY THESE PARAMETRES. FOR EXAMPLE: MinSpeed 10", static_cast<int>(GetScreenWidth() * 0.5) - 440, static_cast<int>(GetScreenHeight() * 0.5), 18, BLACK);

}

void Console::Update() {
    if (_inputManager.PressF5()) {
        ExecuteCommand("ReloadConfig");
    }
    if(_inputManager.PressGrave()) {
        _logger.Log("~  - Done.");
        _isShow = !_isShow;
        _inputManager.SetIgnoreGameInput(_isShow);
    }

    if (_isShow) { // -- true
        unsigned int charPressed = GetCharPressed();
        while (charPressed > 0) {
            if (charPressed >= 32 && charPressed <= 125) {
                _inputBuffer += static_cast<char>(charPressed);
            }
            charPressed = GetCharPressed();
        }
            if (_inputManager.PressBackSpace() && !_inputBuffer.empty()) {
                _inputBuffer.pop_back();
            }
            if (_inputManager.PressEnter()) {
                ExecuteCommand(_inputBuffer);
                _inputBuffer.clear();
            }
        }
    }