#pragma once

#include <cstdint>

enum class KeyCode : uint8_t {
    #define K(l) Key_##l

    Unknown,

    // Буквы (основной блок)
    K(A), K(B), K(C), K(D), K(E), K(F), K(G), K(H), K(I), K(J),
    K(K), K(L), K(M), K(N), K(O), K(P), K(Q), K(R), K(S), K(T),
    K(U), K(V), K(W), K(X), K(Y), K(Z),

    // Цифры (верхний ряд)
    K(0), K(1), K(2), K(3), K(4), K(5), K(6), K(7), K(8), K(9),

    // Функциональные клавиши
    K(F1), K(F2), K(F3), K(F4), K(F5), K(F6),
    K(F7), K(F8), K(F9), K(F10), K(F11), K(F12),

    // Управляющие клавиши и модификаторы
    K(Escape),
    K(Tab),
    K(CapsLock),
    K(LShift), K(RShift),
    K(LCtrl),  K(RCtrl),
    K(LAlt),   K(RAlt),
    K(LWin),   K(RWin),   // Или LSuper / RSuper (Cmd на macOS)
    K(Menu),              // Клавиша контекстного меню (Apps)
    K(Space),
    K(Enter),
    K(Backspace),

    // Знаки препинания и символы (по раскладке US ANSI)
    K(Grave),        // ` ~
    K(Minus),        // - _
    K(Equal),        // = +
    K(LBracket),     // [ {
    K(RBracket),     // ] }
    K(Backslash),    // \ |
    K(Semicolon),    // ; :
    K(Apostrophe),   // ' "
    K(Comma),        // , <
    K(Period),       // . >
    K(Slash),        // / ?

    // Навигация и редактирование
    K(PrintScreen),
    K(ScrollLock),
    K(Pause),
    K(Insert),
    K(Home),
    K(PageUp),
    K(Delete),
    K(End),
    K(PageDown),

    // Стрелки
    K(Up),
    K(Down),
    K(Left),
    K(Right),

    // Numpad
    K(NumLock),
    K(NumDivide),    // /
    K(NumMultiply),  // *
    K(NumSubtract),  // -
    K(NumAdd),       // +
    K(NumEnter),
    K(NumDecimal),   // .
    K(Num0), K(Num1), K(Num2), K(Num3), K(Num4),
    K(Num5), K(Num6), K(Num7), K(Num8), K(Num9),

    // Медиа и системные клавиши
    K(VolumeUp),
    K(VolumeDown),
    K(VolumeMute),
    K(MediaPlayPause),
    K(MediaStop),
    K(MediaNext),
    K(MediaPrev),

    #undef K
};