//
// Created by c4ner on 9/10/2026.
//

#pragma once

class IGameObject { //наслідники: таргет.срр, платформа.срр, enemy.cpp
    bool _isDestroyed = false;
public:
    IGameObject() = default;
    virtual ~IGameObject() = default;

    void MarkAsDestroyed() { _isDestroyed = true; }
    [[nodiscard]] bool IsDestroyed() const { return _isDestroyed; }
};
