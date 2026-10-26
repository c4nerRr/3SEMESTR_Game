//
// Created by c4ner on 9/10/2026.
//

#pragma once
#include "Enemy.h"
#include "GameWorld.h"
#include "IUpdatable.h"

#ifndef INC_1_SEMESTR_SPAWNER_H
#define INC_1_SEMESTR_SPAWNER_H


class Spawner : public IGameObject, public IUpdatable {
    private:
    float _radius{};
    float _timer{};

    float _spawnTime{}; //період спавну

    float _minSpeed{};
    float _maxSpeed{};

    unsigned int _maxEnemySize{};

    GameWorld* _world;
    //std::vector<Enemy> _pool;

    static float RandomMr(float max, float min);

    //const Target& _targetRef;
    const Target* _target = nullptr;
    const Model* _model = nullptr;


    public:
      explicit Spawner();
        ~Spawner();

        void SpawnEnemy();
        void Update(float delta_Time);



        void SetSpeed(float min, float max);
        void SetSpawnTime(float spawn);
        void SetMaxEnemies(unsigned int max);
        void SetGWorld(GameWorld* world);

    [[nodiscard]] float GetMinSpeed() const;
    [[nodiscard]] float GetMaxSpeed() const;

    [[nodiscard]] unsigned int GetMaxEnemies() const;
    [[nodiscard]] float GetSpawnTime() const;

    void SetTarget(const Target* target);
    void SetModel(const Model* model);
};


#endif //INC_1_SEMESTR_SPAWNER_H