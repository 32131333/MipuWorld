/* Новая версия менеджера ассета

Особенности:
1. Единственный экземпляр:
 - Ну, да, практически не нужна отдельные экземпляры менеджера ассета,
  да и впринципе сам инстанс AssetManager, который создаётся уникально
2. Устранение различных старых проблем:
 - Она должна сама по себе устранить такие проблемы, как
  - CPU bottleneck в сравнении строк
  - CPU bottleneck в поиске по хэш-мапу(ныне данные теперь линейны, если такое гарантирует std::vector)
  - Лишние накладные ресурсы при импорте
  - Необходимость поиска инстанса AssetManager
   - В этой реализации она просто доступна глобально, не как инициализированный класс
  - Необходимость наследования от класса UsingAssets, чтобы привязывать ассеты к свойствам
3. Но идея остаётся такой же:
 - Принцип идентичности:
  - Практически без разницы, через что было импортировано
   - Хоть веб или user-generated
   - Хоть локалка
   - Хоть сгенерировано
  - Отличается только адрес источника, реальный тип и споосб получения этого ассета
 - Но более совершенее
  - Меньше реаллокакий
   - Если на середине какие-либо ассеты осовбодились, реаллокации не будет. его место просто кто-то займёт
   - Если последним индексом будет освобождённый ассет, оно спокойно удалится для освобождения места


Но вопрос остаётся одним
Раньше использовалась хэш-таблица на строках для ассетов
Стоит ли мне использовать хэширование строк для поиска?
По сути тогда строки становятся бесполезны
А с другой стороны, я могу воспользоваться бинарным поиском по массиву(std::vector)
Вообщем, в этой реализации происходит просто итерируемое сравнние строк, O(N)

Главная цель - стать совершенством
стать лучшим, стать величайшим, стать праймом

Чтобы основание было настолько надёжным
Чтобы потом нельзя было сказать "сделано ненадёжно, надо переделывать с нуля"
И ассет менеджер как раз является ненадёжным на данный момент

А также вообщем мне нужно добавить новый тип - изображения(прямо в текстуру)
Но перегружать ненадёжный фундвмент это такая себе идея




ИМПОРТИРОВАНИЕ И ХРАНЕНИЕ ИМПОРТИРОВАННОЙ ИНФОРМАЦИИ
Сырых бинарных данных недостаточно, поэтому надо как-то обрабатывать и хранить
У каждого есть определенная логика и свой способ использовать ассет

1. Хранение
 - Идея 1
  - Стурктура Asset будет содержать в себе до 5 сырых адресов uintptr_t (uintptr_t ptrs[5] = {0,0,0,0,0})
  - В структуру определенный загрузчик (например, физический движок или клиент) записывает свой адрес своей структуры для
     мгновенного непосредственного обращения
  - Записать както так: ptrs[0] = reinterpret_cast<uintptr_t>(...);
  - Однако каждый участок лолжен знать, куда обращаться
  - Практически должно быть быстро
  - Вопрос освобождения памяти при освобождении ассета
  - Если что-то не задействовано(например, клиентская часть на серверной), достаточно просто оставить нули
 - Идея 2
  - Вообще превратить Asset в класс и превращать в наследников, которые отвечают за конкретный тип и за конкретные данные
  - Вопрос освобождения памяти при освобождении ассета также примечателен
 - Идея 3
  - Сохранить как и ранее, когда каждый участок доставал из ассета свои данные и сохранял их у себя в мапах или где угодно
 - Идея 4
  - Примерно также, как идея 1, но вместо адресов сохранять шаблонных классов-наследников, которые будут освобождаться при освобождении
   ассета. Виртуальную функцию импорта ассетов можно перегрузить в таком случае
  - RawImportedEntity entities[5];
  - Проблема: Класс внутри структуры выглядит абсурдно


2. Обработка
 - Вот тут хз
 - Идея 1
  - Можно давать сырые данные тогда классу из Идеи 4 про обработку



class RawImportedEntity {
public:
    bool notUsing = true; // Структура самостоятельно заменит флаг

    virtual void free() {}
    virtual void raw(const std::vector<uint8_t>& data) {}
}

class ClientImportedModel : public RawImportedEntity {
public:
    Model* ptr = 0x0;

    void free() override {
        // ...
    }
    void raw(const std::vector<uint8_t>& data) override {
    }
}
*/
#pragma once

#include <vector>
#include <deque>
#include <string>
#include <cstdint>
#include <atomic>
#include <thread>
#include <future>

#include "IOGetter.hpp"
#include "AssetType.hpp"

