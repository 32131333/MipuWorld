#pragma once

#include <unordered_map>
#include <string>
#include <stdexcept>

#include "../Instance.hpp"

class Game : public Instance {
    protected:
        void handleChildAdd(Instance* child) {
            this->InstancesByID[child->InstanceID] = child;
            for (Instance* const ch : child->children) {
                handleChildAdd(ch);
            }
        }
        void handleChildRemove(Instance* child) {
            for (Instance* ch : child->children) {
                handleChildRemove(ch);
            }
            this->InstancesByID.erase(child->InstanceID);
        }
        void fireOnChildMovedInRoot(Instance* th, Instance* child, const std::string& state) {
            th->_onChildMovedInRoot.fire(child, state);
            for (Instance* ch : th->children) {
                this->fireOnChildMovedInRoot(ch, child, state);
            }
        }
        void handleOnChildMove(Instance* child, std::string& state) {
            if (state == "created") {
                handleChildAdd(child);
            } else if (state == "deleted") {
                handleChildRemove(child);
            }
            // moved нету смысла отслеживать т.к. он переносится внутри game, что ничего не меняет
        }
    public:
        Game() : Instance() {
            //className = "Game";
			classNames.push_back("Game");
            InstanceID = "game"; // У него больше нету клонов

            destroyable = false;

            setProperty("Name", "game");

            this->_onChildMoved.connect([this](Instance* i, std::string state) {
                this->handleOnChildMove(i, state);
                this->fireOnChildMovedInRoot(this, i, state);
            });
            handleChildAdd(this);
        }
};