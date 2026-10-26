//
// Created by c4ner on 9/10/2026.
//

#ifndef INC_1_SEMESTR_PLATFORM_H
#define INC_1_SEMESTR_PLATFORM_H
#include "IDrawable.h"
#include "IGameObject.h"
#include "raylib.h"


class Platform : public IGameObject, public IDrawable {
    bool _isOptimize = true;

    public:
    Platform();
    ~Platform() override;
    void Draw() const override;

    [[nodiscard]] BoundingBox GetBounds()const override;
    [[nodiscard]] bool IsOccluder() const override;
};


#endif //INC_1_SEMESTR_PLATFORM_H