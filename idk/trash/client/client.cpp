#include <enet/enet.h>


// Другие модули
#include <nlohmann/json.hpp>

// Дефалтные модули
#include <iostream>
#include <string>
#include <set>
#include <chrono>
#include <stdexcept>
#include <thread>
#include <queue>
#include <unordered_map>
#include <cstdint>
#include <sstream>

// Модули MipuWorld
#include "../engine/instance/Instance.hpp"
#include "../engine/instance/game/Game.hpp"
#include "../engine/instance/game/UserInputService.hpp"
#include "../engine/instance/game/PlayerCamera.hpp"
#include "../engine/instance/part/BasePart.hpp"
#include "../engine/instance/model/Model.hpp"
#include "../engine/instance/assetmanager/assetmanager.hpp"
#include "../engine/instance/InstanceDeserialize.hpp"
#include "../engine/instance/InstanceFactory.hpp"
#include "../engine/instance/InstanceClasses.hpp"
#include "../engine/packets.hpp"
#include "../engine/binarypackets.hpp"

// 01.05.2026. Да начнется новая эпоха с иклауда психворл
//#include "../engine/physics/setup.hpp"
#include "../engine/physics/jsetup.hpp"

#include "rnderer2.hpp"

// Мангнум
#include <Magnum/GL/DefaultFramebuffer.h>
#include <Magnum/GL/Mesh.h>
#include <Magnum/GL/Texture.h>
#include <Magnum/GL/TextureFormat.h>
#include <Magnum/Trade/TextureData.h>
#include <Magnum/ImageView.h>
#include <Magnum/Trade/ImageData.h>
#include <Magnum/Platform/Sdl2Application.h>
#include <Magnum/GL/Renderer.h>
#include <Magnum/Math/Angle.h>
#include <Magnum/Math/Color.h>
#include <Magnum/Math/Matrix4.h>
#include <Magnum/Primitives/Cube.h>
#include <Magnum/Primitives/Capsule.h>
#include <Magnum/Primitives/Cone.h>
#include <Magnum/Primitives/Cylinder.h>
#include <Magnum/Primitives/UvSphere.h>
#include <Magnum/Trade/MeshData.h>
#include <Magnum/MeshTools/Compile.h>
#include <Magnum/Shaders/Phong.h>
#include <Magnum/Trade/AbstractImporter.h>
#include <Corrade/Containers/ArrayView.h>
#include <Corrade/PluginManager/Manager.h>
#include <Magnum/PixelFormat.h>
#include <Magnum/MeshTools/Transform.h>

#include <magic_enum.hpp>


using ImporterManager = Corrade::PluginManager::Manager<Magnum::Trade::AbstractImporter>;

using namespace Magnum;
using namespace Magnum::Math::Literals; // Для 45.0_degf и т.д.

SideInfo inf{
    0, ""
};

class Client : public Platform::Application {
    private:
        Instance* Root = nullptr;
        PlayerCamera* CameraInstance = nullptr;
        Instance* uis = nullptr;
        Instance* asstsMngr = nullptr;
        Instance* LocalPlayer = nullptr;

        std::unordered_map<Instance*, mpJtWorld*> Worlds;
        
        ENetHost* client;

        ENetAddress address;
        ENetEvent event;
        ENetPeer *peer;

        std::queue<PacketData> packetsQueue;
        std::mutex queueMtx;

        std::thread nth;

        int t = 0;
        
        std::chrono::high_resolution_clock::time_point lastTime = std::chrono::high_resolution_clock::now();
        const float targetFrameTime = 1.0f / 60.0f;


        void sendPacketToServer(ClientPacketType packetType, const std::vector<uint8_t>& data, bool reliable = true) {
            /*std::string message = std::string(1, packetType) + data;
            ENetPacket* packet = enet_packet_create(
                message.c_str(),
                message.size() + 1,
                reliable ? ENET_PACKET_FLAG_RELIABLE : 0
            );*/
            std::vector<uint8_t> fullData;
            fullData.reserve(1 + data.size());
    
            fullData.push_back(static_cast<uint8_t>(packetType));
            fullData.insert(fullData.end(), data.begin(), data.end());

            ENetPacket* pkt = enet_packet_create(
                fullData.data(), 
                fullData.size(),
                reliable ? ENET_PACKET_FLAG_RELIABLE : 0
            );
            enet_peer_send(peer, 0, pkt);
        }


        std::set<std::pair<Instance*, PropertyID>> dirtyProperties;
        std::set<std::pair<Instance*, PropertyID>> reliableProperties;

