//
// Created by c4ner on 9/10/2026.
//

#include "Spawner.h"

#include <cmath>
#include <random>
#include <raylib.h>

auto Spawner::RandomMr(float max, float min) -> float {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_real_distribution<float> dist(min, max);
    return dist(gen);
}

Spawner::Spawner() : _radius(40.0f), _minSpeed(5.0f), _maxSpeed(15.0f), _maxEnemySize(100), _world(nullptr),
                     _spawnTime(0.5f) {
}

Spawner::~Spawner() = default;

void Spawner::SpawnEnemy() { //NOLINT
    if (_target == nullptr || _world == nullptr) {
        return;
    }

    Vector3 _position{};

    float angle = DEG2RAD * static_cast<float>(GetRandomValue(0, 360)); //градуси в радіани
    float speed = RandomMr(_maxSpeed, _minSpeed);

    _position.x = (std::cos(angle)) * _radius;
    _position.y = 0.0f;
    _position.z = (std::sin(angle)) * _radius;

    auto newEbemy = std::make_unique<Enemy>();
    newEbemy->Init(_position,speed,_target, _model, _world);
    _world->AddObject(std::move(newEbemy));
}


void Spawner::Update(float delta_Time) {
   _timer -= delta_Time;
    if (_timer <= 0.0f) {
        SpawnEnemy();
        _timer += _spawnTime;
    }
}


void Spawner::SetSpeed(float min, float max) {
    _minSpeed = min;
    _maxSpeed = max;
}

void Spawner::SetSpawnTime(float spawn) {
    _spawnTime = spawn;
}

void Spawner::SetMaxEnemies(unsigned int max) {
    _maxEnemySize = max;
}

void Spawner::SetGWorld(GameWorld *world) {
    _world = world;
}

float Spawner::GetMinSpeed() const {
    return _minSpeed;
}

float Spawner::GetMaxSpeed() const {
    return _maxSpeed;
}

unsigned int Spawner::GetMaxEnemies() const {
    return _maxEnemySize;
}

float Spawner::GetSpawnTime() const {
    return _spawnTime;
}

void Spawner::SetTarget(const Target *target) {
    _target = target;
}

void Spawner::SetModel(const Model *model) {
    _model = model;
}



