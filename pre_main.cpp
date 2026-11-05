//
// Created by c4ner on 9/15/2026.
//

#include "pre_main.h"

#include <algorithm>

#include "Platform.h"
#include "Spawner.h"
#include "Target.h"
#include <raylib.h>

#include "PhysBall.h"
#include "PhysBox.h"
#include "raymath.h"

pre_main::pre_main() : _camera(Vector3(0.0f, 50.0f, -50.0f), Vector3(0, 0, 0), Vector3(0, 1.0f, 0), _logger, _inputManager), _config(_logger), _worldEditor(_world, _camera, _inputManager)
{
    InitWindow(900, 700, "3DRaylib_Chepyha");

    Mesh cudeMesh = GenMeshCube(1.0f, 1.0f, 1.0f);
    _boxModel = LoadModelFromMesh(cudeMesh);

    Mesh sphereMesh = GenMeshSphere(1.0f, 16, 16);
    _ballModel = LoadModelFromMesh(sphereMesh);


    _enemyModel = LoadModel("cmake-build-debug/model/samurai.obj");

    auto target = std::make_unique<Target>();
    Target* targetRTP = target.get();

    auto spawner = std::make_unique<Spawner>();
    Spawner* spawnerRTP = spawner.get();

    spawnerRTP->SetTarget(targetRTP);
    spawnerRTP->SetGWorld(&_world);
    spawnerRTP->SetModel(&_enemyModel);

    _console = std::make_unique<Console>(_inputManager, *spawnerRTP, _config, _logger);
   // _camera.SetTarget(targetRTP);
    _worldEditor.SetTarget(targetRTP);

    _world.AddObject(std::make_unique<Platform>());
    _world.AddObject(std::move(target));
    _world.AddObject(std::move(spawner));

    const float mainWidth = 100.0f;
    const float gap = 5.0f;
    const Vector3 laneSize{50.0f, 1.0f, 50.0f};

    const Vector3 laneCenter{mainWidth / 2.0f + gap + laneSize.x / 2.0f,-1.0f,0.0f};
    const float floorY = laneCenter.y + laneSize.y / 2.0f;

    _world.AddObject(std::make_unique<PhysBox>(laneCenter,Vector3Scale(laneSize, 0.5f),0.0f, &_boxModel,QuaternionIdentity(), DARKGRAY,LIGHTGRAY));

    auto spawnBall = [&](float x, float z, float mass) {
        const float radius = 1.0f;
        Vector3 pos{laneCenter.x + x, floorY + radius, laneCenter.z + z};
        _world.AddObject(std::make_unique<PhysBall>(
            pos, radius, mass, &_ballModel, QuaternionIdentity()));
    };

    spawnBall(0.0f, 15.0f, 5.0f);  //осн
    spawnBall(3.0f,  4.0f, 2.0f);
    spawnBall(5.0f,  3.0f, 2.0f);

    const Vector3 pinHalfSize{0.5f, 1.0f, 0.5f};
    const float firstPinZ = laneCenter.z - 5.0f;
    const float spacing = 1.5f;
    const int rows = 4;

    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col <= row; ++col) {
            Vector3 pos{
                laneCenter.x + (col - row * 0.5f) * spacing,
                floorY + pinHalfSize.y,
                firstPinZ - row * spacing
            };
            _world.AddObject(std::make_unique<PhysBox>( pos, pinHalfSize, 1.0f, &_boxModel, QuaternionIdentity(), RAYWHITE, BLACK));
        }
    }
    const float largeLaneScale = 1.4f;
    const Vector3 largeLaneSize{
        laneSize.x * largeLaneScale,
        laneSize.y,
        laneSize.z * largeLaneScale
    };

    const Vector3 largeLaneCenter{
        -(mainWidth / 2.0f + gap + largeLaneSize.x / 2.0f),
        laneCenter.y,
        laneCenter.z
    };

    const float largeFloorY =
        largeLaneCenter.y + largeLaneSize.y / 2.0f;

    _world.AddObject(std::make_unique<PhysBox>(
        largeLaneCenter,
        Vector3Scale(largeLaneSize, 0.5f),
        0.0f,
        &_boxModel,
        QuaternionIdentity(),
        DARKGRAY,
        LIGHTGRAY
    ));

    // Ровно 100 кеглей, по 10 в каждом ряду.
    const int largeRows = 10;
    const int largeColumns = 10;

    const float largeFirstPinZ =
        largeLaneCenter.z + (firstPinZ - laneCenter.z);

    for (int row = 0; row < largeRows; ++row) {
        for (int col = 0; col < largeColumns; ++col) {
            const Vector3 position{
                largeLaneCenter.x
                    + (col - (largeColumns - 1) * 0.5f) * spacing,
                largeFloorY + pinHalfSize.y,
                largeFirstPinZ - row * spacing
            };

            _world.AddObject(std::make_unique<PhysBox>(
                position,
                pinHalfSize,
                1.0f,
                &_boxModel,
                QuaternionIdentity(),
                RAYWHITE,
                BLACK
            ));
        }
    }

    const float largeBallRadius = 2.0f;
    const float largeBallMass = 5.0f;
    const float ballStartFraction = 0.6f;

    const Vector3 largeBallPosition{
        largeLaneCenter.x,
        largeFloorY + largeBallRadius,
        largeLaneCenter.z
            + largeLaneSize.z * 0.5f * ballStartFraction
    };

    _world.AddObject(std::make_unique<PhysBall>(
        largeBallPosition,
        largeBallRadius,
        largeBallMass,
        &_ballModel,
        QuaternionIdentity()
    ));
}

