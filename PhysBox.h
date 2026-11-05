//
// Created by c4ner on 11/4/2026.
//

#ifndef INC_1_SEMESTR_PHYSBOX_H
#define INC_1_SEMESTR_PHYSBOX_H
#include "IDrawable.h"
#include "IGameObject.h"
#include "IPhysical.h"


class PhysBox : public IGameObject, public IDrawable, public IPhysical{
    Vector3 _position;
    Vector3 _halfSize;
    float _mass;
    float _size = 2.0f;
    Quaternion _orientation;

    Model* _model;
    Color _color;
    Color _wireColor;

    public:
    PhysBox(Vector3 position, Vector3 halfSize, float mass, Model* model ,Quaternion orientation, Color color = RED, Color wireColor = BLACK);
    ~PhysBox() override;

    void Draw() const override;
    [[nodiscard]]BoundingBox GetBounds() const override;
    [[nodiscard]]PhysicsWorld::PhysicsObject GetPhysicsConfig() const override;
    void SetPhysicsPosition(Vector3 position, Quaternion orientation) override;
};


#endif //INC_1_SEMESTR_PHYSBOX_H