        void handleMyOwnInstanceServerMutation(Instance* i, PropertyID key, std::string whoami = "idk") {
            if (whoami == "sync" || i->local) return;
            //if (!(i->PropertiesData[key].ownableByPlayer)) return;

            long long now = std::chrono::duration_cast<std::chrono::milliseconds>(
				std::chrono::system_clock::now().time_since_epoch()
			).count();
            long long delta = now - i->PropertiesData[key].lastChanged;


            if (delta < 100) { // Если долбят часто
                i->PropertiesData[key].isStreaming = true;
                i->PropertiesData[key].isStramingEarlyWent = false;
                
                // Добавляем в очередь на проверку "остывания"
                dirtyProperties.insert({i, key});
            } else {
                reliableProperties.insert({i, key});
            }
        }

        
        void sendProperties(bool clearly = true) {
            auto& targetCollection = clearly ? reliableProperties : dirtyProperties;
            if (targetCollection.empty()) return;

            BinaryPacket b;
            int writes = 0;
            const int maxWrites = 100;

            // Временный вектор для элементов, которые мы успешно обработали и хотим удалить/пропустить
            std::vector<std::pair<Instance*, PropertyID>> processed;

            for (auto const& pair : targetCollection) {
                Instance* i = pair.first;
                PropertyID key = pair.second;

                if (!clearly) {
                    // Если свойство не транслируется или уже улетело ненадежным пакетом
                    if (!((!i->PropertiesData[key].isStramingEarlyWent) && i->PropertiesData[key].isStreaming)) {
                        continue;
                    }
                    i->PropertiesData[key].isStramingEarlyWent = true;
                }

                // Записываем данные в буфер пакета
                b.writeString(i->InstanceID);
                b.write((uint8_t)key);
                writePropertyValue(b, i->getCorrectlyProperty(key), i->PropertiesData[key].type);

                processed.push_back(pair);
                writes++;

                // Если буфер заполнился, отправляем накопленную пачку
                if (writes >= maxWrites) {
                    sendPacketToServer(REPLICATE_INSTANCE_MUTATION, b.buffer, clearly);
                    b.buffer.clear();
                    writes = 0;
                }
            }

            // Отправляем оставшиеся в буфере свойства
            if (!b.buffer.empty()) {
                sendPacketToServer(REPLICATE_INSTANCE_MUTATION, b.buffer, clearly);
            }

            // Только ПОСЛЕ завершения итерации безопасно удаляем отправленные надежные свойства
            if (clearly) {
                for (auto const& pair : processed) {
                    targetCollection.erase(pair);
                }
            }
        }

        void processCooldowns() {
            long long now = std::chrono::duration_cast<std::chrono::milliseconds>(
				std::chrono::system_clock::now().time_since_epoch()
			).count();
            auto it = dirtyProperties.begin();
    
            while (it != dirtyProperties.end()) {
                Instance* i = it->first;
                PropertyID key = it->second;
        
                long long delta = now - i->PropertiesData[key].lastChanged;
        
                if (delta > 200) { // Объект "остыл" (не менялся 200мс)
                    if (i->PropertiesData[key].isStreaming) {
                        // Шлем ФИНАЛЬНЫЙ Reliable пакет, чтобы зафиксировать состояние                        
                        i->PropertiesData[key].isStreaming = false;
                        //handleMyOwnInstanceServerMutation(i, key);
                        reliableProperties.insert({i, key});
                    }
                    it = dirtyProperties.erase(it); // Убираем из очереди на проверку
                } else {
                    ++it;
                }
            }
        }