// Ассет менеджер длья MipuWorld
namespace MipuWorldAssetManager {
    using rmver = void(*)(void*);
    struct ImportedAssetEntity {
        void* ptr = nullptr;
        rmver rmv = nullptr;
        
        template<typename T>
        T* get() const { return static_cast<T*>(ptr); }

        template<typename T>
        void write(T* addr) {
            ptr = static_cast<void*>(addr);
        }

        void write(std::nullptr_t addr) {
            ptr = addr;
        }

        void writeRemover(rmver rmvptr) {
            rmv = rmvptr;
        }

        void release() {
            if (ptr && rmv) rmv(ptr);
            ptr = nullptr;
            rmv = nullptr;
        }
    };


    constexpr size_t MAX_IMPORTED_SIZE = 5;

    struct Asset {
        // Счётчик использований
        // А также счётчик тиков перед освобождением
        Asset() = default;

        
// Запрещаем копирование, чтобы компилятор не путался
    Asset(const Asset&) = delete;
    Asset& operator=(const Asset&) = delete;

    // РАЗРЕШАЕМ ПЕРЕПИСЫВАНИЕ/ПЕРЕМЕЩЕНИЕ для std::deque
    Asset(Asset&& other) noexcept 
        : usedCount(other.usedCount),
          unusedTickLeft(other.unusedTickLeft),
          rawData(std::move(other.rawData)),
          AssetName(std::move(other.AssetName)),
            isSuccesfullyLoaded(std::move(other.isSuccesfullyLoaded)),
          notUsing(other.notUsing),
          dataIsHandled(other.dataIsHandled),
          confirmedType(other.confirmedType),
          isRawReady(other.isRawReady.load()) // Безопасно переносим состояние атомика
    {
        // Копируем массив Imported (если Imported это обычный массив, он просто скопируется)
        for(size_t i = 0; i < MAX_IMPORTED_SIZE; ++i) {
            Imported[i] = std::move(other.Imported[i]);
        }
    }

    // Оператор перемещающего присваивания (на всякий случай)
    Asset& operator=(Asset&& other) noexcept {
        if (this != &other) {
            usedCount = other.usedCount;
            unusedTickLeft = other.unusedTickLeft;
            rawData = std::move(other.rawData);
            AssetName = std::move(other.AssetName);
            isSuccesfullyLoaded = std::move(other.isSuccesfullyLoaded);
            notUsing = other.notUsing;
            dataIsHandled = other.dataIsHandled;
            confirmedType = other.confirmedType;
            isRawReady.store(other.isRawReady.load());
            for(size_t i = 0; i < MAX_IMPORTED_SIZE; ++i) {
                Imported[i] = std::move(other.Imported[i]);
            }
        }
        return *this;
    }


        uint16_t usedCount = 0;
        uint8_t unusedTickLeft = 255;

        std::vector<uint8_t> rawData;
        std::string AssetName = "";

        bool isSuccesfullyLoaded = false;
        bool notUsing = true;
        bool dataIsHandled = false;

        AssetType confirmedType = AssetType::IDK;

        std::jthrad getting_thread;

        // 1. Данные готовы
        // 2. Асинхронность больше не задействуется
        // 3. К данным можно обращаться
        // 4. Объект можно освобождать
        // 5. rawData готов для чтения обработчиками
        std::atomic<bool> isRawReady = false;

        ImportedAssetEntity Imported[MAX_IMPORTED_SIZE];

        void whenReady(bool isSuccess) {
            // Технически, whenReady является асинхронным вызовом(но вооббщем в другом потоке) во время асинхронного вызова
            // Надо что-то такое сделать
            
            // Ладно не знаю как
            // Но далее обработка сырых данных уже синхронная
            isSuccesfullyLoaded = isSuccess;

            isRawReady.store(true, std::memory_order_release);
        }

        void finalize() {
            // Будет вызываться, если определён:
            // 1. Тип ассета
            // 2. Да и вообщем данные, обработчик и всякое такое
        }
        void whenDataReady(); // Будет объявлен в Handler.hpp

