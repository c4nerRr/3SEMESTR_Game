//
// Created by c4ner on 10/5/2026.
//

#ifndef INC_1_SEMESTR_WORLDEDITOR_H
#define INC_1_SEMESTR_WORLDEDITOR_H
#include "Camera.h"
#include "GameWorld.h"
#include "raylib.h"
#include "StaticCube.h"


class WorldEditor {

    enum class Tool {NONE, CUBE_1, CUBE_10, PLAYER, CAMERA, OCCLUDER_PLANE};
    Tool _currTool = Tool::NONE;
    Vector3 p1 = {-1000.0f, -1.0f, -1000.0f};
    Vector3 p2 = {-1000.0f, -1.0f, 1000.0f};
    Vector3 p3 = {1000.0f, -1.0f, 1000.0f};
    Vector3 p4 = {1000.0f, -1.0f, -1000.0f};


    GameWorld& _world;
    GameCamera& _camera;
    InputManager& _inputManager;

    Target *_target = nullptr;

    Vector2 _mousePos;

    std::string _debugMessage;

    void One();
    void Two();
    void Three();
    void Four();
    void Five();
    void Return();

    public:
    explicit WorldEditor(GameWorld& gw_, GameCamera& camera,InputManager& inputManager_);
    ~WorldEditor();

    void Update();
    void Draw() const;

    void SetTarget(Target *target_);

    void Ray_();
    void RayDelete_();
};


#endif //INC_1_SEMESTR_WORLDEDITOR_H