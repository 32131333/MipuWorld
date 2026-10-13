#pragma once

#include "../AssetManager.hpp"

// Шаблон для подтвеждения конкретного типа и записи основных данных

namespace MipuWorldAssetManager {
namespace AssetTypes {
namespace Template {
    struct State {};

    void Remove(void* rwptr) {
        delete static_cast<State*>(rwptr);
    };
    bool ConfirmType(Asset* asset) {
        State* s = new State{};

        asset->Imported[0].write(s);
        asset->Imported[0].writeRemover(Remove);

        return true; // Тип подтверждён. Теперь на твоих записях можно оперироваться
        // Если false, то тип НЕ подтверждён, а следовательно, нету смысло опиратьсян а тебе
    };
}
}
}