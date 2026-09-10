#pragma once

#include <cstdint>
#include <vector>
#include <string>
#include <future>
#include <chrono>

#include "../Instance.hpp"
#include "../../scripting/LuaSolVM.hpp"

class Script : public Instance {
    protected:
        LuaSolVM VM;

        // Да, нынче сложен стал мир
        // я решил поисследовать классические документации по C++,
        // по std::async, но сайты у меня не работают
        // зато рабочим был ИИ 
        // :p

        std::future<std::vector<uint8_t>> asyncData;

        int loadCode(LuaSolVM& vm, const std::string& data) {
            vm.loadCode(data, true);

            if (vm.failed) {
                std::cerr << "[System] An error happened during script loading:\n" << vm.err << std::endl;
                return 0;
            }
            return 1;
        }
    public:
        uint8_t state = 0;

        bool enabled = true;
        int side = 0;

        std::string code = "";

        Script() : Instance() {
			classNames.push_back("Script");
			setProperty<std::string>(PropertyID::Name, "Script");


            PropertyData d;
            d.cannotBeDirty = true;

            registerProperty(
                PropertyID::Content,
                &Script::code,
                std::move(d)
            );
            // Я такое узнал. В отличии от ванильного Lua, 
            // LuaJIT сделал байт-код кроссплатформенным
            // Единственное различие это только в режиме (GC64 или 32-битный)

            registerProperty(PropertyID::Enabled, &Script::enabled);
            registerProperty(PropertyID::Side, &Script::side);

            //VM = LuaSolVM();

            onPropertyChanged.connect([this](PropertyID p, const std::string& whoami) {
                if ((p == PropertyID::Content || p == PropertyID::Side) && whoami != "event") {
                    state = 0;
                }
            });
        }

        void scriptTick(float dt) {
            if (!VM.ready) return;

            if (!enabled || VM.ended) {
                return;
            }

            VM.tick(dt);
            if (VM.ended && VM.failed) {
                std::cerr << "[System] An error happened during execution:\n" << VM.err << std::endl;
            }
        }

        void onReady() {
            VM.env["script"] = InstancePointer{ this->InstanceID };
        }

        void update(float dt) override {
            // Предупреждение:
            // - Здесь двуликая логика для сервера и клиента
            // - Конечно лучше разделять логику макросами
            // - но пусть так.
            // - si->Side определяет сторону(1 - сервер, 0 - клиент)

            Instance::update(dt);

            //return;
            if (!VM.coreInitialized) return;

            //std::cout << "[System] Script ticking!! :D" << std::endl;
            
            SideInfo* si = whoami();


            if (state == 1) {
                // Инициализирован
                // Тик самого скрипта
                if (si->Side == side) scriptTick(dt);
                return;
            }
            
            if (state == 0 && si->Side == side) {
                VM.readyFromString(code);

/*#if defined(SERVER)
                // Некая защита от полного копирования сцены
                setProperty(PropertyID::Content, "", true, false, "event");
#endif*/
                onReady();
                state = 1;
            }
        }
};