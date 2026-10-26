//
// Created by c4ner on 10/12/2026.
//

#include "OccluderPlane.h"


OccluderPlane::OccluderPlane(Vector3 position) {
    pos = position;
}

OccluderPlane::~OccluderPlane() = default;

void OccluderPlane::Draw() const {
    DrawCube({pos.x, pos.y, pos.z}, _size.x, _size.y, _size.z, Fade(BLUE, 0.01f));
    DrawCubeWires({pos.x, pos.y, pos.z}, _size.x, _size.y, _size.z, WHITE);
}

BoundingBox OccluderPlane::GetBounds() const {
    BoundingBox box;
    box.min = { pos.x - _size.x / 2.0f, pos.y - _size.y / 2.0f, pos.z - _size.z / 2.0f };
    box.max = { pos.x + _size.x / 2.0f, pos.y + _size.y / 2.0f, pos.z + _size.z / 2.0f };
    return box;
}

bool OccluderPlane::IsOccluder() const {
    return true;
}
