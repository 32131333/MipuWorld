#pragma once

#include "../Instance.hpp"
#include <unordered_map>
#include <unordered_set>
#include <string>
#include <fstream>
#include <vector>
#include <cstddef>
#include <thread>
#include <mutex>
#include <queue>
#include <set>
#include <stdexcept>
#include "../../packets.hpp"

#include "../../utils/is_sub_path.hpp"
//#include <future>

namespace fs = std::filesystem;

// Идея
// упросить взаимодействие
// можно ввести структуру AssetPointer,
// которая может быть привязана к чему-либо
/*

struct AssetPointer {
    std::string AssetName;
    int type;

    InstancePointer AssetManagerCached;

    AssetPointer(std::string AssetName, int type) {
        // Поиск AssetManager, что-то там
        // InstancePointer::resolve возвращает Instance*, но гарантированно известно, что лежит AssetManager*
        AssetManager* am = static_cast<AssetManager*>(AssetManagerCached.resolve());

        // Претендуем на ассет
        am->use(AssetName, type);
    }
    ~AssetPointer() {
        // Автоматическая выгрузка
    }

    RawAsset* resolve() {
        // Вообще, пока этот указатель существует, сырой ассет гарантированно существует, и никогда не станет висячей ссылкой
        // хотя я неожиданно вспомнил, что в AssetManager RawAsset сохранена в std::unique_ptr
        AssetManager* am = static_cast<AssetManager*>(AssetManagerCached.resolve());
        
        return am->getAsset(AssetName); // Если ассет отсутствует, вернётся nullptr
    }

    RawAsset* operator->() {
        RawAsser* a = resolve();
        if (!a) {
            throw std::runtime_error("AssetPointer error");
        }
        return a;
    }
};

*/

#include "../../utils/get_executable_path.hpp"

enum class AssetType {
    Unknown = 0,
    Mesh = 1
};

struct RawAsset {
    AssetType type = AssetType::Unknown;
    std::vector<std::byte> data;
};

// Raw Asset Manager
class AssetManager : public Instance {
    protected:
        std::vector<std::jthread> loading_threads;
        std::mutex mtx;
        std::mutex mtx1;
        std::queue<std::string> queue;
        fs::path _p;

        std::unordered_map<std::string, uint8_t> assetsReadyToRemove;
    public:
        std::unordered_map<std::string, std::unique_ptr<RawAsset>> assets;
        std::unordered_map<std::string, std::set<Instance*>> usingd;
        Signal<std::string, bool> onAssetUse; // bool -> loaded, unloaded

        AssetManager() : Instance() {
            classNames.push_back("AssetManager");
            saveable = false;
            destroyable = false;
            local = true; // Нисколько даже не реплицируется
            _p = get_executable_path();
        }

        bool handleName(const std::string& name, int type = 0) {
            // Чекаем URI Scheme
            if (name.starts_with("asset://")) {
                // Читаем локальный ассет
                fs::path path = _p / "assets" / name.substr(8); // Обрезаем asset://

                // Проверка от того, чтобы не присутствовали перескоки вне директории
                auto absolutePath = fs::absolute(path);

                if (!is_sub_path(_p, path)) {
                    std::cerr << "[System] !!! Tried to enter under root directory. Asset parsing is cancelled (" << absolutePath << ") !!!";
                    return false;
                };

                std::cout << "[System] We're got local asset so we're trying to read " << absolutePath << std::endl;
                std::ifstream file(path, std::ios::binary | std::ios::ate);

                bool r = false;

                if (file.is_open()) {
                    std::streamsize size = file.tellg();
                    file.seekg(0, std::ios::beg);

                    std::vector<std::byte> buffer(static_cast<size_t>(size));

                    if (file.read(reinterpret_cast<char*>(buffer.data()), size)) {
                        /* данные в буфере */
                        {
                            std::lock_guard<std::mutex> lock(mtx);
                            assets[name] = std::make_unique<RawAsset>(static_cast<AssetType>(type), std::move(buffer));
                        }
                        r = true;
                    }

                    file.close();
                } else {
                    std::cerr << "[System] Can not read " << name << " :<" << std::endl;
                }
                return r;
            }
            return false;
        }

