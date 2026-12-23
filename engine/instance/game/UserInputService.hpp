#pragma once

#include "../Instance.hpp"
#include "../InstancePointer.hpp"

#include <vector>
#include <unordered_set>
#include <iostream>

//#include "PlayerCamera.hpp"
#include "../../packets.hpp"

#include "../../structures/keycode.hpp"

class PlayerCamera;

class UserInputService : public Instance {
    public:
        std::unordered_set<KeyCode> pressedKeys;
        std::unordered_set<uint8_t> PressedMouseButtons;
        /*
        1 - левая кнопка мыщи
        2- средняя
        3 - правая кнопка мыши

        Есть 4 и 5 кнопка
        */

        Signal<int, int, float, float> onMouseMove;
        Signal<uint8_t> onMouseUp;
        Signal<uint8_t> onMouseDown;
        Signal<float> onMouseWheel;
        
        Signal<const KeyCode&, bool, bool> onKeyInput;

        InstancePointer camera{0};
        UserInputService() : Instance() {
            classNames.push_back("UserInputService");

            registerProperty(PropertyID::Camera, &UserInputService::camera);

            destroyable = false;
            saveable = false;

            registerSignal("onKeyInput", static_cast<SoRawSignal*>(&onKeyInput));
            registerSignal("onMouseUp", static_cast<SoRawSignal*>(&onMouseUp));
            registerSignal("onMouseDown", static_cast<SoRawSignal*>(&onMouseDown));
            registerSignal("onMouseMove", static_cast<SoRawSignal*>(&onMouseMove));
            registerSignal("onMouseWheel", static_cast<SoRawSignal*>(&onMouseWheel));
        };


        int mouseX = 0;
        int mouseY = 0;
        float normalizedMouseX = 0.0f;
        float normalizedMouseY = 0.0f;

        bool isMouseButtonPressed(uint8_t Key) {
            return PressedMouseButtons.count(Key) > 0;
        }

        template <typename T = PlayerCamera>
        void handleMouseMove(int newX, int newY, float nX, float nY) {
            //std::cout << "[System] " << std::to_string(newX) << " " << std::to_string(newY) << std::endl;
            onMouseMove.fire(newX, newY, nX, nY);

            if (isMouseButtonPressed((uint8_t)3)) {
                Instance* Camera = camera.resolve();

                //std::cout << "[System] " << std::to_string(CameraID.InstanceID) << " " << Camera << std::endl;

                if (!Camera || !Camera->isA("PlayerCamera")) {
                    Camera = nullptr; // Ничего не делаем
                }

                if (Camera) {
                    T* RealCamera = dynamic_cast<T*>(Camera);
                    RealCamera->handleInput((float)(mouseX - newX), (float)(mouseY - newY));
                    //RealCamera->handleInput(normalizedMouseX - nX, normalizedMouseY - nY);
                }
            }

            // Записываем как старые координаты
            mouseX = newX;
            mouseY = newY;
            normalizedMouseX = nX;
            normalizedMouseY = nY;
        }

        void handleMouseDown(uint8_t button) {
            if (PressedMouseButtons.count(button)) return;
            //std::cout << "[System] " << std::to_string(button) << " is pressed" << std::endl;
            PressedMouseButtons.insert(button);
            onMouseDown.fire(button);
        }

        void handleMouseUp(uint8_t button) {
            if (PressedMouseButtons.count(button)) {
                //std::cout << "[System] " << std::to_string(button) << " is reliased" << std::endl;
                PressedMouseButtons.erase(button);
                onMouseUp.fire(button);
            }
        }

        void handleKeyPress(const KeyCode& Key, const bool& repeat) {
            if (!repeat){
                if (pressedKeys.count(Key)) return;
                //std::cout << "[System] Pressed " << Key << " key :b" << std::endl;
                pressedKeys.insert(Key);
            }
            onKeyInput.fire(Key, true, repeat);
        }
        void handleKeyRemove(const KeyCode& Key) {
            if (pressedKeys.count(Key)) {
                // Ключ нашли. Знач пользователь ранее нажимал
                pressedKeys.erase(Key);
                onKeyInput.fire(Key, false, false);
            }
        }

        void handleMouseWheel(const float& move) {
            onMouseWheel.fire(move);
        }

        bool isKeyPressed(const KeyCode& Key) {
            return pressedKeys.count(Key) > 0;
        }
};