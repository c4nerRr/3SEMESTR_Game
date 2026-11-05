//
// Created by c4ner on 9/10/2026.
//

#include "Platform.h"

#include "raylib.h"

Platform::Platform() = default;
Platform::~Platform() = default;


void Platform::Draw() const {

    const float mainWidth = 100.0f;  // используй и для ширины основного пола

    if (!_isOptimize) { //NOLINT
        for (int x = -50; x < 50; x++) {
            for (int z = -50; z < 50; z++) {
                DrawCube(Vector3{static_cast<float>(x), -1.0f, static_cast<float>(z)}, 1.0f, 1.0f, 1.0f, GRAY); //-1 шоб пол був під ногами
                DrawCubeWires(Vector3{static_cast<float>(x), -1.0f, static_cast<float>(z)}, 1.0f, 1.0f, 1.0f, GRAY); //прікольні лінії але ріже очі
            }
        }
    }
    else {
        DrawCube(Vector3{0.0f, -1.0f, 0.0f}, 100.0f, 1.0f, 100.0f, GRAY);
        DrawCubeWires({0.0f, -1.0f, 0.0f}, 100.0f, 1.0f, 100.0f, GRAY);


    }
}

BoundingBox Platform::GetBounds() const {
    BoundingBox box;
    box.max = {49.5f, -0.5f, 49.5f};
    box.min = {-50.5f, -1.5f, -50.5f}; // ВНИМАНИЕ: Я исправил тут опечатку с Z. Был плюс, стал минус.
    return box;
}

bool Platform::IsOccluder() const {
    return IDrawable::IsOccluder();
}


