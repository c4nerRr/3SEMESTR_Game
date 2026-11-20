cmake_minimum_required(VERSION 4.0)
project(1_SEMESTR)

set(CMAKE_CXX_STANDARD 20)

include(FetchContent)
FetchContent_Declare(
        raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG        master
        GIT_SHALLOW    ON
)
FetchContent_MakeAvailable(raylib)

add_executable(1_SEMESTR main.cpp
        Camera.cpp
        Camera.h
        Enemy.cpp
        Enemy.h
        Spawner.cpp
        Spawner.h
        Logger.cpp
        Logger.h
        ProfilerTIME.cpp
        ProfilerTIME.h
        IGameObject.h
        Target.cpp
        Target.h
        Platform.cpp
        Platform.h
        pre_main.cpp
        pre_main.h
        ConfigManager_FOR1_DOP.cpp
        ConfigManager_FOR1_DOP.h
        config.txt
        InputManager.cpp
        InputManager.h
        Console.cpp
        Console.h
        GameWorld.cpp
        GameWorld.h
        IDrawable.h
        IUpdatable.h
        WorldEditor.cpp
        WorldEditor.h
        StaticCube.cpp
        StaticCube.h
        LevelManager.cpp
        LevelManager.h
        Render.cpp
        Render.h
        OccluderPlane.cpp
        OccluderPlane.h
        PhysicsWorld.cpp
        PhysicsWorld.h
        IPhysical.h
        PhysBall.cpp
        PhysBall.h
        PhysBox.cpp
        PhysBox.h
        PhysPin.cpp
        PhysPin.h
        DynamicBVH.cpp
        DynamicBVH.h
)
target_link_libraries(1_SEMESTR PRIVATE raylib)
