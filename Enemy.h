//
// Created by c4ner on 9/10/2026.
//

#pragma once
#ifndef INC_1_SEMESTR_ENEMY_H
#define INC_1_SEMESTR_ENEMY_H
#include "GameWorld.h"
#include "IDrawable.h"
#include "IGameObject.h"
#include "IUpdatable.h"
#include "Target.h"
#include "raylib.h"


class Enemy : public IGameObject, public IUpdatable, public IDrawable{
    private:
    Vector3 _position{};
    float _speed{};
    const Target* _target{};

    const Model* _model{};
    float _rotation{};

    BoundingBox _boundingBox{};
    static constexpr float kScale = 5.0f;

    GameWorld* _world{};


    public:
    Enemy();
    ~Enemy() override;

    void Update(float deltaTime) override;
    void Draw() const override;

    void Init(Vector3 startPos, float speed, const Target* target, const Model* model, GameWorld* world);

    [[nodiscard]] BoundingBox GetBounds() const override;
    [[nodiscard]] bool IsOccluder() const override;
 };


#endif //INC_1_SEMESTR_ENEMY_H