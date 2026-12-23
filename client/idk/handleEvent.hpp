#pragma once

#include <SDL2/SDL_events.h>
#include <string>

#include "../GameClient.hpp"

extern int drawableWidth;
extern int drawableHeight;


#include <array>

namespace {

// Создаём таблицу маппинга на этапе компиляции (constexpr)
constexpr auto CreateScancodeTable() {
    std::array<KeyCode, 512> table{}; // Все элементы по умолчанию KeyCode::Unknown

    // Буквы
    table[SDL_SCANCODE_A] = KeyCode::Key_A;
    table[SDL_SCANCODE_B] = KeyCode::Key_B;
    table[SDL_SCANCODE_C] = KeyCode::Key_C;
    table[SDL_SCANCODE_D] = KeyCode::Key_D;
    table[SDL_SCANCODE_E] = KeyCode::Key_E;
    table[SDL_SCANCODE_F] = KeyCode::Key_F;
    table[SDL_SCANCODE_G] = KeyCode::Key_G;
    table[SDL_SCANCODE_H] = KeyCode::Key_H;
    table[SDL_SCANCODE_I] = KeyCode::Key_I;
    table[SDL_SCANCODE_J] = KeyCode::Key_J;
    table[SDL_SCANCODE_K] = KeyCode::Key_K;
    table[SDL_SCANCODE_L] = KeyCode::Key_L;
    table[SDL_SCANCODE_M] = KeyCode::Key_M;
    table[SDL_SCANCODE_N] = KeyCode::Key_N;
    table[SDL_SCANCODE_O] = KeyCode::Key_O;
    table[SDL_SCANCODE_P] = KeyCode::Key_P;
    table[SDL_SCANCODE_Q] = KeyCode::Key_Q;
    table[SDL_SCANCODE_R] = KeyCode::Key_R;
    table[SDL_SCANCODE_S] = KeyCode::Key_S;
    table[SDL_SCANCODE_T] = KeyCode::Key_T;
    table[SDL_SCANCODE_U] = KeyCode::Key_U;
    table[SDL_SCANCODE_V] = KeyCode::Key_V;
    table[SDL_SCANCODE_W] = KeyCode::Key_W;
    table[SDL_SCANCODE_X] = KeyCode::Key_X;
    table[SDL_SCANCODE_Y] = KeyCode::Key_Y;
    table[SDL_SCANCODE_Z] = KeyCode::Key_Z;

    // Цифры
    table[SDL_SCANCODE_0] = KeyCode::Key_0;
    table[SDL_SCANCODE_1] = KeyCode::Key_1;
    table[SDL_SCANCODE_2] = KeyCode::Key_2;
    table[SDL_SCANCODE_3] = KeyCode::Key_3;
    table[SDL_SCANCODE_4] = KeyCode::Key_4;
    table[SDL_SCANCODE_5] = KeyCode::Key_5;
    table[SDL_SCANCODE_6] = KeyCode::Key_6;
    table[SDL_SCANCODE_7] = KeyCode::Key_7;
    table[SDL_SCANCODE_8] = KeyCode::Key_8;
    table[SDL_SCANCODE_9] = KeyCode::Key_9;

    // Функциональные
    table[SDL_SCANCODE_F1]  = KeyCode::Key_F1;
    table[SDL_SCANCODE_F2]  = KeyCode::Key_F2;
    table[SDL_SCANCODE_F3]  = KeyCode::Key_F3;
    table[SDL_SCANCODE_F4]  = KeyCode::Key_F4;
    table[SDL_SCANCODE_F5]  = KeyCode::Key_F5;
    table[SDL_SCANCODE_F6]  = KeyCode::Key_F6;
    table[SDL_SCANCODE_F7]  = KeyCode::Key_F7;
    table[SDL_SCANCODE_F8]  = KeyCode::Key_F8;
    table[SDL_SCANCODE_F9]  = KeyCode::Key_F9;
    table[SDL_SCANCODE_F10] = KeyCode::Key_F10;
    table[SDL_SCANCODE_F11] = KeyCode::Key_F11;
    table[SDL_SCANCODE_F12] = KeyCode::Key_F12;

    // Управляющие и модификаторы
    table[SDL_SCANCODE_ESCAPE]    = KeyCode::Key_Escape;
    table[SDL_SCANCODE_TAB]       = KeyCode::Key_Tab;
    table[SDL_SCANCODE_CAPSLOCK]  = KeyCode::Key_CapsLock;
    table[SDL_SCANCODE_LSHIFT]    = KeyCode::Key_LShift;
    table[SDL_SCANCODE_RSHIFT]    = KeyCode::Key_RShift;
    table[SDL_SCANCODE_LCTRL]     = KeyCode::Key_LCtrl;
    table[SDL_SCANCODE_RCTRL]     = KeyCode::Key_RCtrl;
    table[SDL_SCANCODE_LALT]      = KeyCode::Key_LAlt;
    table[SDL_SCANCODE_RALT]      = KeyCode::Key_RAlt;
    table[SDL_SCANCODE_LGUI]      = KeyCode::Key_LWin;
    table[SDL_SCANCODE_RGUI]      = KeyCode::Key_RWin;
    table[SDL_SCANCODE_APPLICATION] = KeyCode::Key_Menu;
    table[SDL_SCANCODE_SPACE]     = KeyCode::Key_Space;
    table[SDL_SCANCODE_RETURN]    = KeyCode::Key_Enter;
    table[SDL_SCANCODE_BACKSPACE] = KeyCode::Key_Backspace;

    // Знаки препинания
    table[SDL_SCANCODE_GRAVE]        = KeyCode::Key_Grave;
    table[SDL_SCANCODE_MINUS]        = KeyCode::Key_Minus;
    table[SDL_SCANCODE_EQUALS]       = KeyCode::Key_Equal;
    table[SDL_SCANCODE_LEFTBRACKET]  = KeyCode::Key_LBracket;
    table[SDL_SCANCODE_RIGHTBRACKET] = KeyCode::Key_RBracket;
    table[SDL_SCANCODE_BACKSLASH]    = KeyCode::Key_Backslash;
    table[SDL_SCANCODE_SEMICOLON]    = KeyCode::Key_Semicolon;
    table[SDL_SCANCODE_APOSTROPHE]   = KeyCode::Key_Apostrophe;
    table[SDL_SCANCODE_COMMA]        = KeyCode::Key_Comma;
    table[SDL_SCANCODE_PERIOD]       = KeyCode::Key_Period;
    table[SDL_SCANCODE_SLASH]        = KeyCode::Key_Slash;

    // Навигация
    table[SDL_SCANCODE_PRINTSCREEN] = KeyCode::Key_PrintScreen;
    table[SDL_SCANCODE_SCROLLLOCK]  = KeyCode::Key_ScrollLock;
    table[SDL_SCANCODE_PAUSE]       = KeyCode::Key_Pause;
    table[SDL_SCANCODE_INSERT]      = KeyCode::Key_Insert;
    table[SDL_SCANCODE_HOME]        = KeyCode::Key_Home;
    table[SDL_SCANCODE_PAGEUP]      = KeyCode::Key_PageUp;
    table[SDL_SCANCODE_DELETE]      = KeyCode::Key_Delete;
    table[SDL_SCANCODE_END]         = KeyCode::Key_End;
    table[SDL_SCANCODE_PAGEDOWN]    = KeyCode::Key_PageDown;

    // Стрелки
    table[SDL_SCANCODE_UP]    = KeyCode::Key_Up;
    table[SDL_SCANCODE_DOWN]  = KeyCode::Key_Down;
    table[SDL_SCANCODE_LEFT]  = KeyCode::Key_Left;
    table[SDL_SCANCODE_RIGHT] = KeyCode::Key_Right;

    // Numpad
    table[SDL_SCANCODE_NUMLOCKCLEAR] = KeyCode::Key_NumLock;
    table[SDL_SCANCODE_KP_DIVIDE]    = KeyCode::Key_NumDivide;
    table[SDL_SCANCODE_KP_MULTIPLY]  = KeyCode::Key_NumMultiply;
    table[SDL_SCANCODE_KP_MINUS]     = KeyCode::Key_NumSubtract;
    table[SDL_SCANCODE_KP_PLUS]      = KeyCode::Key_NumAdd;
    table[SDL_SCANCODE_KP_ENTER]     = KeyCode::Key_NumEnter;
    table[SDL_SCANCODE_KP_PERIOD]    = KeyCode::Key_NumDecimal;
    table[SDL_SCANCODE_KP_0]         = KeyCode::Key_Num0;
    table[SDL_SCANCODE_KP_1]         = KeyCode::Key_Num1;
    table[SDL_SCANCODE_KP_2]         = KeyCode::Key_Num2;
    table[SDL_SCANCODE_KP_3]         = KeyCode::Key_Num3;
    table[SDL_SCANCODE_KP_4]         = KeyCode::Key_Num4;
    table[SDL_SCANCODE_KP_5]         = KeyCode::Key_Num5;
    table[SDL_SCANCODE_KP_6]         = KeyCode::Key_Num6;
    table[SDL_SCANCODE_KP_7]         = KeyCode::Key_Num7;
    table[SDL_SCANCODE_KP_8]         = KeyCode::Key_Num8;
    table[SDL_SCANCODE_KP_9]         = KeyCode::Key_Num9;

    // Медиа (в SDL3 названия медиа-клавиш могут начинаться с SDL_SCANCODE_MEDIA_...)
    table[SDL_SCANCODE_VOLUMEUP]   = KeyCode::Key_VolumeUp;
    table[SDL_SCANCODE_VOLUMEDOWN] = KeyCode::Key_VolumeDown;
    table[SDL_SCANCODE_MUTE]       = KeyCode::Key_VolumeMute;

    return table;
}

constexpr auto kScancodeTable = CreateScancodeTable();

}

