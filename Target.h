//
// Created by c4ner on 9/10/2026.
//

#ifndef INC_1_SEMESTR_TARGET_H
#define INC_1_SEMESTR_TARGET_H
#include "IGameObject.h"
#include "raylib.h"
#include "IDrawable.h"
#include "IUpdatable.h"


class Target : public IGameObject, public IUpdatable, public IDrawable {
    Vector3 position;

    public:
    [[nodiscard]] Vector3 GetPosition() const;
    void SetPosition(Vector3 pos);

    Target();
    ~Target() override;
    void Update(float deltaTime) override;
    void Draw() const override;

    [[nodiscard]] BoundingBox GetBounds() const override;
    [[nodiscard]] bool IsOccluder() const override;
};


#endif //INC_1_SEMESTR_TARGET_H