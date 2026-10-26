//
// Created by c4ner on 10/7/2026.
//

#include "StaticCube.h"

#include "raylib.h"


StaticCube::StaticCube(Vector3 pos, float size)  {
    _size = size;
    _position = pos;
}

StaticCube::~StaticCube() = default;

void StaticCube::Draw() const {
    DrawCube({_position.x, _position.y, _position.z}, _size, _size, 1.0f, GRAY);
    DrawCubeWires({_position.x, _position.y, _position.z}, _size, _size, 1.0f, DARKGRAY);
}

BoundingBox StaticCube::GetBounds() const {

    BoundingBox box{};
    box.min.x = _position.x - (_size / 2.0f);
    box.min.y = _position.y - (_size / 2.0f);
    box.min.z = _position.z - (1.0f / 2.0f);

    box.max.x = _position.x + (_size / 2.0f);
    box.max.y = _position.y + (_size / 2.0f);
    box.max.z = _position.z + (1.0f / 2.0f);

    return box;
}

Vector3 StaticCube::GetPos() const {
    return _position;
}

float StaticCube::GetSize() const {
    return _size;
}

bool StaticCube::IsOccluder() const {
    return true;
}
