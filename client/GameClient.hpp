#pragma once

// Всё клиентское ядро я вынес отдельно, т.к. по сути здесь всё самое важное, что дает понятие "Клиент" даже без графики

// ENet
#include <enet/enet.h>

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
#include <atomic>

// Модули MipuWorld
#include "../engine/instance/Instance.hpp"
#include "../engine/instance/game/Game.hpp"
#include "../engine/instance/game/UserInputService.hpp"
#include "../engine/instance/client/ClientOutputOptions.hpp"
#include "../engine/instance/game/PlayerCamera.hpp"
#include "../engine/instance/part/BasePart.hpp"
#include "../engine/instance/model/Model.hpp"
#include "../engine/instance/InstanceDeserialize.hpp"
#include "../engine/instance/InstanceFactory.hpp"
#include "../engine/instance/InstanceClasses.hpp"
#include "../engine/packets.hpp"
#include "../engine/binarypackets.hpp"

#include "../engine/assetmanager/finalize.hpp"

// Модуль с физическим движком
#include "../engine/physics/jsetup.hpp"

#include "idk/ClientMeshImport.hpp"
#include "idk/ClientImageImport.hpp"
#include "rui/RmlTextureDefferedLoader.hpp"

SideInfo inf{
    0, 0
};

class GameClient {
    private:
        ENetHost* client;

        ENetAddress address;
        ENetEvent event;
        ENetPeer *peer;

        std::queue<PacketData> packetsQueue;
        std::mutex queueMtx;

        std::thread nth;
        
        std::chrono::high_resolution_clock::time_point lastTime = std::chrono::high_resolution_clock::now();


