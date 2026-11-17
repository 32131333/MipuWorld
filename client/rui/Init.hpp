#pragma once

#include <RmlUi/Core.h>

// Импорт всеих зависемостеи после импорта самаво rmlui
#include "AssetFileInterface.hpp"
#include "RenderInterface.hpp"
#include "SystemInterface.hpp"

Rml::Context* gctx = nullptr;
Rml::ElementDocument* gdoc = nullptr;


extern int drawableWidth, drawableHeight;

int RmlUiGetKeyModifierState() {
    SDL_Keymod sdl_mods = SDL_GetModState();
    int key_modifier_state = 0;

    if (sdl_mods & KMOD_CTRL)  key_modifier_state |= Rml::Input::KM_CTRL;
    if (sdl_mods & KMOD_SHIFT) key_modifier_state |= Rml::Input::KM_SHIFT;
    if (sdl_mods & KMOD_ALT)   key_modifier_state |= Rml::Input::KM_ALT;
    if (sdl_mods & KMOD_GUI)   key_modifier_state |= Rml::Input::KM_META;   // KMOD_GUI — это "Super"/"Windows"/"Command"
    if (sdl_mods & KMOD_CAPS)  key_modifier_state |= Rml::Input::KM_CAPSLOCK;
    if (sdl_mods & KMOD_NUM)   key_modifier_state |= Rml::Input::KM_NUMLOCK;

    return key_modifier_state;
}
Rml::Input::KeyIdentifier RmlUiConvertKey(SDL_Keycode sdl_key) {
    switch (sdl_key) {
        // Буквы (регистр не важен, RmlUi сам разберётся с Shift)
        #define L(l_, L_) case SDLK_##l_: return Rml::Input::KI_##L_
        L(a, A);L(b, B);L(c, C);L(d, D);L(e, E);L(f, F);
        L(g, G);L(h, H);L(i, I);L(j, J);L(k, K);L(l, L);
        L(m, M);L(n, N);L(o, O);L(p, P);L(q, Q);L(r, R);
        L(s, S);L(t, T);L(u, U);L(v, V);L(w, W);L(x, X);
        L(y, Y);L(z, Z);
        #undef L

        // Цифры
        #define N(N_) case SDLK_##N_: return Rml::Input::KI_##N_
        N(1);N(2);N(3);N(4);N(5);N(6);N(7);N(8);N(9);N(0);
        #undef N

        // Специальные клавиши
        case SDLK_RETURN:    return Rml::Input::KI_RETURN;
        case SDLK_ESCAPE:    return Rml::Input::KI_ESCAPE;
        case SDLK_BACKSPACE: return Rml::Input::KI_BACK;
        case SDLK_TAB:       return Rml::Input::KI_TAB;
        case SDLK_SPACE:     return Rml::Input::KI_SPACE;

        // Стрелки
        case SDLK_LEFT:  return Rml::Input::KI_LEFT;
        case SDLK_RIGHT: return Rml::Input::KI_RIGHT;
        case SDLK_UP:    return Rml::Input::KI_UP;
        case SDLK_DOWN:  return Rml::Input::KI_DOWN;

        // Функциональные клавиши
        #define F(F_) case SDLK_F##F_: return Rml::Input::KI_F##F_
        F(1);F(2);F(3);F(4);F(5);F(6);F(7);F(8);F(9);F(10);F(11);F(12);
        #undef F

        // Модификаторы
        case SDLK_LCTRL:  return Rml::Input::KI_LCONTROL;
        case SDLK_RCTRL:  return Rml::Input::KI_RCONTROL;
        case SDLK_LSHIFT: return Rml::Input::KI_LSHIFT;
        case SDLK_RSHIFT: return Rml::Input::KI_RSHIFT;
        case SDLK_LALT:   return Rml::Input::KI_LMENU;
        case SDLK_RALT:   return Rml::Input::KI_RMENU;

        // Если клавиша не распознана
        default: return Rml::Input::KI_UNKNOWN;
    }
}

inline void RmlUiInit(const int& w, const int& h) {
    Rml::SetFileInterface(new AssetFileInterface());
    Rml::SetSystemInterface(new SystemInterface_());
    Rml::SetRenderInterface(new RenderInterface_());

    Rml::Initialise();
    Rml::LoadFontFace("asset://MKawaii.ttf");

    //Rml::Shutdown()
    gctx = Rml::CreateContext("main", { w,h });
    gdoc = gctx->LoadDocument("asset://ui/main.rml");

    gdoc->Show();
}