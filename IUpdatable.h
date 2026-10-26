//
// Created by c4ner on 10/4/2026.
//

#ifndef INC_1_SEMESTR_IUPDATABLE_H
#define INC_1_SEMESTR_IUPDATABLE_H

class IUpdatable {
public:
    virtual ~IUpdatable() = default;
    virtual void Update(float deltaTime) = 0;
};

#endif //INC_1_SEMESTR_IUPDATABLE_H