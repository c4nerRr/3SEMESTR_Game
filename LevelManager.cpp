//
// Created by c4ner on 10/9/2026.
//

#include "LevelManager.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include "StaticCube.h"
#include "OccluderPlane.h"

LevelManager::LevelManager() = default;
LevelManager::~LevelManager() = default;

void LevelManager::F2SaveLevel(const GameWorld &world, const std::string &path) {
    std::ofstream out(path);
    if (!out.is_open()) {
        std::cerr << "Error opening file " << path << '\n'; //в консоль
        return;
    }
    const auto& obj = world.GetAllObjects();
    for (const auto& objFOR : obj) {
        if (auto a = dynamic_cast<const StaticCube*>(objFOR.get())) {
            auto n = a->GetPos();
            auto i = a->GetSize();

            out << i << " " << n.x << " " << n.y << " " << n.z << '\n';
        }
    }
    out.close();
}

void LevelManager::F3LoadLevel(GameWorld &world, const std::string &path) {
    std::ifstream in(path);
    if (!in.is_open()) {
        std::cerr << "Error opening file " << path << '\n';
        return;
    }
    struct SpawnData {
        unsigned int type{};
        float x{};
        float y{};
        float z{};
    };
    std::vector<SpawnData> dataSpawn;
    std::string line;
    while (std::getline(in, line)) {
        std::stringstream ss(line);
        unsigned int type{};
        float x{}, y{}, z{};

        ss >> type >> x >> y >> z;

        if (!ss.fail()) {
            dataSpawn.push_back({ type, x, y, z });
        }
    }
    for (const auto& obj : world.GetAllObjects()) {
        if (auto a = dynamic_cast<StaticCube*>(obj.get())) {
            world.DestroyObjects(a);
        }
        if (auto a = dynamic_cast<OccluderPlane*>(obj.get())) {
            world.DestroyObjects(a);
        }
    }

    for (const auto& data : dataSpawn) {
        if (data.type == 1) {
            world.AddObject(std::make_unique<StaticCube>(Vector3{data.x, data.y, data.z}, 1.0f));
        }
        else if (data.type == 10) {
            world.AddObject(std::make_unique<StaticCube>(Vector3{data.x, data.y, data.z}, 10.0f));
        }
    }
}