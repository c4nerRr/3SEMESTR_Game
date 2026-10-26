//
// Created by c4ner on 10/9/2026.
//

#ifndef INC_1_SEMESTR_LEVELMANAGER_H
#define INC_1_SEMESTR_LEVELMANAGER_H
#include "GameWorld.h"


class LevelManager {
    public:
    LevelManager();
    ~LevelManager();

    static void F2SaveLevel(const GameWorld& world, const std::string& path);
    static void F3LoadLevel(GameWorld& world, const std::string& path);
};


#endif //INC_1_SEMESTR_LEVELMANAGER_H