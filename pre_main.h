//
// Created by c4ner on 9/15/2026.
//

#ifndef INC_1_SEMESTR_PRE_MAIN_H
#define INC_1_SEMESTR_PRE_MAIN_H
#include "Camera.h"
#include "ConfigManager_FOR1_DOP.h"
#include "Console.h"
#include "GameWorld.h"
#include "Logger.h"
#include "Platform.h"
#include "ProfilerTIME.h"
#include "Render.h"
#include "Spawner.h"
#include "Target.h"
#include "WorldEditor.h"


class pre_main {
    private:
    enum class AppState{GAME, EDITOR};
    AppState appState = AppState::GAME;

    Logger _logger{};
    InputManager _inputManager{};
    GameCamera _camera;
    ProfilerTIME _profiler{};
    ConfigManager_FOR1_DOP _config;
    PhysicsWorld _phys;
    std::unique_ptr<Console> _console;

    GameWorld _world{_phys};
    Model _enemyModel{};

    WorldEditor _worldEditor;

    Render _render{};

    Model _ballModel{};
    Model _boxModel{};

    public:
        pre_main();
        ~pre_main();
        void Run();

};


#endif //INC_1_SEMESTR_PRE_MAIN_H