//
// Created by c4ner on 10/4/2026.
//

#ifndef INC_1_SEMESTR_IDRAWABLE_H
#define INC_1_SEMESTR_IDRAWABLE_H
#include "raylib.h"

class IDrawable {
public:
    virtual ~IDrawable() = default;
    virtual void Draw() const = 0;
    [[nodiscard]] virtual BoundingBox GetBounds() const = 0;

    [[nodiscard]] virtual bool IsOccluder() const {return false; }
};

#endif //INC_1_SEMESTR_IDRAWABLE_H