KeyCode FromSDLScancode(SDL_Scancode scancode) {
    if (scancode >= 0 && static_cast<size_t>(scancode) < kScancodeTable.size()) {
        return kScancodeTable[scancode];
    }
    return KeyCode::Unknown;
}


void handleEvent(SDL_Event& e, GameClient* client, bool inFocus) {
    static bool taken = false;

    // Принцип таков: Пока фокус есть, обработчик будет обрабатывать
    // Пока фокус не будет снят
    if (!inFocus && !taken) return;

    if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) {
        UserInputService* uis = dynamic_cast<UserInputService*>(client->uis);

        // SDL_SCANCODE_...
        auto key = FromSDLScancode(e.key.keysym.scancode);

        if (e.type == SDL_KEYDOWN) {
            uis->handleKeyPress(key, e.key.repeat);
        } else {
            uis->handleKeyRemove(key);
        }
    }
    if (e.type == SDL_MOUSEMOTION) {
        if (auto* uis = dynamic_cast<UserInputService*>(client->uis)) {
            float nX = static_cast<float>(e.motion.x) / drawableWidth;
            float nY = static_cast<float>(e.motion.y) / drawableHeight;

            //std::cout << "[Client] " << std::to_string(nX) << " " << std::to_string(nY) << std::endl;
            uis->handleMouseMove(
                e.motion.x, e.motion.y, // Обычные значения
                nX, nY // Нормализованные
            );
        }
    }
    if (e.type == SDL_MOUSEBUTTONUP) {
        if (auto* uis = dynamic_cast<UserInputService*>(client->uis)) {
            uint8_t buttonType = (uint8_t)e.button.button;
            uis->handleMouseUp(buttonType);
            taken = false;
        }
    }
    if (e.type == SDL_MOUSEBUTTONDOWN) {
        if (auto* uis = dynamic_cast<UserInputService*>(client->uis)) {
            uint8_t buttonType = (uint8_t)e.button.button;
            uis->handleMouseDown(buttonType);
            taken = true;
        }
    }
    if (e.type == SDL_MOUSEWHEEL) {
        if (auto* uis = dynamic_cast<UserInputService*>(client->uis)) {
            uis->handleMouseWheel((float)e.wheel.y);
        }
    }
}