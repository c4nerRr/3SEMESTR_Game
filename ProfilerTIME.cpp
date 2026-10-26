//
// Created by c4ner on 9/10/2026.
//

#include "ProfilerTIME.h"
#include "raylib.h"

#define WIN32_LEAN_AND_MEAN
#define NOGDI
#define NOUSER
#include <windows.h>


ProfilerTIME::ProfilerTIME() : _currLVL(0) {
}

ProfilerTIME::~ProfilerTIME() = default;

void ProfilerTIME::BeginFrame() {
    _last_zapis = _zapis;
    _zapis.clear();
    _currLVL = 0;
}

void ProfilerTIME::AddZapis(const char* name, float time) {
    Zapis zapis;
    zapis._name = name;
    zapis._time = time;
    zapis.lvl = _currLVL;
    _zapis.push_back(zapis);
}

void ProfilerTIME::DrawZapis() const {
    int frontSize = 15;
    int y = GetScreenHeight() - _last_zapis.size() * 20 - 10; //NOLINT
    for (auto& i : _last_zapis) {
        std::string text = std::string(i._name) + " : " + std::to_string(i._time) + " mil";
        int x = GetScreenWidth() - MeasureText(text.c_str(), frontSize) - 10 - (i.lvl * 20);
        DrawText(text.c_str(), x, y, frontSize, WHITE);
        y += 20;
    }

}


ProfilerTIME::ScopeMarker::ScopeMarker(const char* name, ProfilerTIME &profiler) :  profiler(profiler), _name(name) {
    //_start = std::chrono::high_resolution_clock::now();
    LARGE_INTEGER start_li;
    QueryPerformanceCounter(&start_li);
    _start = start_li.QuadPart;

    profiler._currLVL++; //+ блок коду + вложеність
}

ProfilerTIME::ScopeMarker::~ScopeMarker() {
    //auto end = std::chrono::high_resolution_clock::now();
    //float duration = std::chrono::duration<float, std::milli>(end - _start).count();
    LARGE_INTEGER end_li;
    QueryPerformanceCounter(&end_li);

    LARGE_INTEGER frequency;
    QueryPerformanceFrequency(&frequency); //частота таймєра
    //різниця в мілісєкундах: (кінець-старт)*1000\частоту

    auto duration = (static_cast<float>(end_li.QuadPart - _start) * 1000.0f / static_cast<float>(frequency.QuadPart));
    profiler.AddZapis(_name, duration);
    profiler._currLVL--;
}
