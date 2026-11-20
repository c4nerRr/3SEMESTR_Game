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
    float massBallMain = 5.0f;
    float massBall1 = 2.0f;
    float massBall2 = 3.0f;

    float kegli10mass = 1.0f;

    const float largeBallRadius = 3.0f;
    const float largeBallMass = 5.0f;
    const float ballStartFraction = 0.6f;

    const float kegli100Mass = 1.0f;

    const float Dop2Kegli = 1.0f;
    const float Dop2BallMass = 5.0f;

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