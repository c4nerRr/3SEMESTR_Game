//
// Created by c4ner on 9/15/2026.
//

#include "pre_main.h"
#include "Platform.h"
#include "Spawner.h"
#include "Target.h"
#include <raylib.h>

pre_main::pre_main() : _camera(Vector3(0.0f, 50.0f, -50.0f), Vector3(0, 0, 0), Vector3(0, 1.0f, 0), _logger, _inputManager), _config(_logger), _worldEditor(_world, _camera, _inputManager)
{
    InitWindow(900, 700, "3DRaylib_Chepyha");
    _enemyModel = LoadModel("cmake-build-debug/model/samurai.obj");

    auto target = std::make_unique<Target>();
    Target* targetRTP = target.get();

    auto spawner = std::make_unique<Spawner>();
    Spawner* spawnerRTP = spawner.get();

    spawnerRTP->SetTarget(targetRTP);
    spawnerRTP->SetGWorld(&_world);
    spawnerRTP->SetModel(&_enemyModel);

    _console = std::make_unique<Console>(_inputManager, *spawnerRTP, _config, _logger);
    _camera.SetTarget(targetRTP);
    _worldEditor.SetTarget(targetRTP);

    _world.AddObject(std::make_unique<Platform>());
    _world.AddObject(std::move(target));
    _world.AddObject(std::move(spawner));

}

pre_main::~pre_main() {
    UnloadModel(_enemyModel);
    CloseWindow();
}

void pre_main::Run() {
    while (!WindowShouldClose()) {
        _profiler.BeginFrame();
        {
            ProfilerTIME::ScopeMarker frameMarker("Full_Frame", _profiler);
            float deltaTime = GetFrameTime();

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
                _world.SyncSpatialGrid(); //записати актуальне положення обжектів у сєтку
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