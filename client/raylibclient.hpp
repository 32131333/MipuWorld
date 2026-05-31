#pragma once


// Импорт Raylib и ENet
// А также решение конфликтов при компиляции на Windows

#if defined(_WIN32)
    #define WIN32_LEAN_AND_MEAN  // Исключает редко используемые компоненты из заголовков Windows
    #define NOGDI             // Избавляет от Rectangle в wingdi.h
    #define NOUSER            // Избавляет от CloseWindow и ShowCursor в winuser.h
#endif

#include <enet/enet.h>

#if defined(_WIN32)
    // Если после этого Rectangle все еще конфликтует, можно сделать так:
    #undef Rectangle
    #undef CloseWindow
    #undef ShowCursor
    #undef LoadImage
    #undef DrawText
    #undef DrawTextEx
    #undef PlaySound
#endif

#include <raylib.h>
#include <raymath.h>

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

// Модули MipuWorld
#include "../engine/instance/Instance.hpp"
#include "../engine/instance/game/Game.hpp"
#include "../engine/instance/InstanceDeserialize.hpp"
#include "../engine/instance/InstanceFactory.hpp"
#include "../engine/instance/InstanceClasses.hpp"
#include "../engine/packets.hpp"

// Подмодуль
#include "renderall.hpp"

struct PacketData {
    uint8_t id;
    nlohmann::json data;
};

class Client {
    private:
        Instance* Root = nullptr;
        Instance* CameraInstance = nullptr;

        Camera3D RaylibCamera;

        ENetHost* client;

        ENetAddress address;
        ENetEvent event;
        ENetPeer *peer;

        std::queue<PacketData> packetsQueue;
        std::mutex queueMtx;

        void sendPacketToServer(ClientPacketType packetType, std::string data, bool reliable = true) {
            std::string message = std::string(1, packetType) + data;
            ENetPacket* packet = enet_packet_create(
                message.c_str(),
                message.size() + 1,
                reliable ? ENET_PACKET_FLAG_RELIABLE : 0
            );
            enet_peer_send(peer, 0, packet);
        }


        std::set<std::pair<Instance*, std::string>> dirtyProperties;
        void handleMyOwnInstanceServerMutation(Instance* i, std::string key, std::string whoami = "idk") {
            if (whoami == "sync") return;

            long long now = std::chrono::duration_cast<std::chrono::milliseconds>(
				std::chrono::system_clock::now().time_since_epoch()
			).count();
            long long delta = now - i->PropertiesData[key].lastChanged;


            if (delta < 100) { // Если долбят часто
                i->PropertiesData[key].isStreaming = true;
                
                // Добавляем в очередь на проверку "остывания"
                dirtyProperties.insert({i, key});
            }
            
            nlohmann::json j;
            j["InstanceID"] = i->InstanceID;
            j["Key"] = key;
            j["NewValue"] = property_to_json((*i)[key]);

            sendPacketToServer(
                ClientPacketType::REPLICATE_INSTANCE_MUTATION,
                j.dump(),
                i->PropertiesData[key].isStreaming
            );
        }

        void processCooldowns() {
            long long now = std::chrono::duration_cast<std::chrono::milliseconds>(
				std::chrono::system_clock::now().time_since_epoch()
			).count();
            auto it = dirtyProperties.begin();
    
            while (it != dirtyProperties.end()) {
                Instance* i = it->first;
                std::string key = it->second;
        
                long long delta = now - i->PropertiesData[key].lastChanged;
        
                if (delta > 200) { // Объект "остыл" (не менялся 200мс)
                    if (i->PropertiesData[key].isStreaming) {
                        // Шлем ФИНАЛЬНЫЙ Reliable пакет, чтобы зафиксировать состояние                        
                        i->PropertiesData[key].isStreaming = false;
                        handleMyOwnInstanceServerMutation(i, key);
                    }
                    it = dirtyProperties.erase(it); // Убираем из очереди на проверку
                } else {
                    ++it;
                }
            }
        }

