//
// Created by c4ner on 9/10/2026.
//

#pragma once

class IGameObject { //наслідники: таргет.срр, платформа.срр, enemy.cpp
    bool _isDestroyed = false;
    bool _isActive = true;
public:
    IGameObject() = default;
    virtual ~IGameObject() = default;

    void MarkAsDestroyed() { _isDestroyed = true; }
    [[nodiscard]] bool IsDestroyed() const { return _isDestroyed; }

    void SetActive(bool active) { _isActive = active; }
    [[nodiscard]] bool IsActive() const { return _isActive; }
};