        void handleOnNewAsset(const std::string& assetName, bool usingd) {
            AssetManager* am = dynamic_cast<AssetManager*>(this->asstsMngr);

            std::cout << "[Client] Working with " << assetName << "(" << (usingd ? "" : "not ") << "using)" << std::endl;
             
            if (usingd) {
                RawAsset* asset = am->getAsset(assetName);
                if (asset && asset->type==AssetType::Mesh) {
                    std::cout << "[Client] Okay. Is a Mesh :b" << std::endl;
                    // Используем менеджер плагинов, чтобы найти AnySceneImporter
                    // Он сам поймет по расширению или сигнатуре, что это gltf/glb
                    ImporterManager manager;
                    Corrade::Containers::Pointer<Magnum::Trade::AbstractImporter> importer = 
                        manager.loadAndInstantiate("TinyGltfImporter");

                    if(!importer) {
                        std::cout << "[Client] Importer is not defined :<" << std::endl;
                        // Не удалось загрузить плагин (проверь, установлен ли он)
                        return;
                    }

                    // Передаем данные. Важно: ArrayView не копирует данные, 
                    // он просто смотрит на твой std::vector<std::byte>
                    if(!importer->openData(

                        Corrade::Containers::arrayView(
                            reinterpret_cast<const char*>(asset->data.data()), 
                            asset->data.size()
                        )

                    )) {
                        return;
                    }

                    /*for(UnsignedInt i = 0; i < importer->textureCount(); ++i) {
                        // 1. Получаем данные о текстуре (фильтрация и т.д.)
                        auto textureData = importer->texture(i);
    
                        // 2. Получаем саму картинку, на которую ссылается текстура
                        auto imageData = importer->image2D(textureData->image());
    
                        // 3. Создаем текстуру в видеопамяти (Magnum GL)
                        GL::Texture2D texture;
                        texture.setMagnificationFilter(textureData->magnificationFilter())
                            .setMinificationFilter(textureData->minificationFilter(), textureData->mipmapFilter())
                            .setStorage(1, GL::textureFormat(imageData->format()), imageData->size())
                            .setSubImage(0, {}, *imageData);
           
                        texture.generateMipmap();

                        // 4. Сохраняем в мапу (по индексу или имени из импортера)
                        //Textures[std::to_string(i)] = std::move(texture);
                        Textures.emplace(i == 0 ? assetName : (assetName + std::to_string(i)), std::move(texture));
                    }*/
                    /*for(UnsignedInt i = 0; i < importer->meshCount(); ++i) {
                        auto mesh = importer->mesh(i);
                        Meshes.insert({
                            i == 0 ? assetName : (assetName+std::to_string(i)),
                            MeshTools::compile(*mesh)
                        });
                    }*/
                    for(UnsignedInt i = 0; i < importer->meshCount(); ++i) {
                        ModelGroups[assetName].push_back(MeshTools::compile(*importer->mesh(i)));
                    }
                    for(UnsignedInt i = 0; i < importer->textureCount(); ++i) {
                        // 1. Получаем данные о текстуре (фильтрация и т.д.)
                        auto textureData = importer->texture(i);
    
                        // 2. Получаем саму картинку, на которую ссылается текстура
                        auto imageData = importer->image2D(textureData->image());
    
                        // 3. Создаем текстуру в видеопамяти (Magnum GL)
                        GL::Texture2D texture;
                        texture
                            .setWrapping(GL::SamplerWrapping::ClampToEdge)
                            .setMagnificationFilter(textureData->magnificationFilter())
                            .setMinificationFilter(textureData->minificationFilter(), textureData->mipmapFilter())
                            .setStorage(1, GL::textureFormat(imageData->format()), imageData->size())
                            .setSubImage(0, {}, *imageData);
           
                        texture.generateMipmap();

                        // 4. Сохраняем в мапу (по индексу или имени из импортера)
                        //Textures[std::to_string(i)] = std::move(texture);
                        //Textures.emplace(i == 0 ? assetName : (assetName + std::to_string(i)), std::move(texture));
                        TextureGroups[assetName].push_back(std::move(texture));
                    }

                    /*auto meshData = importer->mesh(0);
                    if(meshData) {
                        // 4. Загружаем данные в GPU (создаем GL::Mesh)
                        // Этот код должен выполняться строго в основном потоке!
                        std::cout << "[Client] Successfully worked with mesh" << std::endl;
                        Meshes.insert({
                            assetName,
                            MeshTools::compile(*meshData)
                        });
                    }*/
                }
            } else {
                /*if (Meshes.count(assetName)) {
                    Meshes.erase(assetName);
                }*/
                for (const auto& [n,v] : ModelGroups) {
                    if (n.starts_with(assetName)) {
                        ModelGroups.erase(n);
                    }
                }
                for (const auto& [n,v] : TextureGroups) {
                    if (n.starts_with(assetName)) {
                        TextureGroups.erase(n);
                    }
                }
            }
        }

        void clearDirtyRecursive(Instance* i) {
            if (!i) return;

            // Убираем все свойства этого конкретного объекта из очереди
            for (auto const& [key, p] : i->getPropertiesName()) {
                dirtyProperties.erase({i, key});
                reliableProperties.erase({i, key});
            }

            // Идем глубже по дереву к детям
            for (Instance* child : i->children) {
                clearDirtyRecursive(child);
            }
        }


        void handleInstanceDelete(Instance& i) {
            clearDirtyRecursive(&i);
            i.destroy(true);
        }

