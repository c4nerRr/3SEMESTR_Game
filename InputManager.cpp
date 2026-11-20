//
// Created by c4ner on 9/21/2026.
//

#include "InputManager.h"
#include <raylib.h>

InputManager::InputManager() = default;

InputManager::~InputManager() = default;

bool InputManager::PressW() {
   if (_ignore) {
      return false;
   }
   return IsKeyDown(KEY_W);
}

bool InputManager::PressS() {
   if (_ignore) {
      return false;
   }
    return IsKeyDown(KEY_S);
}

bool InputManager::PressD() {
   if (_ignore) {
      return false;
   }
   return IsKeyDown(KEY_D);
}

bool InputManager::PressA() {
   if (_ignore) {
      return false;
   }
   return IsKeyDown(KEY_A);
}

bool InputManager::PressF1() {
   return IsKeyPressed(KEY_F1);
}

bool InputManager::PressF2() {
   return IsKeyPressed(KEY_F2);
}

bool InputManager::PressF3() {
   return IsKeyPressed(KEY_F3);
}


bool InputManager::PressF12() {
   return IsKeyPressed(KEY_F12);
}

bool InputManager::PressF5() {
   if (_ignore) {
      return false;
   }
   return IsKeyPressed(KEY_F5);
}

bool InputManager::PressGrave() {
    return IsKeyPressed(KEY_GRAVE);
}

bool InputManager::PressBackSpace() {
   return IsKeyPressed(KEY_BACKSPACE);
}

bool InputManager::PressEnter() {
   return IsKeyPressed(KEY_ENTER);
}

bool InputManager::Press1() {
   return IsKeyPressed(KEY_ONE);
}

bool InputManager::Press2() {
   return IsKeyPressed(KEY_TWO);
}

bool InputManager::Press3() {
   return IsKeyPressed(KEY_THREE);
}

bool InputManager::Press4() {
   return IsKeyPressed(KEY_FOUR);
}

bool InputManager::Press5() {
   return IsKeyPressed(KEY_FIVE);
}

bool InputManager::PressSpace() {
   return !_ignore && IsKeyPressed(KEY_SPACE);
}

bool InputManager::IsGameInputIgnored() {
   return _ignore;
}


bool InputManager::PressLeftButtonMouse() {
   return IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
}

bool InputManager::PressRightButtonMouse() {
   return IsMouseButtonPressed(MOUSE_RIGHT_BUTTON);
}

bool InputManager::PressShift() {
   return IsKeyPressed(KEY_LEFT_SHIFT);
}

bool InputManager::PressF6() {
   return IsKeyPressed(KEY_F6);
}

void InputManager::SetIgnoreGameInput(bool ignore) {
   _ignore = ignore;
}