pre_main::~pre_main() {
    UnloadModel(_enemyModel);
    UnloadModel(_ballModel);
    UnloadModel(_boxModel);
    CloseWindow();
}

void pre_main::Run() {
    constexpr double maxCatchUpTime = 0.25;

    while (!WindowShouldClose()) {
        _profiler.BeginFrame();
        {
            ProfilerTIME::ScopeMarker frameMarker("Full_Frame", _profiler);
            float deltaTime = GetFrameTime();
            if (deltaTime > maxCatchUpTime) {
                TraceLog(LOG_WARNING, "Long frame before physics: %.3f s", deltaTime);
            }

            if (_inputManager.PressF1()) {
                if (appState == AppState::EDITOR) {
                    appState = AppState::GAME;
                }
                else {
                    appState = AppState::EDITOR;
                }
            }

            _camera.Update(deltaTime);
        switch (appState) {
                case AppState::GAME:
                {
                    ProfilerTIME::ScopeMarker updMarker("Upd_Logic", _profiler);

                    _console->Update();
                    _world.Update(deltaTime);
                    _logger.Update(deltaTime);
                }
                break;

                case AppState::EDITOR:
                {
                    _worldEditor.Update();
                }
                break;

                default:
                _logger.Log("ERROR!!!!-> PREMAIN");
                break;
                 }

            //обробка за час якщо за час апдейту вороги змістились/заспавнились ше раз
                _world.ApplyChanges();
                if (appState == AppState:: GAME) {
                    if (_inputManager.PressSpace()) {
                        Ray ray = GetScreenToWorldRay(GetMousePosition(), _camera.GetCamera());
                        auto hit = _phys.Raycast(ray);

                        if (hit.body && hit.body->config.type == PhysicsWorld::PhysicsObject::Type::kryg) {

                            Vector3 camPos = _camera.GetCamera().position;
                            Vector3 ballPos = hit.body->position;

                            Vector3 ballDir = Vector3Subtract(ballPos, camPos); //куда - звідки
                            ballDir = Vector3Normalize(ballDir); //щоб отримати чистий вектор направлення длінной в 1

                            //ballDir.y = 0.0f;
                            //ballDir = Vector3Normalize(ballDir);

                            float hitForce = 50.0f;
                            _phys.ApplyImpulse(hit.body, Vector3Scale(ballDir, hitForce));
                        }
                    }

                    {
                        ProfilerTIME::ScopeMarker physicsMarker("Physics", _profiler);
                        _phys.Step(deltaTime);
                    }

                    _world.SyncPhysics();
                }

                _world.SyncSpatialGrid(); //записати актуальне положення обжектів у сєтку

            const auto collisionEvents = _phys.ConsumeCollisionEvents();

            int beginCount = 0;
            int endCount = 0;

            for (const auto& event : collisionEvents) {
                if (event.type == PhysicsWorld::CollisionEventType::Begin) {
                    ++beginCount;
                }
                else {
                    ++endCount;
                }
            }

            //---------------------------------------


            {
                ProfilerTIME::ScopeMarker rendMarker("Render", _profiler);
                BeginDrawing();
                ClearBackground(BLACK); //шоб не було кіслотності від прєдидущіх кадрів
                BeginMode3D(_camera.GetCamera()); //через получятєля

                //_world.Draw();
               // _render.Draw(_world.GetRenderables(), _camera.GetCamera());
                _render.Draw(_world.GetRenderables(_camera.GetCamera(), 200.0f), _camera.GetCamera());
                _world.DrawDebugGrid();

                EndMode3D();
                _render.Намалювати();
                _logger.Draw();
                _console->Draw();
                _profiler.DrawZapis();

                DrawText(TextFormat("Contacts/frame: begin %d | end %d", beginCount, endCount),10,GetScreenHeight() - 30,20,YELLOW);

                if (appState == AppState::EDITOR) {
                    _worldEditor.Draw();
                }
            }


            {
                ProfilerTIME::ScopeMarker endMarker("End_Draw", _profiler);
                EndDrawing();
            }


        }
    }
}