        void handlePacket(ENetEvent& e) {
            //std::cout << "[Client] Received: " << (char*)e.packet->data << std::endl;
            //std::cout << "[Client] Packet size: " << e.packet->dataLength << " bytes" << std::endl;

            uint8_t packetID = e.packet->data[0];
            //std::string dataStr((char*)(e.packet->data + 1));
    
            // ПАРСИМ ТУТ (мьютекс еще свободен!)
            try {
                //auto parsedData = nlohmann::json::parse(dataStr);
                //BinaryReader reader(e.packet->data + 1, e.packet->dataLength - 1);
        
                // Только теперь блокируем, чтобы просто положить в очередь
                std::vector<uint8_t> body(e.packet->data + 1, e.packet->data + e.packet->dataLength);

                std::lock_guard<std::mutex> lock(queueMtx);
                packetsQueue.push(PacketData{ packetID, std::move(body) });
            } catch(...) {}
        }

        void handleParsedPacket(PacketData& p) {
            uint8_t packetID = p.id;
            //nlohmann::json j = p.data;
            //auto& b = p.data;
            BinaryReader b(p.payload.data(), p.payload.size());


            if (packetID == ServerPacketType::WORLD_FULL_DATA) {
                Root = deserializeInstanceRecursive(b);

                finalize_initialization();
            }
            if (packetID == ServerPacketType::HEWWO_MY_CUTE_PLAYER) {
                // На конце сервера возвращается только строка
                inf.PlayerID = b.readString();

                try {
                    Instance& i = Root->getInstanceByID(inf.PlayerID);
                    LocalPlayer = dynamic_cast<Instance*>(&i);

                    initialise_player_instance();

                    std::cout << "[Client] I am " << inf.PlayerID << std::endl;
                } catch (const std::exception& err) {
                    std::cerr << "[Client] Something happened when I tried to get who I am: " << err.what() << std::endl;
                    std::cout << "[Client] But I am " << inf.PlayerID << "???" << std::endl;
                };
                
                finalise_initialization_chase_two();
            }
            if (packetID == ServerPacketType::INSTANCE_MUTATION) {
                // Мне придется над этим думать т.к. я переделал впринципе пакет
                std::string instanceID = "";
                PropertyID property = PropertyID::Name;
                PropertyValue newValue = nullptr;

                Instance* i = nullptr;

                while (b.getOffset() < b.getSize()) {
                    try {
                        instanceID = b.readString();
                        i = &Root->getInstanceByID(instanceID);

                        property = (PropertyID)b.read<uint8_t>();
                                
                        // Вот тут нам надо как-то узнать тип
                        // Ладно, тогда мы вручную достаем получаемый тип
                        if (i) {
                            StrictPropertyType p = i->PropertiesData[property].type;
                            //if (p == StrictPropertyType::String) std::cout << "[Client] Got a value" << std::endl;
                            newValue = readPropertyValue(b, p);
                        }
                                
                                
                                
                        bool canReplicate = true;
                        if (i->PropertiesData[property].ownableByPlayer && i->getOwner() == LocalPlayer) {
                            canReplicate = false;
                        }

                        /*std::cout
                            << "[Client] Property name: "
                            << magic_enum::enum_name(property)
                            << ". Known type: "
                            << magic_enum::enum_name(i->PropertiesData[property].type);*/

                        //if (std::holds_alternative<std::string>(newValue)) std::cout << "[Client] Got a value" << std::endl;
                        if (canReplicate) i->setProperty(property, newValue, true, true, "sync");
                    } catch(const std::exception& err) {
                        std::cerr << "[Client] Oh!! I got a error during the instance mutation resolving: " << err.what() << std::endl;
                    }
                }
            }
            if (packetID == ServerPacketType::INSTANCE_CHILD_MOVE) {
                Instance& i = Root->getInstanceByID(b.readString());
                uint8_t state = b.read<uint8_t>();
                
                if (state == 1) {
                    try {
                        Instance& ni = Root->getInstanceByID(b.readString());
                        ni.appendChild(i, false);
                    } catch (...) {
                        handleInstanceDelete(i);
                    }
                } else if (state == 2) {
                    i.destroy(true);
                }
            }
            if (packetID == ServerPacketType::INSTANCE_CREATE) {
                Instance& i = Root->getInstanceByID(b.readString());
                Instance* ni = deserializeInstanceRecursive(b);
                i.appendChild(*ni, true);
            }
            if (packetID == ServerPacketType::INSTANCE_OWNER_CHANGE) {
                Instance& i = Root->getInstanceByID(b.readString());

                std::string newOwner = b.readString();
                if (newOwner.empty()) {
                    i.setNewOwner(nullptr, true);
                } else {
                    try {
                        Instance& o = Root->getInstanceByID(newOwner);
                        i.setNewOwner(&o, true);
                    } catch(...) {
                        i.setNewOwner(nullptr, true);
                    };
                }
            }
        }


