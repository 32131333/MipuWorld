#pragma once

#include "AssetType.hpp"
#include "AssetManager.hpp"

#include <map>

/*
Особенности:
1. Без лямбда-функуий у основания (с макросами):
 - Привязывать события практически не нужно, ну типо как-то так
 - Возможно, на это уйдёт меньше обёрток
 - Тогда с такой точки зрения, код будет просто линейным
 - Теоретически это будет быстрее, а может и нет
 - При раскрытии макросов это будет просто огромная ветка проверок if else
 - Чем глубже лес, тем if else if else if else
2. Проверка типа без известного объявления
 - Логически это выглядит так:
  1) Самая первая часть является подтвердительной.
   - Ему предстоит либо обработать у себя
   - Либо побайтово определить тип
   - В конечном итоге функция записывает в `Asset->Imported[0] = { ..., ... };`, где:
    - Сама { ..., ... } - сттруктура
    - Чтобы получить адрес конкретного типа, можно просто обратмться у функции data.get<Type>();
    - 1 адрес - ссылка на объект в памяти (void*). Тот, кто знает тип, может его преобразовать обратно
    - 2 адрес - удалитель. Если ассет освободится(или объект будет уничтожен, ~Asset() {}), выполнится функция на удалитель ( void(*)(void*) ), аргументом будет передана сама структура
    - Да, в итоге просто записывается сырой адрес аля Си
  2) Не самая первая часть
   - Теперь практически им будет дана задача в случае подтвеждённости типа ассета


Проблемы:
1. Как мне во время добавить какой-нибудь обработчик, не трогая код здесь?
2. А это ваще безопасно?
3. ПОГОДИ. Если я решусь добавить к инстансам ожидаемый тип, чтобы проверить его первее, с макросами этого я не смогу сделать
 - Это рантайм-проверка
4. Разделение ответственности. Если какой-нибудь тип ВООБЩЕ НЕ БУДЕТ ПОДДЕРЖИВАТЬСЯ(Например, серверу не нужно по пикселям загружать картинки, или звук, модель со всеми вершинами)
 , это можно просто вырезать условными макросами. Но как именно? Внутри этого кода, или извне?

bool ConfirmIDKType(Asset* asset) {
    Asset->Imported[0] = ...;
    return true;
}

*/


namespace MipuWorldAssetManager {
namespace Handler {
    /*std::vector<std::pair<AssetType, bool(*)(Asset*)>> handlers;
    void registerHandler(AssetType type, bool(*handler)(Asset*), bool isTheFirst = false) {
        auto it = std::lower_bound(handlers.begin(), handlers.end(), type,
    		[](const auto& element, const AssetType& value) {
		        return element.first < value;
		    }
		);
		
        auto found = it != handlers.end() && it->first == type;
		if (found) {
            while (it != handlers.end() && it->first == type) {
                it++;
            }
            handlers.insert(it, {type, handler});
		} else {
            if (isTheFirst) handlers.push_back({type, handler});
            else throw std::runtime_error("MipuWorldAssetManager::Handler: Handler is not the first but I even didnt got the first handler :p");
        }
    }

    bool Handle(Asset* asset) {
        bool isConfirmed = false;
        AssetType confirmedType = AssetType::IDK;
        size_t localidx = 0;

        auto it = handlers.begin();
        while (it != handlers.end()) {
            if (it->first != confirmedType) {
                if (isConfirmed) break;
                localidx = 0;
                confirmedType = it->first;
            } else {
                localidx++;
            }

            if (localidx == 0 && !isConfirmed) {
                bool isReal = it->second(asset);
                if (isReal) {
                    isConfirmed = true;
                    asset->confirmedType = t;
                }
            } else if (isConfirmed) {
                bool isReal = it->second(asset);
                if (!isReal) std::cerr << "[System] " << "MipuWorldAssetManager::Handler::Handle > For something reason the Handler"
                    << std::to_string(localidx) << " failed his work" << std::endl;
                // Обработчики i>0 сами по себе независимы, и их нарушение выполнения мало что меняет
                // Если их работа по какой-либо причине нарушена, вернётся false
            }

            it++;
        }

        return isConfirmed;
    }*/

    std::map<AssetType, std::vector<bool(*)(Asset*)>> handlers;

    void registerHandler(AssetType type, bool(*handler)(Asset*), bool isTheFirst = false) {
        auto it = handlers.find(type);
        if (it == handlers.end()) {
            if (isTheFirst) {
                handlers[type].push_back(handler);
            }
            else {
                throw std::runtime_error("MipuWorldAssetManager::Handler: Handler is not the first but I even didnt got the first handler :p");
            }
        } else {
            it->second.push_back(handler);
        }
    }
    
    bool Handle(Asset* asset) {
        bool isConfirmed = false;
        for (const auto& [t, h] : handlers) {
            for (size_t i = 0; i<h.size(); i++) {
                bool isReal = h[i](asset);

                if (i == 0) {
                    if (isReal) {
                        asset->confirmedType = t;
                        isConfirmed = true;
                    } else {
                        // Тип не подтверждён поетому йа выхажу из циккккккла
                        break;
                    }
                } else {
                    if (!isReal) std::cerr << "[System] " << "MipuWorldAssetManager::Handler::Handle > For something reason the Handler"
                                    << std::to_string(i) << " failed." << std::endl;
                }
                // Когда i == 0, его занимает главный подтверждаемый
                // Если тип не подтверждён, следовательно, бесполезно говорить о том, что следующие обработчики прочитают данные
                // А если последующие по какой-то причине не смогли прочесть данные, их результат вообще не важен
                // Пометка для анализа: ВСЕ ОБРАБОТЧИКИ i>0 ТЕХНИЧЕСКИ НЕЗАВИСИМЫ 
            }
            if (isConfirmed) break;
        }
        return isConfirmed;
    }
};

void Asset::whenDataReady()  {
    bool isReady = Handler::Handle(this);
    if (isReady) finalize();
    dataIsHandled = true;
}

};


// Передайте моему крашу что я её люблю