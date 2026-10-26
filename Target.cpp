//
// Created by c4ner on 9/10/2026.
//

#include "Target.h"

#include "raylib.h"

Vector3 Target::GetPosition() const {
    return position;
}

void Target::SetPosition(Vector3 pos) {
    position = pos;
}

Target::Target() {
    SetPosition(Vector3{0.0f, 0.0f, 0.0f});
}

Target::~Target() = default;

void Target::Update(float deltaTime) {
}

void Target::Draw() const {
    DrawCube(position, 1.0f, 2.0f, 1.0f, WHITE); //перше це коордінаті, а друге це ширина дліна і висота
}

BoundingBox Target::GetBounds() const {
        BoundingBox box;
        box.min = {position.x - 0.5f, position.y - 1.0f, position.z - 0.5f};
        box.max = {position.x + 0.5f, position.y + 1.0f, position.z + 0.5f};
        return box;
}

bool Target::IsOccluder() const {
    return IDrawable::IsOccluder();
}