        void InitialiseWorld(Instance* i) {
            Worlds[i] = setupMpJtWorld(i, asstsMngr, LocalPlayer);
            //Worlds[i]->whoami = LocalPlayer;

            i->onDestroy.connect([this,i] {
                mpJtWorld* w = Worlds[i];
                Worlds.erase(i);
                delete w;
            });
        }

        void finalize_initialization() {    
            Root->si = &inf;
                
            this->Root->appendChild(*(this->uis));
            this->Root->appendChild(*(this->CameraInstance));
            this->Root->appendChild(*(this->asstsMngr));


            Root->_onPropertyChanged.connect([this](Instance* i, PropertyID key, std::string whoami) {
                handleMyOwnInstanceServerMutation(i, key);
            });
        }
        void finalise_initialization_chase_two() {
            std::cout << "[Client] Initializing World >w<" << std::endl;
            for (Instance* i : Root->children) {
                if (i->isA("World")) {
                    InitialiseWorld(i);
                }
            }
        }

        void initialise_player_instance() {
            // LocalPlayer
            this->LocalPlayer->onPropertyChanged.connect([this](PropertyID key, const std::string& whoami) {
                if (this->LocalPlayer->InstanceID != Root->si->PlayerID) return;
                std::cout << "[Client] We're updated!!" << std::endl;
                if (key == PropertyID::Character) {
                    std::cout << "[Client] Wow. We got Character" << std::endl;
                    std::cout << "[Client] I am now physical " << std::get<std::string>(LocalPlayer->getCorrectlyProperty(key)) << std::endl;
                    this->CameraInstance->setProperty("Mode", "orbital");
                    this->CameraInstance->setProperty("PinnedTo", std::get<std::string>(LocalPlayer->getCorrectlyProperty(key)));
                }
            });
        }

        //std::unordered_map<std::string, GL::Mesh> Meshes;
        //std::unordered_map<std::string, GL::Texture2D> Textures;

        std::unordered_map<std::string, std::vector<GL::Mesh>> ModelGroups;
        std::unordered_map<std::string, std::vector<GL::Texture2D>> TextureGroups;

        //Shaders::Phong _shader;
        WorldShader  _shader{Magnum::NoCreate};
        SkyShader    _skyShader{Magnum::NoCreate};
        GL::Mesh     _skyMesh{Magnum::NoCreate};

        Matrix4 _transformation, _projection;

        Matrix4 viewMatrix;
        Matrix4 projectionMatrix;

        void drawEvent() override;
        void mouseMoveEvent(MouseMoveEvent& event) override;
        void viewportEvent(ViewportEvent& event) override;
        void keyPressEvent(KeyEvent& event) override;
        void keyReleaseEvent(KeyEvent& event) override;
    public:
        bool disconnected = false;
        explicit Client(const Arguments& arguments);
        ~Client() {
            if(nth.joinable()) nth.join();
            enet_peer_reset(this->peer);
            enet_host_destroy(this->client);
            enet_deinitialize();
        };

