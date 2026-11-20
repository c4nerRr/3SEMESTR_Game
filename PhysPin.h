//
// Created by c4ner on 11/6/2026.
//

#ifndef INC_1_SEMESTR_PHYSPIN_H
#define INC_1_SEMESTR_PHYSPIN_H
#include "IDrawable.h"
#include "IGameObject.h"
#include "IPhysical.h"


class PhysPin : public IGameObject, public IDrawable, public IPhysical{
    Vector3 _position;
    Vector3 _halfSize;
    float _mass;
    float _size = 2.0f;
    Quaternion _orientation;

    Model* _model;
    Color _color;
    Color _wireColor;
    public:
    PhysPin(Vector3 position, Vector3 halfSize, float mass, Model* model, Quaternion orientation, Color color,
    Color wireColor);
    ~PhysPin() override;

    void Draw() const override;
    [[nodiscard]]BoundingBox GetBounds() const override;
    [[nodiscard]]PhysicsWorld::PhysicsObject GetPhysicsConfig() const override;
    void SetPhysicsPosition(Vector3 position, Quaternion orientation) override;
};


#endif //INC_1_SEMESTR_PHYSPIN_H