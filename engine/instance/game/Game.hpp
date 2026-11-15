#pragma once

#include <unordered_map>
#include <string>
#include <stdexcept>

#include "../Instance.hpp"

class Game : public Instance {
    protected:
        void handleChildAdd(Instance* child) {
            //this->InstancesByID[child->InstanceID] = child;
            for (Instance* const ch : child->children) {
                handleChildAdd(ch);
            }
        }
        void handleChildRemove(Instance* child) {
            for (Instance* ch : child->children) {
                handleChildRemove(ch);
            }
            //this->InstancesByID.erase(child->InstanceID);
        }
        void fireOnChildMovedInRoot(Instance* th, Instance* child, const InstanceMoveType& state) {
            th->_onChildMovedInRoot.fire(child, state);
            for (Instance* ch : th->children) {
                this->fireOnChildMovedInRoot(ch, child, state);
            }
        }
        void handleOnChildMove(Instance* child, InstanceMoveType& state) {
            /*if (state == "created") {
                handleChildAdd(child);
            } else if (state == "deleted") {
                handleChildRemove(child);
            }*/
            // moved нету смысла отслеживать т.к. он переносится внутри game, что ничего не меняет
        }
    public:
        Game() : Instance() {
			classNames.push_back("Game");

            destroyable = false;
            core = true;

            setProperty<std::string>(PropertyID::Name, "game");

            this->_onChildMoved.connect([this](Instance* i, InstanceMoveType state) {
                this->handleOnChildMove(i, state);
                this->fireOnChildMovedInRoot(this, i, state);
            });
            //handleChildAdd(this);
        }
};