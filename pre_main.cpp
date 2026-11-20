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
#include "PhysPin.h"
#include "raymath.h"

namespace {
    PhysicsWorld::BroadPhaseStats RunBvhBenchmark(bool dynamic, int movingCount ) {
        PhysicsWorld world;
        world.SetDynamicBroadPhase(dynamic);
        constexpr int columns = 16;
        constexpr int count = columns * columns;
        std::vector<PhysicsWorld::PhyscBody*> bodies;
        std::vector<Vector3> starts;
        bodies.reserve(count);
        starts.reserve(count);

        for (int i = 0; i < count; ++i) {
            PhysicsWorld::PhysicsObject config;

            config.type = PhysicsWorld::PhysicsObject::Type::box;
            config.halfSize = {0.7f, 0.7f, 0.7f};
            config.mass = 1.0f;

            config.position = {static_cast<float>(i % columns) * 1.5f,0.0f,static_cast<float>(i / columns) * 1.5f};

            bodies.push_back(world.CreateBody(config));
            starts.push_back(config.position);
        }
        constexpr int steps = 720; //120 s 600 ізмеряємих шагів
        movingCount = std::clamp(movingCount, 0, count);
        for (int step = 0; step < steps; ++step) {
            const float t = static_cast<float>(step) / 120.0f;
            for (int i = 0; i < movingCount; ++i) {
                Vector3 position = starts[i];
                position.x += 0.6f * std::sin(t + i * 0.37f);
                position.z += 0.6f * std::cos(t * 0.7f + i * 0.19f);
                bodies[i]->position = position;
            }
            world.UpdateBroadPhaseForBenchmark();
        }
        return world.GetBroadPhaseStats(); //копія результатів до удалєнія
    }
}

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

    spawnBall(0.0f, 15.0f, massBallMain);  //осн
    spawnBall(3.0f,  4.0f, massBall2);
    spawnBall(5.0f,  3.0f, massBall1);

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
            _world.AddObject(std::make_unique<PhysBox>( pos, pinHalfSize, kegli10mass, &_boxModel, QuaternionIdentity(), RAYWHITE, BLACK));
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

            _world.AddObject(std::make_unique<PhysBox>(position,pinHalfSize,kegli100Mass,&_boxModel,QuaternionIdentity(),RAYWHITE,BLACK));
        }
    }


    const Vector3 largeBallPosition{largeLaneCenter.x,largeFloorY + largeBallRadius,largeLaneCenter.z+ largeLaneSize.z * 0.5f * ballStartFraction};
    _world.AddObject(std::make_unique<PhysBall>(largeBallPosition,largeBallRadius,largeBallMass,&_ballModel,QuaternionIdentity()));

    //-----
    //краще нічого не чіпать з кеглями бо там на чєсному слові
    const Vector3 dop2Center{0.0f, 8.0f, 80.0f};
    const Vector3 dop2HalfSize{12.0f, 0.5f, 18.0f};

    const float dop2FloorY = dop2Center.y + dop2HalfSize.y;

    _world.AddObject(std::make_unique<PhysBox>(dop2Center,dop2HalfSize,0.0f,&_boxModel,QuaternionIdentity(),DARKGRAY,LIGHTGRAY));

    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col <= row; ++col) {
            const Vector3 position{dop2Center.x + (col - row * 0.5f) * 1.5f,dop2FloorY + 1.0f,dop2Center.z + 5.0f + row * 1.5f};

            _world.AddObject(std::make_unique<PhysPin>(position,Vector3{0.5f, 1.0f, 0.5f},Dop2Kegli,&_boxModel,QuaternionIdentity(),RAYWHITE,BLACK));
        }
    }
    _world.AddObject(std::make_unique<PhysBall>(Vector3{dop2Center.x,dop2FloorY + 1.0f,dop2Center.z - 10.0f},1.0f,Dop2BallMass,&_ballModel,QuaternionIdentity()));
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
            if (_inputManager.PressShift()) {
                const auto& stats = _phys.GetBroadPhaseStats();
                _logger.Log(TextFormat(
                    "BVH %s: %.4f ms, pairs %.1f, samples %llu",
                    _phys.UsesDynamicBroadPhase() ? "dynamic" : "rebuild",
                    stats.AverageMs(),
                    stats.AveragePairs(),
                    static_cast<unsigned long long>(stats.samples)
                ));
                _phys.SetDynamicBroadPhase(
                    !_phys.UsesDynamicBroadPhase()
                );
                _logger.Log(
                    _phys.UsesDynamicBroadPhase()
                        ? "BVH mode: DYNAMIC"
                        : "BVH mode: REBUILD"
                );
            }
            if (_inputManager.PressF6()) {
                _logger.Log("BVH benchmark started");

                for (const int moving : {8, 256}) {
                    for (const bool dynamic : {false, true}) {
                        const auto stats = RunBvhBenchmark(dynamic, moving);
                        _logger.Log(TextFormat("moving=%d/256, %s: %.4f ms, pairs %.1f, samples %llu",moving,dynamic ? "dynamic" : "rebuild",stats.AverageMs(),stats.AveragePairs(),static_cast<unsigned long long>(stats.samples)));
                       //час, кількість кандидатів і число вимірюваних шагів
                    }
                }
                _logger.Log("BVH benchmark finished");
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