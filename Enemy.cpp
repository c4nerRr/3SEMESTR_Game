//
// Created by c4ner on 9/10/2026.
//

#include "Enemy.h"
#include <raylib.h>

#include "Logger.h"
#include "raymath.h"
#include <cfloat>

Enemy::Enemy() = default;

Enemy::~Enemy() = default;

void Enemy::Update(float deltaTime) {
    if (!_target) {
        return;
    }

    auto a =  Vector3Subtract(_target->GetPosition(), _position); //направле7ня
    if (Vector3Distance(_position, _target->GetPosition()) < 2.0f) { //false, радіус потужності де вороги помирають , можна замість 2.0 ставити 0.5
       if (_world) {
           _world->DestroyObjects(this);
       }
        return;
    }
    a = Vector3Normalize(a); //нормалізація
    _rotation = atan2f(a.x, a.z) * RAD2DEG;

    a = Vector3Scale(a, _speed * deltaTime);
    _position = Vector3Add(_position, a);
}

void Enemy::Draw() const {
    if (_model) {
        DrawModelEx(*_model, _position, Vector3{0.0f,1.0f,0.0f}, _rotation,Vector3{5.0f,5.0f,5.0f},WHITE);
    }
}

void Enemy::Init(Vector3 startPos, float speed, const Target* target, const Model* model, GameWorld* world) {
    _position = startPos;
    _speed = speed;
    _target = target;
    _model = model;
    _world = world;
    if (model) {
        _boundingBox = GetModelBoundingBox(*_model);
    }
    _boundingBox.min = Vector3Scale(_boundingBox.min, kScale);
    _boundingBox.max = Vector3Scale(_boundingBox.max, kScale);
}

BoundingBox Enemy::GetBounds() const {
    Matrix transform = MatrixMultiply(
        MatrixRotateY(_rotation * DEG2RAD),
        MatrixTranslate(_position.x, _position.y, _position.z)
    );

    Vector3 corners[8] = {
        { _boundingBox.min.x, _boundingBox.min.y, _boundingBox.min.z },
        { _boundingBox.min.x, _boundingBox.min.y, _boundingBox.max.z },
        { _boundingBox.max.x, _boundingBox.min.y, _boundingBox.min.z },
        { _boundingBox.max.x, _boundingBox.min.y, _boundingBox.max.z },
        { _boundingBox.min.x, _boundingBox.max.y, _boundingBox.min.z },
        { _boundingBox.min.x, _boundingBox.max.y, _boundingBox.max.z },
        { _boundingBox.max.x, _boundingBox.max.y, _boundingBox.min.z },
        { _boundingBox.max.x, _boundingBox.max.y, _boundingBox.max.z }
    };


    BoundingBox worldBox;
    worldBox.min ={ FLT_MAX, FLT_MAX, FLT_MAX};
    worldBox.max = { -FLT_MAX, -FLT_MAX, -FLT_MAX };

    for (const auto corner : corners) {
        Vector3 transformedPos = Vector3Transform(corner, transform);
        worldBox.min.x = fminf(worldBox.min.x, transformedPos.x);
        worldBox.min.y = fminf(worldBox.min.y, transformedPos.y);
        worldBox.min.z = fminf(worldBox.min.z, transformedPos.z);

        worldBox.max.x = fmaxf(worldBox.max.x, transformedPos.x);
        worldBox.max.y = fmaxf(worldBox.max.y, transformedPos.y);
        worldBox.max.z = fmaxf(worldBox.max.z, transformedPos.z);
    }
    return worldBox;
}

bool Enemy::IsOccluder() const {
    return IDrawable::IsOccluder();
}
