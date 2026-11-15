#pragma once

#include "jolt.hpp"
#include "../packets.hpp"

#include <iostream>

mpJtWorld* setupMpJtWorld(Instance* i, Instance* whoami = nullptr) {
    initialiseJolt();
    if (i->isA("World")) {
        mpJtWorld* w = new mpJtWorld();
        std::cout << "[System] Initialized class" << std::endl;
        w->whoami = whoami;
        //Worlds[i] = w;
        w->mpSetGravity(*i->getProperty<Vec3>(PropertyID::Gravity));

        /*AssetManager* am = dynamic_cast<AssetManager*>(asstsMngr);
        am->onAssetUse.connect([i, w, am](const std::string& n, bool u) {
            if (const auto& asst = am->getAsset(n)) {
                w->onAssetUse(n, asst, u);
            }
        });*/

        i->onPropertyChanged.connect([i, w](PropertyID key, const std::string& whoami) {
            if (key == PropertyID::Gravity) {
                w->mpSetGravity(*i->getProperty<Vec3>(PropertyID::Gravity));
            }
        });


        // Теперь меньше проверок, должно быть
        i->onAdd.connect([i,w](const std::vector<Instance*>& _c) {
            for (auto c : _c) {
                if (c->isA("BasePart")) {
                    w->mpCreatePhysicsBody(c);
                } else if (c->isA("Weld")) {
                    w->mpUpdateWeld(c);
                }
            }
        });
        i->onRemove.connect([i,w](const std::vector<Instance*>& _c) {
            for (auto c : _c) {
                w->mpRemoveInstance(c);
            }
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