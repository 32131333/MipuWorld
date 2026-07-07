#pragma once

#include <cstdint>
#include <vector>
#include <string>
#include <future>
#include <chrono>

#include "../Instance.hpp"
#include "../../scripting/LuaSolVM.hpp"
#include "../../structures/BinaryOrText.hpp"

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

        Script() : Instance() {
			classNames.push_back("Script");
			setProperty("Name", "Script");


            PropertyData d;
            d.cannotBeDirty = true;

            registerProperty(
                PropertyID::Content,
                BinaryOrText::zero(),
                std::move(d)
            );

            registerProperty(PropertyID::Enabled, true);
            registerProperty(PropertyID::Side, 0);

            //VM = LuaSolVM();

            onPropertyChanged.connect([this](PropertyID p, const std::string& whoami) {
                if (p == PropertyID::Content && whoami != "event") {
                    state = 0;
                }
            });
        }

        void scriptTick(float dt) {
            //std::cout << "[System] Script 2 state tick: 1";
            bool enabled = std::get<bool>(getCorrectlyProperty(PropertyID::Enabled));
            if (!enabled || VM.ended) {
                std::cout << std::endl;
                return;
            }

            //std::cout << "2";
            VM.tick(dt);
            if (VM.ended && VM.failed) {
                std::cerr << "[System] An error happened during execution:\n" << VM.err << std::endl;
            }
            //std::cout << "3" << std::endl;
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

            // Главные маркеры того, что скрипт должен работать
            int side = std::get<int>(getCorrectlyProperty(PropertyID::Side));
            bool enabled = std::get<bool>(getCorrectlyProperty(PropertyID::Enabled));


            if (state == 2) {
                // Инициализирован
                // Тик самого скрипта
                if (si->Side == side) scriptTick(dt);
                return;
            }
            if (state == 1) {
                // std::cout << "[System] Script 1 state tick: 1";
                // Происходит преобразование, или, возможно, задача готова
                auto futureStatus = asyncData.wait_for(std::chrono::milliseconds(0));

                if (futureStatus == std::future_status::ready) {
                    
                    auto data = asyncData.get();

                    //std::cout << "2";
                    BinaryOrText result{0, data};
                    
                    //auto& content = result.getBinary();
                    //std::cout << "3";

                    /*content.insert(
                        content.end(),
                        VM.byteCodeScriptBuffer.begin(),
                        VM.byteCodeScriptBuffer.end()
                    );*/

                    
                    //std::cout << "4";

                    if (si->Side != side) {
                        setProperty(
                            PropertyID::Content,
                            std::move(result),
                            true, false,
                            "event"
                        );
                    }
                    VM.loadCode(data, true);

                    // Код готов
                    // Сервер должен реплицировать
                    state = 2;
                    
                    //std::cout << "5";
                }
                //std::cout << std::endl;
                return;
            }

            //std::cout << "[System] BinaryOrText + Script test: 1";
            BinaryOrText& data = std::get<BinaryOrText>(getCorrectlyProperty(PropertyID::Content));

            uint8_t ContentType = 0;
            std::vector<uint8_t>* ByteCodeBuffer = nullptr;
            std::string* RawTextCode = nullptr;

            bool isEmpty = false;
            if (data.type == 0) {
                //std::cout << "2";
                // Бинарник
                ByteCodeBuffer = &data.getBinary();
                isEmpty = ByteCodeBuffer->size() == 0;
            } else {
                //std::cout << "3";
                ContentType = 1;
                RawTextCode = &data.getString();
                isEmpty = RawTextCode->empty();
            }
            
            // std::cout << "4. Data: " << std::to_string(ContentType) << "," << (isEmpty ? "true" : "false") << std::endl;
            // Должен быть активен как раз для меня
            // Ну или если контент пустой, нету смысла проверять его
            bool isShouldActiveForMe = 
                side == si->Side
                &&
                enabled
                &&
                isEmpty;
            
            if (ContentType == 1) {
                // Текст
                // Сервер преобразовывает его в байт-код
                // чтобы отослать клиенту

                // Опустошаем свойство
                // Но для начала скопируем код, чтобы после очищения не было так тихо
                std::string copied = *RawTextCode;

                //setProperty(PropertyID::Enabled, false);
                setProperty(PropertyID::Content, BinaryOrText::zero(), true, false, "event");

                state = 1;

                asyncData = std::async(std::launch::async, [copied]() -> std::vector<uint8_t> {
                    /*std::cout << "[System] Rephrasing your text code to Byte Code with magik...";
                    auto r = loadCode(VM, copied);
                    std::cout << " OKAY!!!!" << std::endl;
                    return r;*/
                    return LuaSol_ToByteCode(copied);
                });
            } else {
                // Уже готов к использованию
                VM.loadCode(*ByteCodeBuffer, true);
                state = 2;
            }
        }
};