        void clearDirtyRecursive(Instance* i) {
            if (!i) return;

            // Убираем все свойства этого конкретного объекта из очереди
            for (auto const& [key, p] : i->getPropertiesName()) {
                dirtyProperties.erase({i, key});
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
        /*void handlePacket(ENetEvent& e) {
            std::cout << "[Client] Received: " << (char*)e.packet->data << std::endl;

            uint8_t packetID = e.packet->data[0];
            std::string dataStr((char*)(e.packet->data + 1));

            std::lock_guard<std::mutex> lock(queueMtx);
            packetsQueue.push(PacketData{ packetID, nlohmann::json::parse(dataStr) });
        }*/
        void handlePacket(ENetEvent& e) {
            std::cout << "[Client] Received: " << (char*)e.packet->data << std::endl;

            uint8_t packetID = e.packet->data[0];
            std::string dataStr((char*)(e.packet->data + 1));
    
            // ПАРСИМ ТУТ (мьютекс еще свободен!)
            try {
                auto parsedData = nlohmann::json::parse(dataStr);
        
                // Только теперь блокируем, чтобы просто положить в очередь
                std::lock_guard<std::mutex> lock(queueMtx);
                packetsQueue.push(PacketData{ packetID, std::move(parsedData) });
            } catch(...) {}
        }

        void handleParsedPacket(PacketData& p) {
            uint8_t packetID = p.id;
            nlohmann::json j = p.data;

            if (packetID == ServerPacketType::WORLD_FULL_DATA) {
                std::cout << "[Client] Resolved packet. Is a WORLD_FULL_DATA :b" << std::endl;
                Root = dInstance(j);
            }
            if (packetID == ServerPacketType::INSTANCE_MUTATION) {
                std::cout << "[Client] Resolved packet. Is a INSTANCE_MUTATION :b" << std::endl;
                try {
                    Instance& i = Root->getInstanceByID(j["InstanceID"]);
                    PropertyValue dProperty = string_to_property(j["NewValue"]);
                    i.setProperty(j["Key"], dProperty, false, false, "sync");
                } catch (const std::exception& err) {
                    std::cerr << "[Client] Something happened when I tried to change property: " << err.what() << std::endl;
                };
            }
            if (packetID == ServerPacketType::BULK_INSTANCE_MUTATION) {
                std::cout << "[Cient] Resolved packet. Is a BULK_INSTANCE_MUTATION :b" << std::endl;
                for (const auto& d : j) {
                    try {
                        Instance& i = Root->getInstanceByID(d["InstanceID"]);
                        PropertyValue dProperty = string_to_property(d["NewValue"]);
                        i.setProperty(d["Key"], dProperty, false, true, "sync");
                    } catch (const std::exception& err) {
                        std::cerr << "[Client] Something happened when I tried to change property: " << err.what() << std::endl;
                    }
                }
            }
            if (packetID == ServerPacketType::INSTANCE_CHILD_MOVE) {
                std::cout << "[Client] Resolved packet. Is a INSTANCE_CHILD_MOVE :b" << std::endl;
                try {
                    Instance& i = Root->getInstanceByID(j["InstanceID"]);

                    if (j["State"] == "deleted") {
                        handleInstanceDelete(i);
                    }
                    if (j["State"] == "moved") {
                        try {
                            Instance& ni = Root->getInstanceByID(j["NewParentID"]);
                            ni.appendChild(i, false);
                        } catch (...) {
                            handleInstanceDelete(i);
                        }
                    }
                } catch (...) {};
            }
            if (packetID == ServerPacketType::INSTANCE_CREATE) {
                std::cout << "[Client] Resolved packet. Is a INSTANCE_CREATE :b" << std::endl;
                try {
                    Instance& parent = Root->getInstanceByID(j["ParentID"]);
                    Instance* ni = dInstance(j);
                    parent.appendChild(*ni, false);
                } catch(...) {};
            }
            if (packetID == ServerPacketType::INSTANCE_OWNER_CHANGE) {
                std::cout << "[Client] Resolved packet. Is a INSTANCE_OWNER_CHANGE :b" << std::endl;
                try {
                    Instance& i = Root->getInstanceByID(j["InstanceID"]);
                    if (j["OwnerID"] == nullptr) {
                        i.setNewOwner(nullptr, false);
                    }
                    try {
                        Instance& o = Root->getInstanceByID(j["OwnerID"]);
                        i.setNewOwner(&o, false);
                    } catch(...) {
                        i.setNewOwner(nullptr, false);
                    };
                } catch(...) {};
            }
        }

        void finalize_initialization() {
            Root->_onPropertyChanged.connect([this](Instance* i, std::string key, std::string whoami) {
                handleMyOwnInstanceServerMutation(i, key);
            });
        }
    public:
        bool disconnected = false;
        Client(const char* hostname, int port) {
            loadInstanceClasses();
            if (enet_initialize() != 0) {
                std::cout << "[Client] An error occurred while initializing ENet :<" << std::endl;
                disconnected = true;
            }

            client = enet_host_create(NULL, 1, 2, 0, 0);

            enet_address_set_host(&address, hostname);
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


            RaylibCamera.position = { 10.0f, 10.0f, 10.0f }; // Позиция камеры в пространстве
            RaylibCamera.target = { 0.0f, 0.0f, 0.0f };      // Точка, на которую смотрит камера
            RaylibCamera.up = { 0.0f, 1.0f, 0.0f };          // Направление "вверх" (ось Y)
            RaylibCamera.fovy = 45.0f;
            RaylibCamera.projection = CAMERA_PERSPECTIVE; 

            this->CameraInstance = InstanceFactory::getInstance().create("PlayerCamera");
            this->CameraInstance->onPropertyChanged.connect([this](std::string key, std::string whoami) {
                if (key == "CFrame") {
                    RaylibCamera.position = {
                        std::get<CFrame>((*CameraInstance)["CFrame"]).position.x,
                        std::get<CFrame>((*CameraInstance)["CFrame"]).position.y,
                        std::get<CFrame>((*CameraInstance)["CFrame"]).position.z
                    };
                    Vec3 fVector = std::get<CFrame>((*CameraInstance)["CFrame"]).position.getForwardVector(std::get<CFrame>((*CameraInstance)["CFrame"]).rotation);
                    RaylibCamera.target = {
                        fVector.x, 
                        fVector.y,
                        fVector.z
                    };
                }
            });
            this->CameraInstance->setProperty("CFrame", CFrame{0, 10, 0, 0, 0, 0});
        }

        void runENetEvent() {
            while (!WindowShouldClose() && !disconnected) {
                while (enet_host_service(client, &event, 0) > 0) {
                    switch (event.type) {
                        case ENET_EVENT_TYPE_RECEIVE:
                            handlePacket(event);
                            enet_packet_destroy(event.packet);
                            break;
                        case ENET_EVENT_TYPE_DISCONNECT:
                            disconnected = true;
                            break;
                        default:
                            break;
                    }
                }
                //std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
        }

        void run() {
            const int screenWidth = 800;
            const int screenHeight = 450;

            int t = 0;

            SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
            InitWindow(screenWidth, screenHeight, "MipuWorld");

            SetTargetFPS(60);

            Mesh cubeMesh = GenMeshCube(1.0f, 1.0f, 1.0f);
            Material cubeMat = LoadMaterialDefault();


            auto lastTime = std::chrono::high_resolution_clock::now();
            const float targetFrameTime = 1.0f / 60.0f;

            // Запускаем ENet прослушивание отдельно
            std::thread nth(&Client::runENetEvent, this);
            while (!WindowShouldClose() && !disconnected) {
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
                    handleParsedPacket(localQueue.front());
                    localQueue.pop();
                }
                

                // 2. Тут будет Raylib (WindowShouldClose и т.д.)
                if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) { // Включаем обзор только при зажатой ПКМ
                    UpdateCamera(&RaylibCamera, CAMERA_FREE); 
                }

                BeginDrawing();

                    ClearBackground(RAYWHITE);
                    
                    //DrawText("test", 260, 400, 20, RAYWHITE);

                    if (this->Root) {
                        BeginMode3D(RaylibCamera);

                            drawRoot(*(this->Root), cubeMesh, cubeMat);

                        EndMode3D();
                    } else {
                        DrawText("Loading the root...", 260, 400, 20, BLACK);
                    }
                    DrawFPS(10, 10);

                EndDrawing();
                
                if (t % 60 == 0) {
                    this->processCooldowns();
                }
                if (this->Root) {
                    this->Root->update(dt);
                }
                t++;
            }
            if (nth.joinable()) nth.join();

            
            CloseWindow();
            UnloadMesh(cubeMesh);
            UnloadMaterial(cubeMat);
            enet_peer_reset(this->peer);
            enet_host_destroy(this->client);
            enet_deinitialize();
        }
};