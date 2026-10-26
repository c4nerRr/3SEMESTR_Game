//
// Created by c4ner on 9/10/2026.
//

#ifndef INC_1_SEMESTR_LOGGER_H
#define INC_1_SEMESTR_LOGGER_H
#include <string>
#include <vector>


class Logger {
    private:
    struct LogEntry {
        std::string _text;
        float _time;
    };

    std::vector<LogEntry> _logs; //для структури
    float _maxLifeTime;

    public:
    Logger();
    ~Logger();

    void Log(const std::string& message); //по ссілці шоб не робити ПОСТІЙНО копію.
    void Update(float deltaTime);
    void Draw() const;

    void SetMaxLifeTime(float time);

    [[nodiscard]] float GetMaxLifeTime() const;
};


#endif //INC_1_SEMESTR_LOGGER_H