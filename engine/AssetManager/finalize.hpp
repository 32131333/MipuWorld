#pragma once

/*

Финализация
Но вообещ инициализация нулевых общих состояний ну типа да

Особкнности:
1. окончательная интеграция всякого типа да ты поняти ну типа всяки да очень кстати очень да то очень да типо очень очень преочень да мега ультра типа ла ууууууаа да мега да
2. да
3. да типа да
4. уууу как всьо серьёзна

*/
#pragma once

#include "Handler.hpp"


#include "AssetTypes/Model.hpp"
#include "AssetTypes/Image.hpp"

namespace MipuWorldAssetManager {
    inline void finalize() {
        #define DEFINE_TYPE(ENUM_NAME, NAMESPACE) Handler::registerHandler(AssetType::ENUM_NAME, AssetTypes::NAMESPACE::ConfirmType, true);
    
        DEFINE_TYPE(Model, Model)
        DEFINE_TYPE(Image, Image)

        #undef X
    }
}