        void sendPacketToServer(ClientPacketType packetType, const std::vector<uint8_t>& data, bool reliable = true) {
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

        void handleMyOwnInstanceServerMutation(Instance* i, PropertyID key, const std::string& whoami = "idk") {
            // Проблема:
            // Клиент не верит серверу в синхронизации, даже если обновление произошло
            // по условным причинам(перемещён скриптом)

            // Возможное исправление:
            // переход из whoami на нумерацию 
            // и тогда нумерацию причины мутации можно отправлять байтом по сети, заместо нескольких для строк
            // но тогда есть другая проблема
            // клиент не поймёт, что обновление произошло сервером
            // Только если жестоко не заставить его думать, что это не InstanceMutationReason::Sync, а
            // InstanceMutationReason::Scripted

            // Игнорирование:
            // 1. Если это локальный объект
            // 2. Если это не мой объект
            // 3. Если обновление прислано сервером(чтобы не заставлять клиент отправлять его же мутацию)
            bool isUpdatedByServerOrIsMine = whoami == "sync" || i->local;
            bool isNotOwned = i->OwnerID != inf.PlayerID;
            if (isUpdatedByServerOrIsMine || isNotOwned) return;

            // Если свойство не может синхронизироваться от игрока
            auto& pdata = i->getPropertyData(key);
            if (!pdata.ownableByPlayer) return;

            long long now = std::chrono::duration_cast<std::chrono::milliseconds>(
				std::chrono::system_clock::now().time_since_epoch()
			).count();
            long long delta = now - pdata.lastChanged;


            if (delta < 100 && !pdata.cannotBeDirty) { // Если долбят часто
                pdata.isStreaming = true;
                pdata.isStramingEarlyWent = false;
                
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

            std::vector<std::pair<Instance*, PropertyID>> processed;

            for (auto const& pair : targetCollection) {
                Instance* i = pair.first;
                PropertyID key = pair.second;

                auto& propdata = i->getPropertyData(key);

                if (!clearly) {
                    // Если свойство не транслируется или уже улетело ненадежным пакетом

                    if (!((!propdata.isStramingEarlyWent) && propdata.isStreaming)) {
                        continue;
                    }
                    propdata.isStramingEarlyWent = true;
                }


                // Записываем данные в буфер пакета
                b.write(i->InstanceID); // uint64_t
                b.write((uint8_t)key);
                BinaryPropertyWR::writeProperty(b, i, propdata);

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

                
                auto& pdata = i->getPropertyData(key);
        
                long long delta = now - pdata.lastChanged;
        
                if (delta > 200) { // Объект "остыл" (не менялся 200мс)
                    if (pdata.isStreaming) {
                        // Шлем ФИНАЛЬНЫЙ Reliable пакет, чтобы зафиксировать состояние                        
                        pdata.isStreaming = false;
                        //handleMyOwnInstanceServerMutation(i, key);
                        reliableProperties.insert({i, key});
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
            for (auto const& [key, p] : i->getPropertiesData()) {
                dirtyProperties.erase({i, key});
                reliableProperties.erase({i, key});
            }

            // Идем глубже по дереву к детям
            for (Instance* child : i->children) {
                clearDirtyRecursive(child);
            }
        }


        void handleInstanceDelete(Instance* i) {
            clearDirtyRecursive(i);
            i->destroy();
        }

        void handlePacket(ENetEvent& e) {
            //std::cout << "[Client] Received: " << (char*)e.packet->data << std::endl;
            //std::cout << "[Client] Packet size: " << e.packet->dataLength << " bytes" << std::endl;

            uint8_t packetID = e.packet->data[0];
            try {
                std::vector<uint8_t> body(e.packet->data + 1, e.packet->data + e.packet->dataLength);

                std::lock_guard<std::mutex> lock(queueMtx);
                packetsQueue.push(PacketData{ packetID, std::move(body) });
            } catch(...) {}
        }

        void handleParsedPacket(PacketData& p) {
            uint8_t packetID = p.id;

            BinaryReader b(p.payload.data(), p.payload.size());


            if (packetID == ServerPacketType::WORLD_FULL_DATA) {
                Root = deserializeInstanceRecursive(b);

                finalize_initialization();
            }
            if (packetID == ServerPacketType::HEWWO_MY_CUTE_PLAYER) {
                // На конце сервера возвращается только строка
                inf.PlayerID = b.read<uint64_t>();

                try {
                    LocalPlayer = Root->findInstanceByID(inf.PlayerID);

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
                uint64_t instanceID = 0;
                PropertyID property = PropertyID::Name;

                Instance* i;

                while (!b.isEndedOrBroken()) {
                    try {
                        instanceID = b.read<uint64_t>();
                        i = Instance::findInstanceByID(instanceID);
                        if (!i) return;

                        property = (PropertyID)b.read<uint8_t>();
                        
                        auto& p = i->getPropertyData(property);
                                
                                
                                
                        bool canReplicate = true;
                        if (p.ownableByPlayer && i->OwnerID == inf.PlayerID) {
                            canReplicate = false;
                        }

                        /*std::cout
                            << "[Client] Property name: "
                            << magic_enum::enum_name(property)
                            << ". Known type: "
                            << magic_enum::enum_name(i->PropertiesData[property].type);*/

                        if (canReplicate) BinaryPropertyWR::readProperty(b, i, property, p);
                    } catch(const std::exception& err) {
                        std::cerr << "[Client] Oh!! I got a error during the instance mutation resolving: " << err.what() << std::endl;
                    }
                }
            }
            if (packetID == ServerPacketType::INSTANCE_CHILD_MOVE) {
                Instance* i = Instance::findInstanceByID(b.read<uint64_t>());
                uint8_t state = b.read<uint8_t>();
                
                if (state == 1) {
                    try {
                        Instance* ni = Instance::findInstanceByID(b.read<uint64_t>());
                        ni->appendChild(i, false);
                    } catch (...) {
                        handleInstanceDelete(i);
                    }
                } else if (state == 2) {
                    i->destroy();
                }
            }
            if (packetID == ServerPacketType::INSTANCE_CREATE) {
                Instance* i = Instance::findInstanceByID(b.read<uint64_t>());
                Instance* ni = deserializeInstanceRecursive(b);
                i->appendChild(ni, true);
            }
            if (packetID == ServerPacketType::INSTANCE_OWNER_CHANGE) {
                Instance* i = Instance::findInstanceByID(b.read<uint64_t>());

                uint64_t newOwner = b.read<uint64_t>();
                if (newOwner == 0) {
                    i->setNewOwner(nullptr, true);
                } else {
                    try {
                        Instance* o = Instance::findInstanceByID(newOwner);
                        i->setNewOwner(o, true);
                    } catch(...) {
                        i->setNewOwner(nullptr, true);
                    };
                }
            }
        }


        void InitialiseWorld(Instance* i) {
            Worlds[i] = setupMpJtWorld(i, LocalPlayer);

            i->onDestroy.connect([this,i] {
                mpJtWorld* w = Worlds[i];
                Worlds.erase(i);
                delete w;
            });
        }

        void finalize_initialization() {    
            Root->si = &inf;
                
            this->Root->appendChild(this->uis);
            this->Root->appendChild(this->CameraInstance);


            Root->_onPropertyChanged.connect([this](Instance* i, PropertyID key, std::string whoami) {
                handleMyOwnInstanceServerMutation(i, key);
            });


            // Установка корневого элемента для скриптового ядра
            LuaSol_setInstanceRoot(Root);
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
                    Player* player = static_cast<Player*>(LocalPlayer);

                    std::cout << "[Client] Wow. We got Character" << std::endl;
                    std::cout << "[Client] I am now physical " << std::to_string(player->character.InstanceID) << std::endl;
                    this->CameraInstance->setProperty(PropertyID::Mode, (int)PlayerCameraMode::Orbital);

                    this->CameraInstance->setProperty(PropertyID::PinnedTo, InstancePointer{player->character.InstanceID});
                }
            });
        }
    public:
        Instance* Root = nullptr;
        PlayerCamera* CameraInstance = nullptr;
        Instance* uis = nullptr;
        Instance* LocalPlayer = nullptr;
        Instance* OutputOptions = nullptr;

        int t = 0;

        
        std::unordered_map<Instance*, mpJtWorld*> Worlds;

        std::atomic<bool> disconnected{false};

        GameClient(std::optional<std::string> straddress = std::nullopt) {
            static bool once = true;
            if (once) {
                once = false;
        
                // Поддержка ассетов. СТРОГО ДО ПОЛНОЙ ИНИЦИАЛИЗАЦИИ КЛАССА
                MipuWorldAssetManager::finalize();
                mpJtWorldMdlImport::Init();

                // Связаны с графическим движком(надо отвязать функции в случае отказа)
                ClientMeshImport::Init();
                ClientImageImport::Init();
                RmlTextureDefferedLoader::Init();
            }

            loadInstanceClasses();

            if (enet_initialize() != 0) {
                std::cout << "[Client] An error occurred while initializing ENet :<" << std::endl;
                disconnected = true;
            }

            client = enet_host_create(NULL, 1, 2, 0, 0);

            const char* host = "127.0.0.1"; 
            int port = 2104;

            if(straddress.has_value()) {
                std::string val = straddress.value();
                if (!val.empty()) {
                    host = "";
                    std::stringstream ss(val);
	                std::string item;

	                while (std::getline(ss, item, ':')) {
		                if (host == "") {
                            host = item.c_str();
                        } else {
                            port = std::stoi(item);
                        }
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

            this->CameraInstance = dynamic_cast<PlayerCamera*>(InstanceFactory::getInstance().create(InstanceClassID::PlayerCamera));
            this->CameraInstance->setProperty(PropertyID::CFrame, CFrame{0, 2, 0, 0, 90, 0});
            this->CameraInstance->local = true;

            this->uis = InstanceFactory::getInstance().create(InstanceClassID::UserInputService);
            this->uis->local = true;
            this->uis->setProperty(PropertyID::Camera, InstancePointer{ this->CameraInstance->InstanceID });

            this->OutputOptions = InstanceFactory::getInstance().create(InstanceClassID::ClientOutputOptions);
            this->OutputOptions->local = true;
            this->OutputOptions->setProperty(PropertyID::Camera, InstancePointer{ this->CameraInstance->InstanceID });
            
            this->OutputOptions->onPropertyChanged.connect([this](const PropertyID& type, const std::string& whoami) {
                ClientOutputOptions* cuo = static_cast<ClientOutputOptions*>(this->OutputOptions);
                if (type == PropertyID::Camera) {
                    Instance* resolved = cuo->camera.resolve();
                    if (resolved) {
                        this->CameraInstance = static_cast<PlayerCamera*>(resolved);
                    }
                    else {
                        std::cout << "[System] Invalid camera. Dont applying changes. :<" << std::endl;
                    };
                }
            });

            // ВСЕ 3 ЛОКАЛЬНЫХ ЭЛЕМЕНТА ДОБАВЛЯЮТСЯ В handleParsedPacket
            //std::cout << "[Client] Ready to join :D" << std::endl;
            this->nth = std::thread(&GameClient::runENetEvent, this);
        }

        ~GameClient() {
            disconnect();
            if(nth.joinable()) nth.join();
            enet_host_destroy(this->client);
            enet_deinitialize();
        };

        void runENetEvent() {
            static constexpr int mt = 17; // Таймаут в случае простоя
            // 17 мс - примерно ожидаемое время между кадрами при 60фпс



            while (!disconnected) {
                if (enet_host_service(client, &event, mt) > 0) {
                    do {
                        switch (event.type) {
                            case ENET_EVENT_TYPE_RECEIVE:
                                handlePacket(event);
                                enet_packet_destroy(event.packet);
                                break;
                            case ENET_EVENT_TYPE_DISCONNECT:
                                std::cout << "[Client] ITS SO BAD!!! WE ARE DISCONNECTED "
                                          << "(Data: " << event.data << ")";
                                disconnected = true;
                                break;
                            default:
                                break;
                        }
                    } while (enet_host_service(client, &event, 0) > 0); 
                }
            }
        }

        void tick() {
            if (!disconnected) {
                auto currentTime = std::chrono::high_resolution_clock::now();
                float dt = std::chrono::duration<float>(currentTime - lastTime).count();
                lastTime = currentTime;

                std::queue<PacketData> localQueue;

                {
                    std::lock_guard<std::mutex> lock(queueMtx);
                    while (!packetsQueue.empty()) {
                        localQueue.push(std::move(packetsQueue.front()));
                        packetsQueue.pop();
                    }
                }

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
                MipuWorldAssetManager::tickGetted();


                float clampedDt = std::min(dt, 0.1f);
                for (auto const& [instance, world] : Worlds) {
                    world->mpSimulationAndUpdate(clampedDt);
                }

                if (t % 7200 == 0) {
                    Instance::ClearGarbage();
                    MipuWorldAssetManager::tickUnused();
                }

                if (t % 3600 == 0) {
                    this->processCooldowns();
                }
                if (t % 2 == 0) {
                    sendProperties(false);
                }
                sendProperties(true);
            }


            t++;
        }

        void delay() {
            static float framerate = 1.0f / 144.0f;
            auto currentTime = std::chrono::high_resolution_clock::now();
            
            auto workDoneTime = std::chrono::high_resolution_clock::now();
            float workDuration = std::chrono::duration<float>(workDoneTime - currentTime).count();

            if (workDuration < framerate) {
                auto sleepTime = std::chrono::microseconds(
                    (int)((framerate - workDuration) * 1000000)
                );
                std::this_thread::sleep_for(sleepTime);
            }
        }

        void disconnect() {
            if (this->peer && !disconnected) {
                enet_peer_disconnect(this->peer, 0);
                int attempts = 20;
                while (!disconnected && attempts > 0) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(50));
                    attempts--;
                }
            }
            disconnected = true;
        }
};