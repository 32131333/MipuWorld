#pragma once

#include <RmlUi/Core.h>


void _DocRefresh(Rml::Element* element) {
    if (!element) return;

    if (element->GetTagName() == "img") {
        // Изображение могло обновиться 

        Rml::String src = element->GetAttribute<Rml::String>("src", "");
        if (!src.empty()) {
            // ЧТо это за извращенство
            element->RemoveAttribute("src");
            element->SetAttribute("src", src);
        }
    }

    for (int i = 0; i < element->GetNumChildren(); ++i) {
        _DocRefresh(element->GetChild(i));
    }
}