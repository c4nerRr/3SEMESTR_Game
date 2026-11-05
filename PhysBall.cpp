//
// Created by c4ner on 10/31/2026.
//

#include "PhysBall.h"


PhysBall::PhysBall(Vector3 position, float radius, float mass, Model* model ,Quaternion ori) : _position(position), _radius(radius), _mass(mass), _model(model) ,_orientation(ori) {
}

void PhysBall::Draw() const {
    Vector3 axis;
    float angle;
    QuaternionToAxisAngle(_orientation, &axis, &angle);

    Vector3 scale = {_radius, _radius, _radius};
    DrawModelEx(*_model, _position, axis, angle * RAD2DEG, scale, BLUE);
}

BoundingBox PhysBall::GetBounds() const {
    return {{_position.x - _radius, _position.y - _radius, _position.z - _radius}, {_position.x + _radius, _position.y + _radius, _position.z + _radius}};
}

PhysicsWorld::PhysicsObject PhysBall::GetPhysicsConfig() const {
    PhysicsWorld::PhysicsObject config;
    config.type = PhysicsWorld::PhysicsObject::Type::kryg;
    config.position = _position;
    config.radius = _radius;
    config.mass = _mass;

    return config;
}

void PhysBall::SetPhysicsPosition(Vector3 position, Quaternion orientation) {
    _position = position;
    _orientation = orientation;
}