        RawAsset* getAsset(const std::string& name) {
            std::lock_guard lock(mtx);
            auto it = assets.find(name);
            if (it != assets.end()) {
                return it->second.get(); // Возвращаем чистый указатель на стабильный адрес
            }
            return nullptr;
        }

        bool has(const std::string& name) {
            std::lock_guard lock(mtx);
            return assets.count(name);
        }

        void loadAsync(std::string name, int type = 0) {
            loading_threads.emplace_back([this, name, type](std::stop_token st) {
                try {
                    if (handleName(name, type)) {
                        if (st.stop_requested()) return; // Проверка, не пора ли закругляться
                        std::lock_guard lock(mtx1);
                        queue.push(name);
                    }
                } catch (const std::exception& err) {
                    std::cerr << "[System] Cannot read asset " << name << ": " << err.what() << std::endl;
                };
            });
        }

        void unload(const std::string& name) {
            {
                std::lock_guard<std::mutex> lock(mtx);
                assets.erase(name);
            }
            onAssetUse.fire(name, false);
        }

        void use(Instance* whoami, const std::string& name, int type = 0) {
            std::cout << "[System] Requested asset " << name << std::endl;
            if (name.empty()) return;

            std::lock_guard lock(mtx);
            usingd[name].insert(whoami);
            if (usingd[name].size() == 1) {
                auto it = assetsReadyToRemove.find(name);
                if (it == assetsReadyToRemove.end()) {
                    // Новый ассет
                    loadAsync(name, type);
                } else {
                    // Похоже, ассет ранее был использован и к готовился удалиться
                    // Восстанавливаем
                    assetsReadyToRemove.erase(it);
                }
            }
        }
        void unuse(Instance* whoami, const std::string& name) {
            if (name.empty()) return;
            if (!usingd.count(name)) {
                return;
            }
            usingd[name].erase(whoami);
            if (usingd[name].empty()) {
                usingd.erase(name);
                // Готовим к удалению
                assetsReadyToRemove[name] = 255;
            }
        }

        void update(float dt) override {
            Instance::update(dt);
            static float s = 1.0f;

            {
                // Из асинхронного парса
                std::lock_guard<std::mutex> lock(mtx1);
                while (!queue.empty()) {
                    onAssetUse.fire(queue.front(), true);
                    std::cout << "[System] Loaded asset " << queue.front() << "!"  << std::endl;
                    queue.pop();
                }
            }


            s -= dt;
            if (s<=0) {
                s = 1.0f;
                // Итерируемся по всем ассетам, которые готовятся быть удаленными
                // эта штуковина вроде называется отложенным удалением
                auto it = assetsReadyToRemove.begin();
                while (it != assetsReadyToRemove.end()) {
                    auto& seconds = it->second;
                    auto& name = it->first;
                    seconds -= 1;
                    if (seconds == 0) {
                        unload(name);
                        it = assetsReadyToRemove.erase(it);
                    } else {
                        it++;
                    }
                }

                // Важно: надо проверить, обращается ли этот цикл к чему-то, откуда приходит из других потоков
                // Просто елси оно используется, тогда мне надо использовать мьютекс
            }
        }
};

class UsingAssets {
protected:
    Instance* _self;
    std::unordered_map<PropertyID, int> _bindedProperties;

    bool _isBound = false;

