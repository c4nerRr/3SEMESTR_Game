//
// Created by c4ner on 9/21/2026.
//

#ifndef INC_1_SEMESTR_INPUTMANAGER_H
#define INC_1_SEMESTR_INPUTMANAGER_H


class InputManager {

    bool _ignore = false;

    public:
    InputManager();
    ~InputManager();

    bool PressW();
    bool PressS();
    bool PressD();
    bool PressA();

    bool PressF1();
    bool PressF2();
    bool PressF3();
    bool PressF12();
    bool PressF5();

    bool PressGrave();

    bool PressBackSpace();
    bool PressEnter();

    bool Press1();
    bool Press2();
    bool Press3();
    bool Press4();
    bool Press5();

    bool PressSpace();


    bool IsGameInputIgnored();
    bool PressLeftButtonMouse();
    bool PressRightButtonMouse();

    bool PressShift();
    bool PressF6();

    void SetIgnoreGameInput(bool ignore);
};



#endif //INC_1_SEMESTR_INPUTMANAGER_H
