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

inline void RmlUiInit(const int& w, const int& h, const float& a) {
    Rml::SetFileInterface(new AssetFileInterface());
    Rml::SetSystemInterface(new SystemInterface_());
    Rml::SetRenderInterface(new RenderInterface_());

    Rml::Initialise();
    Rml::LoadFontFace("asset://MKawaii.ttf");

    //Rml::Shutdown()
    gctx = Rml::CreateContext("main", { w,h });
    gctx->SetDensityIndependentPixelRatio(a);
    gdoc = gctx->LoadDocument("asset://ui/main.rml");

    gdoc->Show();
}