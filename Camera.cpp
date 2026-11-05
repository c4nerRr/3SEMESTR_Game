//
// Created by c4ner on 9/10/2026.
//
#include <raylib.h>
#include "Camera.h"
#include "Logger.h"
#include "raymath.h"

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
    if (_inputManager.IsGameInputIgnored()) {
        return;
    }

    if (_inputManager.PressF12()) {
        camera3D_MY.position = initialPosition;
        camera3D_MY.target = initialTarget;
        _logger.Log("Camera position reset!");
        return;
    }

    // UpdateCameraPro принимает движение в порядке: вперёд, вправо, вверх.
    Vector3 movement{};
    if (_inputManager.PressW()) movement.x += 1.0f;
    if (_inputManager.PressS()) movement.x -= 1.0f;
    if (_inputManager.PressD()) movement.y += 1.0f;
    if (_inputManager.PressA()) movement.y -= 1.0f;
    if (IsKeyDown(KEY_E))       movement.z += 1.0f;
    if (IsKeyDown(KEY_Q))       movement.z -= 1.0f;

    // Чтобы W+D не двигали камеру быстрее, чем одна W.
    movement = Vector3Scale(Vector3Normalize(movement), moveSpeed * deltaTime);

    Vector3 rotation{};
    if (IsMouseButtonDown(MOUSE_BUTTON_MIDDLE)) {
        const Vector2 mouse = GetMouseDelta();
        rotation.x = mouse.x * lookSensitivity;
        rotation.y = mouse.y * lookSensitivity;
    }

    UpdateCameraPro(&camera3D_MY, movement, rotation, 0.0f);
}

void GameCamera::SetPosition(Vector3 position) {
    const Vector3 offset = Vector3Subtract(position, camera3D_MY.position);
    camera3D_MY.position = position;
    camera3D_MY.target = Vector3Add(camera3D_MY.target, offset);
}
