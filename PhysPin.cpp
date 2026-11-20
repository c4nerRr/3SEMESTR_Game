//
// Created by c4ner on 11/6/2026.
//

#include "PhysPin.h"

PhysPin::PhysPin(Vector3 position, Vector3 halfSize, float mass, Model* model, Quaternion orientation, Color color,Color wireColor) : _position(position), _halfSize(halfSize), _mass(mass), _model(model) ,_orientation(orientation), _color(color),_wireColor(wireColor) {
}

PhysPin::~PhysPin() = default;

void PhysPin::Draw() const {
    const auto config = GetPhysicsConfig();

    for (const auto& part : config.subShapes) {
        const Vector3 center = Vector3Add(
            _position,
            Vector3RotateByQuaternion(part.position, _orientation)
        );

        const Quaternion rotation = QuaternionMultiply(
            _orientation, part.orientation
        );

        const Vector3 offset = Vector3RotateByQuaternion(
            {0.0f, part.height * 0.5f, 0.0f},
            rotation
        );

        const Vector3 p = Vector3Subtract(center, offset);
        const Vector3 q = Vector3Add(center, offset);

        DrawCylinderEx(p, q, part.radius, part.radius, 12, _color);
        DrawSphereEx(p, part.radius, 8, 12, _color);
        DrawSphereEx(q, part.radius, 8, 12, _color);
    }
}

BoundingBox PhysPin::GetBounds() const {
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

PhysicsWorld::PhysicsObject PhysPin::GetPhysicsConfig() const {
    using Object = PhysicsWorld::PhysicsObject;

    Object config;
    config.type = Object::Type::compound;
    config.position = _position;
    config.orientation = _orientation;
    config.mass = _mass;

    Object lower;
    lower.type = Object::Type::capsulate;
    lower.radius = 0.45f;
    lower.height = 0.8f;
    lower.position = {0.0f, -0.15f, 0.0f};

    Object upper;
    upper.type = Object::Type::capsulate;
    upper.radius = 0.25f;
    upper.height = 0.4f;
    upper.position = {0.0f, 0.55f, 0.0f};

    config.subShapes.push_back(lower);
    config.subShapes.push_back(upper);

    return config;
}

void PhysPin::SetPhysicsPosition(Vector3 position, Quaternion orientation) {
    _position = position;
    _orientation = orientation;
}
