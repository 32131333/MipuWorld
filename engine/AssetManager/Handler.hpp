#pragma once

// Как это реализовывать
// Хмм, может через C-макросы?

#include "AssetType.hpp"
#include "AssetManager.hpp"

/*
Особенности:
1. Без лямбда-функуий у основания:
 - Привязывать события практически не нужно, ну типо как-то так
 - Возможно, на это уйдёт меньше обёрток
2. Проверка типа без известного объявления

Проблемы:
1. Как мне во время добавить какой-нибудь обработчик, не трогая код здесь?
2. А это ваще безопасно?

bool ConfirmIDKType(Asset* asset) {
    Asset->Imported[0] = ...;
    return true;
}

*/

#define SHOULD_CONFIRM_TYPE(EnumType, ImportFunc) \
    if (ImportFunc(asset)) {\
        asset->confirmedType = AssetType::EnumType;\
        return;\
    }


namespace MipuWorldAssetManager {
namespace Handler {

    // 1 ЭТАП: Подтверждение типа
    // Импортированый (asset->Imported[0] = ...;) пусть будет основным модулем, который опознал тип
    void ConfirmType(Asset* asset) {
        //SHOULD_CONFIRM_TYPE(Model, ...);

        
        // Никакой тип не подтверждён
        // По-умолчанию стоит AssetType::IDK
    }

};
};

#undef SHOULD_CONFIRM_TYPE

// Передайте моему крашу что я её люблю