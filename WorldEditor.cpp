//
// Created by c4ner on 10/5/2026.
//

#include "WorldEditor.h"

#include "LevelManager.h"
#include "OccluderPlane.h"
#include "raylib.h"



void WorldEditor::One() {
    _currTool = Tool::CUBE_1;
}

void WorldEditor::Two() {
    _currTool = Tool::CUBE_10;
}

void WorldEditor::Three() {
    _currTool = Tool::CAMERA;
}

void WorldEditor::Four() {
    _currTool = Tool::PLAYER;
}

void WorldEditor::Five() {
    _currTool = Tool::OCCLUDER_PLANE;
}

void WorldEditor::Return() {
    _currTool = Tool::NONE;
}


WorldEditor::WorldEditor(GameWorld &gw_, GameCamera &camera, InputManager &inputManager_) : _world(gw_),
    _camera(camera), _inputManager(inputManager_), _mousePos()
{

}

WorldEditor::~WorldEditor() = default;

void WorldEditor::Update() {
    if (_inputManager.Press1()) {
        One();
        _debugMessage = "CUBE 1X1 SET!";
        return;
    }
    if (_inputManager.Press2()) {
        Two();
        _debugMessage = "CUBE 10X10 TARGET SET!";
        return;
    }
    if (_inputManager.Press3()) {
        Three();
        _debugMessage = "CAMERA POSITION SET!";
        return;
    }
    if (_inputManager.Press4()) {
        Four();
        _debugMessage = "PLAYER TARGET SET!";
        return;
    }
    if (_inputManager.Press5()) {
        Five();
        _debugMessage = "DOP.2: OCCLUDER PLANE SET!";
        return;
    }
    if (_inputManager.PressLeftButtonMouse()) {
        Ray_();
        return;
    }
    if (_inputManager.PressRightButtonMouse()) {
        RayDelete_();
        return;
    }
    if (_inputManager.PressF2()) {
        LevelManager::F2SaveLevel(_world, "level.map");
        _debugMessage = "LEVEL SET!";
        return;
    }
    if (_inputManager.PressF3()) {
        LevelManager::F3LoadLevel(_world, "level.map");
        _debugMessage = "LEVEL LOADED!";
        return;
    }

    if (_inputManager.PressF1()) {
        return;
    }
}

void WorldEditor::Draw() const {
    constexpr unsigned int thickness = 3;

    DrawRectangle(0, 0, GetScreenWidth() * 0.35f, GetScreenHeight() * 0.4f, Fade(BLACK, 0.7f)); //NOLINT
    DrawRectangleLinesEx(
       (Rectangle){0,0,static_cast<float>(GetScreenWidth() * 0.35), static_cast<float>(GetScreenHeight() * 0.4)}, thickness, Fade(WHITE, 0.7f));
    DrawText("EDITOR MODE(F1 TO EXIT)", 10,10,20,Fade(WHITE, 0.7f));
    DrawText("1: Cude 1x1", 10,40,20,Fade(WHITE, 0.7f));
    DrawText("2: Cude 10x10", 10,70,20,Fade(WHITE, 0.7f));
    DrawText("3: Camera", 10,100,20,Fade(WHITE, 0.7f));
    DrawText("4: Spawn Player", 10,130,20,Fade(WHITE, 0.7f));
    DrawText("5: Occluder Plane", 10, 160, 20, Fade(WHITE, 0.7f));

    if (!_debugMessage.empty()) {
        DrawText(_debugMessage.c_str(), 10,200,20,Fade(WHITE, 0.7f));
    }
}

void WorldEditor::SetTarget(Target *target_) {
    _target = target_;
}

void WorldEditor::Ray_() {
    _mousePos = GetMousePosition();
    const Ray ray_ = GetScreenToWorldRay(_mousePos, _camera.GetCamera());
    GameWorld::HitResult hitResult = _world.GetClosestCollision(ray_);
    if (hitResult.collision.hit) {
        auto a  = hitResult.collision.point;
        auto normal = hitResult.collision.normal;
        switch (_currTool) {
                case Tool::CUBE_1:
                {
                    a.x += normal.x * 0.5f;
                    a.y += normal.y * 0.5f;
                    a.z += normal.z * 0.5f;
                    _world.AddObject(std::make_unique<StaticCube>(a, 1.0f));
                    break;
                }
                case Tool::CUBE_10:
                {
                    a.x += normal.x * 5.0f; // для куба 1x1
                    a.y += normal.y * 5.0f;
                    a.z += normal.z * 5.0f;
                    _world.AddObject(std::make_unique<StaticCube>(a, 10.0f));
                    break;
                }
                case Tool::CAMERA:
                {
                    a.y += 42.0f;
                    _camera.SetPosition(a);
                    break;
                }
                case Tool::PLAYER:
                {
                    a.y += 1.0f;
                    _target->SetPosition(a);
                    break;
                }
                case Tool::OCCLUDER_PLANE: {
                    a.y += 5.0f;
                    _world.AddObject(std::make_unique<OccluderPlane>(a));
                    break;
                }
                case Tool::NONE:
                {
                    break;
                }
            default:
                break;
        }
    }
}

void WorldEditor::RayDelete_() {
    _mousePos = GetMousePosition();
    const Ray ray_ = GetScreenToWorldRay(_mousePos, _camera.GetCamera());
    GameWorld::HitResult hitResult = _world.GetClosestCollision(ray_);
    if (hitResult.collision.hit) {
        IGameObject* b = hitResult.gameObject;
        if (dynamic_cast<StaticCube*>(b) || dynamic_cast<OccluderPlane*>(b)) {
            _world.DestroyObjects(b);
        }
    }

}
