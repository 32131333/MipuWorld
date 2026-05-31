#pragma once

#include <SDL2/SDL_events.h>
#include <string>

#include "../GameClient.hpp"

extern int drawableWidth;
extern int drawableHeight;

void handleEvent(SDL_Event& e, GameClient* client) {
    if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) {
        if (e.key.repeat) return;

        UserInputService* uis = dynamic_cast<UserInputService*>(client->uis);

        // SDL_SCANCODE_...
        const char* namePtr = SDL_GetScancodeName(e.key.keysym.scancode);
        std::string keyName(namePtr ? namePtr : "");

        if(!keyName.empty()) {
            if (e.type == SDL_KEYDOWN) {
                uis->handleKeyPress(std::move(keyName));
            } else {
                uis->handleKeyRemove(std::move(keyName));
            }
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
        }
    }
    if (e.type == SDL_MOUSEBUTTONDOWN) {
        if (auto* uis = dynamic_cast<UserInputService*>(client->uis)) {
            uint8_t buttonType = (uint8_t)e.button.button;
            uis->handleMouseDown(buttonType);
        }
    }
}