    AssetManager* _getManager() {
        auto root = _self->getRoot();
        if (!root || root == _self) return nullptr;
        return static_cast<AssetManager*>(root->findFirstChildWhichIsA("AssetManager"));
    }

public:
    UsingAssets(Instance* self) : _self(self) {
        // Логика перепривязки при перемещении в дереве
        _self->_onChildMoved.connect([this](Instance* i, std::string state) {
            if (state == "created") {
                auto manager = _getManager();
                if (manager) {
                    /*for (const auto& name : _active) manager->use(_self, name);
                    _isBound = true;*/
                    for (const auto& [name, type] : _bindedProperties) {
                        manager->use(
                            _self,
                            std::get<std::string>(_self->getCorrectlyProperty(name)),
                            type
                        );
                        _isBound = true;
                    }
                }
            } else if (state == "deleted") {
                auto manager = _getManager();
                if (manager) {
                    for (const auto& [name, type] : _bindedProperties) {
                        manager->use(
                            _self,
                            std::get<std::string>(_self->getCorrectlyProperty(name))
                        );
                    }
                }
                _isBound = false;
            }
        });
        self->_onChildMovedInRoot.connect([this](Instance* i, std::string state) {
            if (i->isA("AssetManager")) {
                AssetManager* manager = dynamic_cast<AssetManager*>(i);

                if (state == "created") {
                    for (const auto& [name, type] : _bindedProperties) {
                        manager->use(
                            _self,
                            std::get<std::string>(_self->getCorrectlyProperty(name)),
                            type
                        );
                        _isBound = true;
                    }
                } else if (state == "deleted") {
                    for (const auto& [name, type] : _bindedProperties) {
                        manager->use(
                            _self,
                            std::get<std::string>(_self->getCorrectlyProperty(name))
                        );
                        _isBound = false;
                    }
                };
            };
        });

        // ПРИВЯЗКА СОБЫТИЙ
        _self->onPropertyChanged.connect([this](const PropertyID& p, const std::string& whoami) {
            // whoami вообще не нужен, как думаю
            if (_bindedProperties.count(p)) {
                request(
                    std::get<std::string>(_self->getCorrectlyProperty(p)),
                    _bindedProperties[p]
                );
            }
        });
        _self->onBeforePropertyChanged.connect([this](const PropertyID& p, const std::string& whoami) {
            // Функция вызывается еще до готовки перезаписать(если код гарантирует вызов Signal)
            if (_bindedProperties.count(p)) {
                std::string assetPath = std::get<std::string>(_self->getCorrectlyProperty(p));
                if (!assetPath.empty()) {
                    release(
                        assetPath
                    );
                }
            }
        });
    }


    // Низкоуровневый запрос
    void request(const std::string& name, int type = 0) {
        //if (_active.contains(name)) return;
        
        if (auto manager = _getManager()) {
            manager->use(_self, name, type);
            _isBound = true;
        }
    }

    // Низкоуровневый отказ
    void release(const std::string& name) {
        //if (!_active.contains(name)) return;

        if (auto manager = _getManager()) {
            manager->unuse(_self, name);
        }
    }


    // Хорошо. А теперь дай мне реализовать привязку свойств по-своему
    void bindPropertyWithAsset(const PropertyID& propertyName, int type = 0) {
        _bindedProperties[propertyName] = type;
        std::string s = std::get<std::string>(_self->getCorrectlyProperty(propertyName));
        request(s);
    }


    virtual ~UsingAssets() {
        if (auto manager = _getManager()) {
            /*for (const auto& name : _active) {
                manager->unuse(_self, name);
            }*/
            for (const auto& [name, type] : _bindedProperties) {
                manager->use(
                    _self,
                    std::get<std::string>(_self->getCorrectlyProperty(name))
                );
            }
        }
    }
};

/*

12.04.2026
Я дореализовал AssetManager
ОДНАКО У НЕГО ЕСТЬ ГЛУБОКИЕ ПРОБЛЕМЫ

Схема такая:
1. Добавленный объект обращается к корневому экземпляру game через "this->getRoot()" при каждом изменении его родителя
2. Объект ищет экземпляр с именем класса "AssetManager"(как было с UserInputService)
3. Еcли AssetManager был найден, он сохраняет его путь, сам он объявляет, что использует какой-нибудь ассет
4. AssetManager через события просто говорит после успешной загрузки, что что-то используется

Проблемы:
1. Гонка состояний: Объекты могут объявиться еще задолго до полной инициализации
2. Синхронность: Допустим, если http-запросы задержутся, клиент просто "не будет отвечать". Так как поток всей иерархии и рендера один
3. Иерархия: Instance может и появляться, и исчезать, использовать ассеты или не использовать. Или вообще удалиться или выйти за зону game

ПРОБЛЕМА 2 ЧАСТИЧНО РЕШЕНА
Однако с .detach() есть один прикол, что this может "пропасть", что маловероятно

*/