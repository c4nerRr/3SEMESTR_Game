//
// Created by c4ner on 9/10/2026.
//

#include "Logger.h"
#include "raylib.h"

Logger::Logger() : _maxLifeTime(5.0f) {

}

Logger::~Logger() = default;

void Logger::Log(const std::string &message) {
    LogEntry logEntry;
    logEntry._text = message;
    logEntry._time = _maxLifeTime;
    _logs.push_back(logEntry);
}

void Logger::Update(float deltaTime) {
    for (auto &[_text, _time] : _logs) {
        _time -= deltaTime;
    }
    std::erase_if(_logs, [](const LogEntry &e) { //контейнер + умова. пройтись по всьому лог і кожному е, якщо тайм в - то удаліт
        return e._time <= 0.0f;
    });
}

void Logger::Draw() const {
    int y = 10;
    int x = 10;
    int frontSize = 20;
    for (auto &[_text, _time] : _logs) {
        DrawText(_text.c_str(), x, y, frontSize, WHITE);
        y += 20; //щоб не малювати текст один на одному
    }
}

void Logger::SetMaxLifeTime(float time) {
    _maxLifeTime = time;
}

float Logger::GetMaxLifeTime() const {
    return _maxLifeTime;
}
