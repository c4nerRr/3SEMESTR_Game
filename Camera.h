//
// Created by c4ner on 9/10/2026.
//
#pragma once
#include <raylib.h>

#include "InputManager.h"
#include "Logger.h"
#include "Target.h"

#ifndef INC_1_SEMESTR_CAMERA_H
#define INC_1_SEMESTR_CAMERA_H

class GameCamera {

private:
    Logger& _logger;
    Camera3D camera3D_MY{};
    Vector3 initialPosition{};
    Vector3 initialTarget{};
    float  moveSpeed = 20.0f;

    InputManager& _inputManager;
    float lookSensitivity = 0.15f;
    //Target* _target = nullptr;

public:
    GameCamera(Vector3 position, Vector3 target, Vector3 up, Logger& logger, InputManager& _input);
    ~GameCamera();

    [[nodiscard]] Camera3D GetCamera() const;
    void Update(float deltaTime);

    //void SetTarget(Target* target_);
    void SetPosition(Vector3 position_);

};




#endif //INC_1_SEMESTR_CAMERA_H