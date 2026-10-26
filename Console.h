//
// Created by c4ner on 9/21/2026.
//

#ifndef INC_1_SEMESTR_CONSOLE_H
#define INC_1_SEMESTR_CONSOLE_H
#include "ConfigManager_FOR1_DOP.h"
#include "InputManager.h"
#include "Spawner.h"
#include <functional>


class Console {
    using CommandAction = std::function<void(float)>;
    std::unordered_map<std::string, CommandAction> _commands;

    InputManager& _inputManager;
    Spawner& _spawner;
    ConfigManager_FOR1_DOP& _config;
    Logger& _logger;

    bool _isShow = false;
    std::string _inputBuffer;

    void ExecuteCommand(const std::string& command);

    public:
    explicit Console(InputManager& inputManager, Spawner& spawner, ConfigManager_FOR1_DOP& config, Logger& logger );
    ~Console();


    void Update();
    void Draw() const;

};


#endif //INC_1_SEMESTR_CONSOLE_H