        void runENetEvent() {
            while (!disconnected) {
                while (enet_host_service(client, &event, 0) > 0) {
                    switch (event.type) {
                        case ENET_EVENT_TYPE_RECEIVE:
                            handlePacket(event);
                            enet_packet_destroy(event.packet);
                            break;
                        case ENET_EVENT_TYPE_DISCONNECT:
                            std::cout << "[Client] ITS SO BAD!!! WE ARE DISCONNECTED";
                            disconnected = true;
                            break;
                        default:
                            break;
                    }
                }
                //std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
        }

        void tick() {
            // Запускаем ENet прослушивание отдельно
            if (!disconnected) {
                auto currentTime = std::chrono::high_resolution_clock::now();
                float dt = std::chrono::duration<float>(currentTime - lastTime).count();
                lastTime = currentTime;

                // 1. Создаем временную очередь
                std::queue<PacketData> localQueue;

                // 2. БЫСТРО забираем всё из основной очереди под мьютексом
                {
                    std::lock_guard<std::mutex> lock(queueMtx);
                    while (!packetsQueue.empty()) {
                        localQueue.push(std::move(packetsQueue.front()));
                        packetsQueue.pop();
                    }
                } // Мьютекс освобождается ТУТ

                // 3. Спокойно обрабатываем пакеты БЕЗ блокировки сетевого потока
                while (!localQueue.empty()) {
                    try {
                        handleParsedPacket(localQueue.front());
                    } catch(const std::exception& err) {
                        std::cerr
                            << "[Client] Cannot resolve the "
                            << magic_enum::enum_name((ServerPacketType)localQueue.front().id)
                            << " packet: " << err.what();
                    }
                    localQueue.pop();
                }


                if (this->Root) {
                    this->Root->update(dt);
                }


                float clampedDt = std::min(dt, 0.1f);
                for (auto const& [instance, world] : Worlds) {
                    world->mpSimulationAndUpdate(clampedDt);
                }

                
                if (t % 3600 == 0) {
                    this->processCooldowns();
                }
                if (t % 2 == 0) {
                    //sendDirtyProperties();
                    sendProperties(false);
                }
                sendProperties(true);
            }


            t++;
        }
};


Client::Client(const Arguments& arguments): 
    Platform::Application{
        arguments,
        Configuration{}
            .setTitle("MipuWorld")
            .setWindowFlags(Configuration::WindowFlag::Resizable),
        GLConfiguration{}
            .setSampleCount(4),
    } 
{
    loadInstanceClasses();
    if (enet_initialize() != 0) {
        std::cout << "[Client] An error occurred while initializing ENet :<" << std::endl;
        disconnected = true;
    }


    client = enet_host_create(NULL, 1, 2, 0, 0);

    const char* host = "127.0.0.1"; 
    int port = 2104;

    /*if(arguments.argc > 1) {
        host = arguments.argv[1];
        std::cout << "[Client] Overriding server IP from command line: " << host << std::endl;
    }*/
    if(arguments.argc > 1) {
        host = "";
        std::stringstream ss(arguments.argv[1]);
	    std::string item;

	    while (std::getline(ss, item, ':')) {
		    if (host == "") {
                host = item.c_str();
            } else {
                port = std::stoi(item);
            }
	    }
    }
    std::cout << std::endl << "[Client] Get ready to connect to " << host << ":" << std::to_string(port) << " :>" << std::endl;

    enet_address_set_host(&address, host);
    address.port = port;

    std::cout << "[Client] Trying to connect :b" << std::endl;

    peer = enet_host_connect(client, &address, 2, 0);

    std::cout << "[Client] Let me check..." << std::endl;

    if (enet_host_service(client, &event, 5000) > 0 &&
        event.type == ENET_EVENT_TYPE_CONNECT) {
        std::cout << "[Client] WELCOME TO DREAM!!" << std::endl;
    } else {
        enet_peer_reset(peer);
        std::cout << "[Client] Failed to connect :<" << std::endl;
        disconnected = true;
    }

    // Создаем данные куба через встроенные примитивы Magnum
    //Meshes.insert({"Cube", MeshTools::compile(Primitives::cubeSolid())});

    ModelGroups["Primitives"].push_back(MeshTools::compile(Primitives::cubeSolid()));
    ModelGroups["Primitives"].push_back(MeshTools::compile(Primitives::uvSphereSolid(32, 32, Primitives::uvSphereTextureCoords::Generate)));
    
    auto cylinder = Primitives::cylinderSolid(16, 16, 1.0f, Primitives::CylinderFlag::CapEnds);
    /*MeshTools::transformVectorsInPlace(Matrix4::rotationX(90.0_degf), 
        cylinder.mutableAttribute<Vector3>(Trade::MeshAttribute::Position));*/
    ModelGroups["Primitives"].push_back(MeshTools::compile(cylinder));

    ModelGroups["Primitives"].push_back(MeshTools::compile(
    Primitives::capsule3DSolid(8, 1, 16, 0.5f))); 

    ModelGroups["Primitives"].push_back(MeshTools::compile(
        Primitives::coneSolid(16, 16, 1.0f, Primitives::ConeFlag::CapEnd)));
    

    static Magnum::GL::Texture2D whiteTexture;// Явно задаем 4 байта (RGBA)
    static const char data[] = { 
        char(255), char(255), char(255), char(255) 
    };
    
    whiteTexture.setStorage(1, Magnum::GL::TextureFormat::RGBA8, {1, 1})
                .setSubImage(0, {}, Magnum::ImageView2D{
                    Magnum::PixelFormat::RGBA8Unorm, 
                    {1, 1}, 
                    Magnum::Containers::ArrayView<const char>{data, 4} 
                });
    TextureGroups["d"].push_back(std::move(whiteTexture));


    // Шейдер по умолчанию (уже поддерживает освещение)
    /*_shader = Shaders::Phong{
        Shaders::Phong::Flag::DiffuseTexture | 
        Shaders::Phong::Flag::AmbientTexture
    };*/

    _shader    = WorldShader{};
    _skyShader = SkyShader{};
    _skyMesh   = makeSkyMesh();

    this->CameraInstance = dynamic_cast<PlayerCamera*>(InstanceFactory::getInstance().create("PlayerCamera"));
    /*this->CameraInstance->onPropertyChanged.connect([this](std::string key, std::string whoami) {
        if (key == "CFrame") {
            CFrame camCF = std::get<CFrame>((*(this->CameraInstance))["CFrame"]);

            Matrix4 cameraMatrix = Matrix4::translation({camCF.position.x, camCF.position.y, camCF.position.z})
                     * Matrix4::rotationY(Magnum::Math::Deg(camCF.rotation.yaw))
                     * Matrix4::rotationX(Magnum::Math::Deg(camCF.rotation.pitch))
                     * Matrix4::rotationZ(Magnum::Math::Deg(camCF.rotation.roll));

            Matrix4 viewMatrix = cameraMatrix.inverted();
        }
    }); не приносит никакой пользы*/
    this->CameraInstance->setProperty("CFrame", CFrame{0, 2, 0, 0, 90, 0});
    this->CameraInstance->local = true;

    this->uis = InstanceFactory::getInstance().create("UserInputService");
    this->uis->local = true;

    this->asstsMngr = InstanceFactory::getInstance().create("AssetManager");
    AssetManager* dddd = dynamic_cast<AssetManager*>(this->asstsMngr);
    dddd->onAssetUse.connect([this](const std::string& n, bool u) {
        this->handleOnNewAsset(n,u);
    });
    // asstsMngr по-умолчаниб local

    // ВСЕ 3 ЛОКАЛЬНЫХ ЭЛЕМЕНТА ДОБАВЛЯЮТСЯ В handleParsedPacket

    GL::Renderer::enable(GL::Renderer::Feature::DepthTest);
    GL::Renderer::setClearColor({0.15f, 0.15f, 0.15f, 1.0f});
    GL::Renderer::enable(GL::Renderer::Feature::Blending);
    GL::Renderer::setBlendFunction(GL::Renderer::BlendFunction::SourceAlpha, GL::Renderer::BlendFunction::OneMinusSourceAlpha);
    //GL::Renderer::setFaceCullingMode(GL::Renderer::PolygonFacing::Front);
    GL::Renderer::enable(GL::Renderer::Feature::FaceCulling);
    //GL::Renderer::enable(GL::Renderer::Feature::FramebufferSrgb);
    //GL::Renderer::setDepthMask(false); после этого PhongGL ничего не рисовал, даже прозрачные объекты

    this->nth = std::thread(&Client::runENetEvent, this);
}
void Client::viewportEvent(ViewportEvent& event) {
    GL::defaultFramebuffer.setViewport({{}, event.framebufferSize()});
}

void Client::drawEvent() {
    GL::defaultFramebuffer.clear(GL::FramebufferClear::Color | GL::FramebufferClear::Depth);

    // Твой рендер...
    if (this->Root) {
        float FOV = std::get<float>((*(this->CameraInstance))["FOV"]);
        std::string camMode = std::get<std::string>((*(this->CameraInstance))["Mode"]);

        // Настраиваем камеру (Проекция)
        auto viewportSize = Vector2{GL::defaultFramebuffer.viewport().size()};
        /*Matrix4 projection = Matrix4::perspectiveProjection(
            45.0_degf, viewportSize.aspectRatio(), 0.01f, 1000.0f);*/

        Matrix4 projection = Matrix4::perspectiveProjection(
            Deg(FOV),
            viewportSize.aspectRatio(), 
            0.5f,       // Увеличь ближнюю плоскость до 0.5
            2000.0f     // Дальность прорисовки можно сделать побольше
        );

        // Получаем матрицу вида из CameraInstance
        auto camCF = std::get<CFrame>(CameraInstance->getCorrectlyProperty("CFrame"));
        if (camMode == "orbital") {
            Instance* target = CameraInstance->getPinnedTo();
            if (target) {
                auto c = std::get<CFrame>(target->getCorrectlyProperty("CFrame"));
                camCF.position = Vec3{
                    camCF.position.x + c.position.x,
                    camCF.position.y + c.position.y,
                    camCF.position.z + c.position.z
                };
            }
        }

        // Позиция и вращение в правильном порядке
        Matrix4 camTransform = Matrix4::translation({camCF.position.x, camCF.position.y, camCF.position.z})
                     * Matrix4::rotationY(Deg(camCF.rotation.yaw))
                     * Matrix4::rotationX(Deg(camCF.rotation.pitch));

        // Матрица вида — это строго инверсия полной трансформации камеры
        Matrix4 view = camTransform.inverted();


        // Рисуем мир
        //Matrix4 viewProj = projection * view;
        //_shader.setLightPositions({{5.0f, 5.0f, 7.0f, 0.0f}});
        //drawRoot(*(this->Root), ModelGroups, TextureGroups, _shader, view, projection);
        //Magnum::Vector3 cameraPos{camCF.position.x, camCF.position.y, camCF.position.z};

        drawRoot(*Root, ModelGroups, TextureGroups,
         _shader, _skyShader, _skyMesh, view, projection);
    }
    this->tick();

    swapBuffers();
    redraw();
}

void Client::mouseMoveEvent(MouseMoveEvent& event) {
    if(!(event.buttons() & MouseMoveEvent::Button::Right)) return;

    float sensitivity = std::get<float>((*this->CameraInstance)["Sensitivity"]);
    float dyaw = event.relativePosition().x() * sensitivity;
    float dpitch = event.relativePosition().y() * sensitivity;
    
    std::string mode = std::get<std::string>(this->CameraInstance->getCorrectlyProperty("Mode"));
    std::string pinnedToID = std::get<std::string>(this->CameraInstance->getCorrectlyProperty("PinnedTo"));
    float distance = std::get<float>((*this->CameraInstance)["Distance"]);
    CFrame camCf = std::get<CFrame>(this->CameraInstance->getCorrectlyProperty("CFrame"));

    if (mode == "orbital") {
        Instance* target = this->CameraInstance->getPinnedTo();

        CFrame targetCf = std::get<CFrame>(target->getCorrectlyProperty("CFrame"));
        
        // 1. Обновляем углы в камере (накапливаем поворот мыши)
        float newYaw = camCf.rotation.yaw - dyaw;
        float newPitch = camCf.rotation.pitch - dpitch;

        // Ограничиваем наклон, чтобы не перевернуться (Clamping)
        if(newPitch > 89.0f) newPitch = 89.0f;
        if(newPitch < -89.0f) newPitch = -89.0f;

        // 2. Вычисляем новую позицию камеры через матрицы
        // Мы берем позицию цели и "отъезжаем" от нее с учетом поворота
        auto mat = Magnum::Matrix4::translation({targetCf.position.x, targetCf.position.y, targetCf.position.z})
                 * Magnum::Matrix4::rotationY(Magnum::Deg(newYaw))
                 * Magnum::Matrix4::rotationX(Magnum::Deg(newPitch))
                 * Magnum::Matrix4::translation({0.0f, 0.0f, distance});

        auto newPos = mat.translation();

        // 3. Сохраняем результат

        //std::cout << "[Client] Updating camera orbital pos :>" << std::endl;
        this->CameraInstance->setProperty("CFrame",
            CFrame{
                newPos.x() - targetCf.position.x,
                newPos.y() - targetCf.position.y,
                newPos.z() - targetCf.position.z,
                newPitch, newYaw, 0.0f
            },
            "event"
        );

    } else {
        this->CameraInstance->setProperty("CFrame",
            CFrame{
                camCf.position.x, camCf.position.y, camCf.position.z,
                camCf.rotation.pitch - dpitch,
                camCf.rotation.yaw - dyaw,
                camCf.rotation.roll,
            },
            "event"
        );
    }

    //event.setAccepted();
    //redraw();
}

void Client::keyPressEvent(KeyEvent& event) {
    if(event.isRepeated()) return; // Игнорируем авто-повтор клавиш

    std::string keyName = std::string{event.keyName()};
    //std::cout << keyName;
    UserInputService* uis = dynamic_cast<UserInputService*>(this->uis);
    if(!keyName.empty()) {
        uis->handleKeyPress(keyName);
    }
}
void Client::keyReleaseEvent(KeyEvent& event) {
    std::string keyName = std::string{event.keyName()};
    UserInputService* uis = dynamic_cast<UserInputService*>(this->uis);
    if(!keyName.empty()) {
        uis->handleKeyRemove(keyName);
    }
}


MAGNUM_APPLICATION_MAIN(Client);