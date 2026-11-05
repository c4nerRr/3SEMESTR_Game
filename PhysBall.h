//
// Created by c4ner on 10/31/2026.
//

#ifndef INC_1_SEMESTR_PHYSBALL_H
#define INC_1_SEMESTR_PHYSBALL_H
#include "IDrawable.h"
#include "IGameObject.h"
#include "IPhysical.h"


class PhysBall : public IGameObject, public IDrawable, public IPhysical{
    Vector3 _position;
    float _radius;
    float _mass;
    Quaternion _orientation;

    Model* _model;

    public:

    PhysBall(Vector3 position, float radius, float mass, Model* model, Quaternion ori);
    void Draw() const override;
    [[nodiscard]]BoundingBox GetBounds() const override;
    [[nodiscard]]PhysicsWorld::PhysicsObject GetPhysicsConfig() const override;
    void SetPhysicsPosition(Vector3 position, Quaternion orientation) override;
};


#endif //INC_1_SEMESTR_PHYSBALL_H