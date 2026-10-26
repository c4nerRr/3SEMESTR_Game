//
// Created by c4ner on 10/12/2026.
//

#ifndef INC_1_SEMESTR_OCCLUDERPLANE_H
#define INC_1_SEMESTR_OCCLUDERPLANE_H
#include "IDrawable.h"
#include "IGameObject.h"


class OccluderPlane : public IDrawable, public IGameObject {
    Vector3 pos{};
    Vector3 _size{60.0f, 60.0f, 0.2f};

    public:
    explicit OccluderPlane(Vector3 position);
    ~OccluderPlane() override;

    void Draw() const override;
    [[nodiscard]] BoundingBox GetBounds() const override;
    [[nodiscard]] bool IsOccluder() const override;
};

#endif //INC_1_SEMESTR_OCCLUDERPLANE_H