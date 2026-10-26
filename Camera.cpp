//
// Created by c4ner on 9/10/2026.
//
#include <raylib.h>
#include "Camera.h"
#include "Logger.h"

GameCamera::GameCamera(Vector3 position, Vector3 target, Vector3 up, Logger& logger, InputManager& _input) : _logger(logger), initialPosition(), initialTarget(), _inputManager(_input) {
    camera3D_MY.position = position;
    initialPosition = position;
    camera3D_MY.target = target;
    initialTarget = target;
    camera3D_MY.up = up;
    camera3D_MY.fovy = 45.0f; //кут огляду
    camera3D_MY.projection = CAMERA_PERSPECTIVE; //каже рейлібу шо в нас не ізометрія а обична 3д-ха
}

GameCamera::~GameCamera() = default;

Camera3D GameCamera::GetCamera() const {
   return camera3D_MY;
}
void GameCamera::Update(float deltaTime) {
    float step = moveSpeed * deltaTime; //саме в цьому кроці вичисляєм сдвіг

    if (_inputManager.PressW()) {
        camera3D_MY.position.z += step;
        camera3D_MY.target.z += step;
    }
    if (_inputManager.PressS()) {
        camera3D_MY.position.z -= step;
        camera3D_MY.target.z -= step;
    }
    if (_inputManager.PressA()) {
        camera3D_MY.position.x += step;
        camera3D_MY.target.x += step;
    }
    if (_inputManager.PressD()) {
        camera3D_MY.position.x -= step;
        camera3D_MY.target.x -= step;
    }

    if (_inputManager.PressF12()) {
        _logger.Log("Camera position reset!");
        camera3D_MY.position = initialPosition;
        camera3D_MY.target = initialTarget;
    }
    if (_target != nullptr) {
        camera3D_MY.target = _target->GetPosition();
    }
}

void GameCamera::SetTarget(Target *target_) {
    _target = target_;
}

void GameCamera::SetPosition(Vector3 position_) {
    camera3D_MY.position = position_;
}
