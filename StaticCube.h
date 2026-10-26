//
// Created by c4ner on 10/7/2026.
//

#ifndef INC_1_SEMESTR_STATICCUBE_H
#define INC_1_SEMESTR_STATICCUBE_H
#include "IGameObject.h"
#include "IDrawable.h"
#include "raylib.h"


class StaticCube : public IGameObject, public IDrawable {
    Vector3 _position{};
    float _size{};

    public:
    StaticCube(Vector3 pos, float size);
    ~StaticCube() override;
    void Draw() const override;
    [[nodiscard]] BoundingBox GetBounds() const override;

    [[nodiscard]] Vector3 GetPos() const;
    [[nodiscard]] float GetSize() const;

    [[nodiscard]] bool IsOccluder() const override;
};


#endif //INC_1_SEMESTR_STATICCUBE_H