        void load(const std::string& addr) {
            if (!notUsing) return;

            notUsing = false;
            AssetName = addr;


            // Процесс получения данных
            getting_thread = std::jthread([this]() {
                IOGetter::handle(AssetName, rawData, [this](bool success) {
                    this->whenReady(success);
                });
            });
        }
        void releaseImported() {
            for (auto& i : Imported) {
                i.release();
            }
        }
        void freeRaw() {
            // ИСПОЛЬЗУЕТСЯ ТОЛЬКО ПРИ ГАРАНТИИ, ЧТО АССЕТ ПОЛНОСТЬЮ ИМПОРТИРОВАН
            // ИЛИ ЕСЛИ НУЖНО ОСВОБОДИТЬ СЛОТ
            if (isSuccesfullyLoaded) {
                rawData = {};

                isSuccesfullyLoaded = false;
            }
        }
        void free() {
            if (notUsing) return;
            freeRaw();
            releaseImported();
            usedCount = 0;
            notUsing = true;
            isRawReady = false; // Незн вызываются ли атомарные операции, но вприцнипе тут многопоточность уже не важна
        }
    
        // Принудительно выполняет парс файла вне тиков
        void forceHandle() {
            if (!it->dataIsHandled) {
                if (it->isSuccesfullyLoaded) {
                    it->whenDataReady();
                }
                it->dataIsHandled = true;
            }
        }
        
        ~Asset() {
            // Плевать, готова ли структура
            // Единственный неудалённый мусор - импортированный контент
            releaseImported();
        }
    };


    //std::vector<Asset> loadedAssets; // Плоский массив
    std::deque<Asset> loadedAssets;
    using AssetAddr = std::pair<size_t, Asset*>;

    AssetAddr createFreeSlot() {
        loadedAssets.push_back(Asset{});
        size_t idx = loadedAssets.size()-1;
        return {idx, &loadedAssets[idx]};
    }
    AssetAddr findOrCreateSlot(const std::string& addr) {
        size_t freeIdx = 0;
        bool haveFree = false;

        auto it = loadedAssets.begin();
        while (it != loadedAssets.end()) {
            if (!it->notUsing && it->AssetName == addr) {
                return {
                    std::distance(loadedAssets.begin(), it),
                    std::addressof(*it)
                };
            }


            if (!haveFree) {
                if (it->notUsing) {
                    freeIdx = std::distance(loadedAssets.begin(), it);
                    haveFree = true;
                }
            }
            it++;
        }

        if (haveFree) {
            return {freeIdx, std::addressof(loadedAssets[freeIdx])};
        } else {
            return createFreeSlot();
        }
    }

    Asset* get(size_t idx) {
        if (loadedAssets.size() <= idx) return nullptr;

        Asset& asset = loadedAssets[idx];
        if (asset.notUsing || !asset.dataIsHandled) return nullptr; // Слот освобождён или не готов. Запрашиваемый не увидит полезной информации

        return std::addressof(asset);
    }

    AssetAddr use(const std::string& name) {
        AssetAddr a = findOrCreateSlot(name);

        Asset* asset = a.second;
        asset->usedCount++;

        if (asset->notUsing) {
            asset->load(name);
        }

        return a;
    }

    void unuse(Asset* asset) {
        if (asset->notUsing) return;

        if (asset->usedCount != 0) asset->usedCount--;
        else {
            asset->unusedTickLeft = 255;
        }
    }

    void unuse(size_t idx) {
        if (loadedAssets.size() <= idx) return;

        Asset& asset = loadedAssets[idx];
        if (asset.notUsing) return;

        if (asset.usedCount != 0) asset.usedCount--;
        else {
            // Освобождение
            asset.unusedTickLeft = 255;
        }
    }

    void tickGetted() {
        if (loadedAssets.empty()) return;

        auto it = loadedAssets.begin();
        while (it != loadedAssets.end()) {
            if (!it->notUsing && it->isRawReady.load() && !it->dataIsHandled) {
                if (it->isSuccesfullyLoaded) {
                    it->whenDataReady();
                }
                it->dataIsHandled = true;
            }
            it++;
        }
    }

    void tickUnused() {
        if (loadedAssets.empty()) return;

        // Отложенное освобождение с учётом, что ассеты могут до сих пор асинхронно получать данные
        auto it = loadedAssets.begin();
        while (it != loadedAssets.end()) {
            if (!it->notUsing && it->usedCount==0 && it->isRawReady.load()) {
                it->unusedTickLeft--;
                if (it->unusedTickLeft == 0) {
                    it->free();
                }
            }
            it++;
        }
        
        // Освобождаем
        size_t crop = 0;
        while (it != loadedAssets.begin()) {
            it--;
            if (it->notUsing) crop++;
            else break;
        }
        if (crop > 0) {
            loadedAssets.resize(loadedAssets.size() - crop);
        }
    }

    void freeAllAssets() {
        auto it = loadedAssets.begin();
        while (it != loadedAssets.end()) {
            it->free();
            it++;
        }
    }
};