#pragma once


#include <RmlUi/Core.h>

class SystemInterface_ : public Rml::SystemInterface {
    public:
        SystemInterface_() : Rml::SystemInterface() {}

        /*double GetElapsedTime() override {
            return SDL_GetTicks64()/1000.0;
        }*/

        bool LogMessage(auto type, auto message) {
            std::cout << "[RmlUi_Log] " << message << std::endl;
            return true;
        }
};