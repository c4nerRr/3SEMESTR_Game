//
// Created by c4ner on 11/4/2026.
//

#include "PhysBox.h"

#include "raymath.h"




PhysBox::PhysBox(Vector3 position, Vector3 halfSize, float mass, Model* model, Quaternion orientation, Color color,
    Color wireColor) : _position(position),
_halfSize(halfSize), _mass(mass), _model(model) ,_orientation(orientation), _color(color),
  _wireColor(wireColor) {
}

PhysBox::~PhysBox() = default;

void PhysBox::Draw() const {
    Vector3 axis;
    float angle;
    QuaternionToAxisAngle(_orientation, &axis, &angle);

    const Vector3 scale = Vector3Scale(_halfSize, 2.0f);
    const float degrees = angle * RAD2DEG;

    DrawModelEx(*_model, _position, axis, degrees, scale, _color);

    DrawModelWiresEx(*_model, _position, axis, degrees, scale, _wireColor);
}

BoundingBox PhysBox::GetBounds() const {
    const Matrix rotation = QuaternionToMatrix(_orientation);

    const Vector3 extent{
        std::abs(rotation.m0) * _halfSize.x
            + std::abs(rotation.m4) * _halfSize.y
            + std::abs(rotation.m8) * _halfSize.z,

        std::abs(rotation.m1) * _halfSize.x
            + std::abs(rotation.m5) * _halfSize.y
            + std::abs(rotation.m9) * _halfSize.z,

        std::abs(rotation.m2) * _halfSize.x
            + std::abs(rotation.m6) * _halfSize.y
            + std::abs(rotation.m10) * _halfSize.z
    };

    return {
        Vector3Subtract(_position, extent),
        Vector3Add(_position, extent)
    };
}


PhysicsWorld::PhysicsObject PhysBox::GetPhysicsConfig() const {
    PhysicsWorld::PhysicsObject config;
    config.type = PhysicsWorld::PhysicsObject::Type::box;
    config.position = _position;
    config.mass = _mass;
    config.halfSize = _halfSize;

    return config;
}

void PhysBox::SetPhysicsPosition(Vector3 position, Quaternion orientation) {
    _position = position;
    _orientation = orientation;
}

