//
// Created by c4ner on 10/9/2026.
//

#ifndef INC_1_SEMESTR_RENDER_H
#define INC_1_SEMESTR_RENDER_H
#include <vector>

#include "IDrawable.h"
#include "raylib.h"


class Render {
    mutable unsigned int _visibleObjCount = 0;
    mutable unsigned int _unvisibleObjectsCount = 0;

    struct Plane {
        float x{};
        float y{};
        float z{};
        float w{};
    };

    struct RasterVertex { //верхівка після проекції в координати спи-буфера
        float x{};
        float y{};
        float depth{}; //0-близько, 1 - далеко
    };
    void RasterizeAABBFace(const RasterVertex& a, const RasterVertex& b, const RasterVertex& c, const RasterVertex& d) const;


    static Plane MakePlane(float a, float b, float c, float d);
    mutable Plane _frustumPlanes[6];
    bool IsBoxInFrustrum(const BoundingBox& box) const;



    struct ProjectedAABB {
        int startX, endX;
        int startY, endY;
        float minDepth;
    };
    int _occlusion_width = 160;
    int _occlusion_height = 160;
    ProjectedAABB ProjBox(const BoundingBox& box, const Camera3D& camera) const;

    mutable std::vector<float> _cpuDepthDuff{};

    public:
    Render();
    ~Render();

    void Draw(const std::vector<IDrawable*>& renderObj, const Camera3D& camera) const;
    void ExtractFrustumPlanes(const Matrix& m) const;

    void Намалювати() const;

    void ClearCpuDepthBuffer() const;
    void RasterizeAABB(const BoundingBox& box, const Camera3D& camera) const;
    bool IsAABBOccluded(const BoundingBox& box, const Camera3D& camera) const;

    std::vector<IDrawable*> Visible(const std::vector<IDrawable*>& renderOng, const Camera3D& camera) const;
};


#endif //INC_1_SEMESTR_RENDER_H