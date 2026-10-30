//
// Created by c4ner on 10/9/2026.
//

#include "Render.h"

#include <algorithm>
#include <raymath.h>
#include "raylib.h"
#include "rcamera.h"
#include <cfloat>

void Render::RasterizeAABBFace(const RasterVertex &a, const RasterVertex &b, const RasterVertex &c,
    const RasterVertex &d) const {

}

Render::Plane Render::MakePlane(float a, float b, float c, float d) {
    const float invLen = 1.0f/sqrtf(a*a + b*b + c*c);
    return {a*invLen, b*invLen, c*invLen, d*invLen};
}

bool Render::IsBoxInFrustrum(const BoundingBox &box) const {
    return std::ranges::all_of(_frustumPlanes, [&box](const Plane& plane) {
        const float x = (plane.x > 0) ? box.max.x : box.min.x;
        const float y = (plane.y > 0) ? box.max.y : box.min.y;
        const float z = (plane.z > 0) ? box.max.z : box.min.z;
        return plane.x * x + plane.y * y + plane.z * z + plane.w >= 0.0f;
    });
}

Render::ProjectedAABB Render::ProjBox(const BoundingBox &box, const Camera3D &camera) const {
    Vector3 corners[8] = {
        {box.min.x, box.min.y, box.min.z},
        {box.max.x, box.min.y, box.min.z},
        {box.min.x, box.max.y, box.min.z},
        {box.max.x, box.max.y, box.min.z},
        {box.min.x, box.min.y, box.max.z},
        {box.max.x, box.min.y, box.max.z},
        {box.min.x, box.max.y, box.max.z},
        {box.max.x, box.max.y, box.max.z}
    };
    Vector2 vertices[8];
    for (int i = 0; i < 8; ++i) {
        vertices[i] = GetWorldToScreen(corners[i], camera);
    }
    float minX = vertices[0].x;
    float minY = vertices[0].y;

    float maxX = vertices[0].x;
    float maxY = vertices[0].y;

    float minDepth = Vector3Distance(camera.position, corners[0]);
    for (int i = 1; i < 8; ++i) {
        if (vertices[i].x < minX) {
            minX = vertices[i].x;
        }
        if (vertices[i].x > maxX) {
            maxX = vertices[i].x;
        }
        if (vertices[i].y < minY) {
            minY = vertices[i].y;
        }
        if (vertices[i].y > maxY) {
            maxY = vertices[i].y;
        }

        vertices[i] = GetWorldToScreen(corners[i], camera);
        float depth = Vector3Distance(camera.position, corners[i]);
        if (depth < minDepth) {
            minDepth = depth;
        }
    }
    int startX = static_cast<int>(minX/GetScreenWidth() * _occlusion_width); //NOLINT
    int endX = static_cast<int>(maxX/GetScreenWidth() * _occlusion_width); //NOLINT
    int startY = static_cast<int>(minY/GetScreenHeight() * _occlusion_height); //NOLINT
    int endY = static_cast<int>(maxY/GetScreenHeight() * _occlusion_height); //NOLINT

    startX = std::clamp(startX, 0, _occlusion_width - 1);
    endX   = std::clamp(endX,   0, _occlusion_width - 1);

    startY = std::clamp(startY, 0, _occlusion_height - 1);
    endY   = std::clamp(endY,   0, _occlusion_height - 1);

    return {startX, endX, startY, endY, minDepth};

}

Render::Render() = default;

Render::~Render() = default;

void Render::Draw(const std::vector<IDrawable *> &renderObj, const Camera3D &camera) const {
    auto visible = Visible(renderObj, camera);

    for (auto* obj : visible) {
        obj->Draw();
    }
}

std::vector<IDrawable*> Render::Visible( const std::vector<IDrawable*>& renderObj, const Camera3D& camera) const {

    ClearCpuDepthBuffer();

    std::vector<IDrawable*> vis;
    Camera3D tempCamera = camera;

    const Matrix view = GetCameraMatrix(tempCamera);
    const Matrix proj = GetCameraProjectionMatrix(&tempCamera, static_cast<float>(GetScreenWidth()) / static_cast<float>(GetScreenHeight()));
    Matrix viewProj = MatrixMultiply(view, proj);
    ExtractFrustumPlanes(viewProj);

    for (auto& obj : renderObj) {
        if (obj->IsOccluder() && IsBoxInFrustrum(obj->GetBounds())) {
            RasterizeAABB(obj->GetBounds(), camera);
        }
    }

    _visibleObjCount = 0;
    _unvisibleObjectsCount = 0;

    for (auto& obj : renderObj) {
        if (!IsBoxInFrustrum(obj->GetBounds())) {
            ++_unvisibleObjectsCount;
            continue;
        }
        if (!obj->IsOccluder() && IsAABBOccluded(obj->GetBounds(), camera)) {
            ++_unvisibleObjectsCount;
            continue;
        }
        vis.push_back(obj);
        ++_visibleObjCount;
    }
    return vis;
}

void Render::ExtractFrustumPlanes(const Matrix &m) const {
    const float r0[4] = {m.m0, m.m4, m.m8, m.m12};
    const float r1[4] = {m.m1, m.m5, m.m9, m.m13};
    const float r2[4] = {m.m2, m.m6, m.m10, m.m14};
    const float r3[4] = {m.m3, m.m7, m.m11, m.m15};

    auto combine = [&](const float* r, float sign) {
        return MakePlane(r3[0] + sign*r[0], r3[1] + sign*r[1],
                           r3[2] + sign*r[2], r3[3] + sign*r[3]);
    };

    _frustumPlanes[0] = combine(r0, +1); //left
    _frustumPlanes[1] = combine(r0, -1); //right
    _frustumPlanes[2] = combine(r1, +1); //bottom
    _frustumPlanes[3] = combine(r1, -1); //top
    _frustumPlanes[4] = combine(r2, +1); //near
    _frustumPlanes[5] = combine(r2, -1); //far
}

void Render::Намалювати() const {
    DrawText(TextFormat("Visible: %i", _visibleObjCount), 10, 300, 20, GREEN);
    DrawText(TextFormat("Culled: %i", _unvisibleObjectsCount), 10, 330, 20, RED);
}

void Render::ClearCpuDepthBuffer() const {
    _cpuDepthDuff.assign(_occlusion_height * _occlusion_width, FLT_MAX); //щоб старі стіни з минулого кадру не заважали
}

void Render::RasterizeAABB(const BoundingBox &box, const Camera3D &camera) const { //усі стіни + запис у буфер
    auto proj = ProjBox(box, camera);

    for (int i = proj.startY; i <= proj.endY; ++i) {
        for (int j = proj.startX; j <= proj.endX; ++j) {
            int index = i * _occlusion_width + j;
            if (proj.minDepth < _cpuDepthDuff[index]) { //якшо нова стіна ближче ніж те, що вже в буфері
                _cpuDepthDuff[index] = proj.minDepth;
            }
        }
    }
}

bool Render::IsAABBOccluded(const BoundingBox &box, const Camera3D &camera) const { //перевірка ворога проти буферу
    auto proj = ProjBox(box, camera);

    for (int i = proj.startY; i <= proj.endY; ++i) {
        for (int j = proj.startX; j <= proj.endX; ++j) {
            int index = i * _occlusion_width + j;
            if (proj.minDepth < _cpuDepthDuff[index]) {
                return false; //хоча б 1 піксель де об'єкт ближче до стіни
            }
        }
    }
    return true;
}


