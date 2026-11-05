//
// Created by c4ner on 10/31/2026.
//

#ifndef INC_1_SEMESTR_IPHYSICAL_H
#define INC_1_SEMESTR_IPHYSICAL_H
#include "PhysicsWorld.h"

class IPhysical {
    public:
    IPhysical() = default;
    virtual ~IPhysical() = default;

    virtual PhysicsWorld::PhysicsObject GetPhysicsConfig() const = 0; //форма,маса,розміри і начальна позиція
    virtual void SetPhysicsPosition(Vector3 position, Quaternion orientation) = 0; //передає об'єкту позицію, розрах фізікой
};

#endif //INC_1_SEMESTR_IPHYSICAL_H