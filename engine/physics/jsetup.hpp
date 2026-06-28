#pragma once

#include "jolt.hpp"
#include "../packets.hpp"
#include "../instance/assetmanager/AssetManager.hpp"

#include <iostream>

mpJtWorld* setupMpJtWorld(Instance* i, Instance* asstsMngr, Instance* whoami = nullptr) {
    initialiseJolt();
    if (i->isA("World")) {
        mpJtWorld* w = new mpJtWorld();
        std::cout << "[System] Initialized class" << std::endl;
        w->whoami = whoami;
        //Worlds[i] = w;
        w->mpSetGravity(std::get<Vec3>(i->getCorrectlyProperty(PropertyID::Gravity)));

        AssetManager* am = dynamic_cast<AssetManager*>(asstsMngr);
        am->onAssetUse.connect([i, w, am](const std::string& n, bool u) {
            if (const auto& asst = am->getAsset(n)) {
                w->onAssetUse(n, asst, u);
            }
        });

        i->onPropertyChanged.connect([i, w](PropertyID key, const std::string& whoami) {
            if (key == PropertyID::Gravity) {
                w->mpSetGravity(std::get<Vec3>(i->getCorrectlyProperty(PropertyID::Gravity)));
            }
        });

        auto handleOnWorldChMoved = [i, w](Instance* ch, std::string state, auto&& self) -> void {
            if (state == "created") {
                for (auto* d : ch->children) {
                    self(d, state, self);
                }
            }
            // Я только что нашел критический баг :D

            if (!ch->isA("BasePart") && !ch->isA("Constraint")) return;

            /*
            
            Не работает
            Ладно, что я должен выяснить?
            1. Событие _onChildMoved от инстанса срабатывает, если один из элементов принаделжит
            самому инстансу
            2. Мне нужно переделать все
            
            */

            if (state == "created" || i->isAncestorOf(ch)) {
                if (ch->isA("BasePart")) {
                    w->mpCreatePhysicsBody(ch);
                }
                if (ch->isA("Weld")) {
                    w->mpUpdateWeld(ch);
                }
            } else {
                // Случай 1: Если инстанс больше не принадлежит
                // Я точно проверил, isAncestorOf(предок для) - это если ch лежит внутри дерева i
                if (!i->isAncestorOf(ch)) {
                    w->mpRemoveInstance(ch);
                }
                // Случай 2: Если принадлежит
                // Это тоже, что и создание? Ладно, тогда отнесу к главному условию
            }
        };
        i->_onChildMoved.connect([i, handleOnWorldChMoved](Instance* ch, std::string state) {
            //std::cout << "[System] Oh! Is a " << std::get<std::string>(ch->getCorrectlyProperty("Name")) << " :P" << std::endl;
            handleOnWorldChMoved(ch, state, handleOnWorldChMoved);
        });

        i->_onPropertyChanged.connect([i, w](Instance* ch, PropertyID key, std::string whoami) {
            if (ch->isA("BasePart")) w->mpOnPropertyChange(ch, key, whoami);
            if (ch->isA("Weld")) w->mpUpdateWeld(ch);
        });

        i->_onOwnerChanged.connect([i, w](Instance* ch, std::optional<Instance*> ni) {
            if (ch->isA("BasePart")) w->mpOnOwnerOrAnchoredOrMassChanged(ch);
        });

        i->_onAny.connect([i,w](Instance* ch, std::string data) {
            // data = "imp;v:0.0,0.0,0.0"
            if (data.starts_with("imp;")) {
                data = data.substr(4);
                w->applyImpulseToBody(ch, Vec3::fromString(data));
            }
        });

        for (Instance* ch : i->getDescendants()) {
            if (ch->isA("BasePart")) {
                w->mpCreatePhysicsBody(ch);
            }
            if (ch->isA("Weld")) {
                w->mpUpdateWeld(ch);
            }
        };

        std::cout << "[System] Successfully initialized world :>" << std::endl;
        return w;
    }
    return nullptr;
}