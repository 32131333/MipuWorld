#pragma once

#include <string>
#include <enet/enet.h>
#include <unordered_map>
#include <iostream>
#include <optional>
#include <vector>
#include <nlohmann/json.hpp>
#include <set>
#include <chrono>
#include <thread>
#include <stdexcept>
#include "magic_enum.hpp"

#include "../engine/packets.hpp"
#include "../engine/binarypackets.hpp"

#include "../engine/instance/Instance.hpp"
#include "../engine/instance/InstanceClasses.hpp"
#include "../engine/instance/InstanceDeserialize.hpp"
#include "../engine/instance/InstanceFactory.hpp"

#include "../engine/structures/coords.hpp"
#include "../engine/structures/color.hpp"

#include "../engine/physics/jsetup.hpp"

#include "../engine/assetmanager/finalize.hpp"


const int defaultPort = 2104; // Выбрана неспроста !!


SideInfo inf{
    1, 0
};
class GameServer {
    private:
        ENetAddress address;
        ENetHost* server;

        std::unordered_map<Instance*, mpJtWorld*> Worlds;

        std::unordered_map<ENetPeer*, Instance*> connectedPlayers;
        std::unordered_map<Instance*, ENetPeer*> connectedPlayersByInstance;

        std::set<std::pair<Instance*, PropertyID>> dirtyProperties;
        std::set<std::pair<Instance*, PropertyID>> reliableProperties;

        void loadDreamModel(std::string s) {
            //delete DreamModel;
            DreamModel = InstanceFromString(s);

            std::cout << "[Server] Loaded you'r dream!!!!!!!!" << std::endl;
            finalizeLoading();
        }

        void loadEmptyDreamModel() {
            //std::cout << "Starting initialization" << std::endl;
            //delete DreamModel;
            //std::cout << "Creating Game" << std::endl;
            DreamModel = InstanceFactory::getInstance().create("Game");

            //std::cout << "Creating Lighting" << std::endl;
            DreamModel->appendChild(InstanceFactory::getInstance().create("Lighting"));

            
            //std::cout << "Creating World" << std::endl;
            Instance* World = InstanceFactory::getInstance().create("World");
            //std::cout << "Creating Part" << std::endl;
            Instance* BasePlate = InstanceFactory::getInstance().create("Part");
            BasePlate->setProperty(PropertyID::CFrame, CFrame{{0, -30, 0}, {0,0,0}});
            BasePlate->setProperty(PropertyID::Size, Vec3{1024, 60, 1024});
            BasePlate->setProperty(PropertyID::Color, Color4{255, 255, 255, 255});
            BasePlate->setProperty(PropertyID::Anchored, true);
            World->appendChild(BasePlate);
            DreamModel->appendChild(World);


            Instance* p1 = InstanceFactory::getInstance().create("Part");
            p1->setProperty(PropertyID::CFrame, CFrame{0, 250, 110, {0, 0, 0}});
            p1->setProperty(PropertyID::Color, Color4{168, 166, 50});
            p1->setProperty(PropertyID::Size, Vec3{30, 30, 30});

            Instance* p2 = InstanceFactory::getInstance().create("Part");
            p2->setProperty(PropertyID::CFrame, CFrame{-20, 100, 120, {0, 0, 0}});
            p2->setProperty(PropertyID::Color, Color4{255, 0, 76});
            p2->setProperty(PropertyID::Size, Vec3{10, 10, 10});
            p2->setProperty(PropertyID::Shape, 2);
            
            Instance* p3 = InstanceFactory::getInstance().create("Part");
            p3->setProperty(PropertyID::CFrame, CFrame{10, 75, 105, {0, 0, 0}});
            p3->setProperty(PropertyID::Color, Color4{255, 0, 208});
            p3->setProperty(PropertyID::Size, Vec3{10, 10, 10});
            p3->setProperty(PropertyID::Shape, 1);

            Instance* p4 = InstanceFactory::getInstance().create("MeshPart");
            p4->setProperty(PropertyID::Asset, "asset://can.glb");
            p4->setProperty(PropertyID::CFrame, CFrame{10, 10, 10, {0, 0, 0}});
            p4->setProperty(PropertyID::Color, Color4{255, 0, 208});
            p4->setProperty(PropertyID::Size, Vec3{0.5, 0.5, 0.5});

            Instance* p5 = InstanceFactory::getInstance().create("MeshPart");
            p5->setProperty(PropertyID::Asset, "asset://test.glb");
            p5->setProperty(PropertyID::CFrame, CFrame{10, 10, 20, {0, 0, 0}});
            p5->setProperty(PropertyID::Color, Color4{255, 255, 255});
            p5->setProperty(PropertyID::Size, Vec3{20, 20, 20});
            //Instance* p4 = InstanceFactory::getInstance().create("Part");
            //p4->setProperty("CFrame", CFrame{10, 1000, 105, {0, 0, 0}});
            //p4->setProperty("Color", Color4{255, 0, 208});
            //p4->setProperty("Size", Vec3{100, 100, 100});
            //p4->setProperty("Mass", 10.0f);

            Instance* p6 = InstanceFactory::getInstance().create("Part");
            p6->setProperty(PropertyID::CFrame, CFrame{-100, 300, -100, {0, 120, 0}});
            p6->setProperty(PropertyID::Color, Color4{20, 20, 60});
            p6->setProperty(PropertyID::Size, Vec3{300, 20, 60});
            p6->setProperty(PropertyID::Shape, 4);


            World->appendChild(p1);
            World->appendChild(p2);
            World->appendChild(p3);
            World->appendChild(p4);
            World->appendChild(p5);
            World->appendChild(p6);
            //World->appendChild(*p4);


            std::cout << "[Server] Loaded empty dream" << std::endl;
            finalizeLoading();
        }

        void handleConnect(ENetPeer* peer) {
            std::cout << "[Server] Player connected :>" << std::endl;

            Instance* pl = InstanceFactory::getInstance().create("Player");
            pl->setProperty(PropertyID::Name, "CutePleyer"); // Я не знаю, как от него ожидать то, что он скинет

            Players->appendChild(pl);
            connectedPlayers[peer] = pl;
            connectedPlayersByInstance[pl] = peer;

            BinaryPacket DreamCopy;
            serializeInstanceRecursive(DreamModel, DreamCopy);
            sendPacketToPeer(peer, ServerPacketType::WORLD_FULL_DATA, DreamCopy.buffer);

            BinaryPacket b;
            b.write(pl->InstanceID);
            sendPacketToPeer(peer, ServerPacketType::HEWWO_MY_CUTE_PLAYER, b.buffer);
        }

        void handleReceive(ENetPeer* peer, ENetPacket* p) {
            /*
            
            КРИТИЧЕСКАЯ ПРОБЛЕМА:
            1. Segmentation Fault в неизвестном месте(лог показал на метод update, одна из названных который ведёт на эту функцицю)
            2. Клиент долбит обновлениями криво: очень частуется ошибка BinaryReader (Out of bounds read!)
            3. Клиент почему-то присылал обновления объектов, которые принадлежат серверу

            Я постараюсь устарнить эти проблемы в сетевом общении, но я не особо то и гарантирую, что выйдет

            udp: segfault никак не связан с handleReceive

            */

            Instance* playerObj;
            //if (connectedPlayers.count(peer)) playerObj = connectedPlayers[peer];
            auto it = connectedPlayers.find(peer);
            if (it != connectedPlayers.end()) {
                playerObj = it->second;
            } else {
                // Похоже, пакет каким-то образом мог прийти ещё после выхода игрока
                // (покидание игрока означает удаление инстанса)
                // Но я переведу получение на более эффективный способ

                // Но прочем игрока нету, поэтому обрабатывать его пакеты нету смысла
                return;
            }

            uint8_t packetID = p->data[0];
            BinaryReader b(p->data + 1, p->dataLength - 1);

            
            
            // ВЗЯТО С КЛИЕНТА
            if (packetID == ClientPacketType::REPLICATE_INSTANCE_MUTATION) {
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
                                
                                
                                
                        bool canReplicate = false;
                        if (p.ownableByPlayer && i->OwnerID == playerObj->InstanceID) {
                            canReplicate = true;
                        }

                        /*std::cout
                            << "[Client] Property name: "
                            << magic_enum::enum_name(property)
                            << ". Known type: "
                            << magic_enum::enum_name(i->PropertiesData[property].type);*/

                        if (canReplicate) BinaryPropertyWR::readProperty(b, i, property, p);
                    } catch(const std::exception& err) {
                        std::cerr << "[Server] Oh!! I got a error during the instance mutation resolving(client): " << err.what() << std::endl;
                    }
                }
            }
        }

        void handleDisconnect(ENetPeer* peer) {
            std::cout << "[Server] Player disconnected :<" << std::endl;
            if (connectedPlayers.count(peer)) {
                Instance* playerObj = connectedPlayers[peer];
                connectedPlayers.erase(peer);

                if (connectedPlayersByInstance.count(playerObj)) {
                    connectedPlayersByInstance.erase(playerObj);
                }

                playerObj->destroy();
            }
        }

        void sendPacketToPeer(ENetPeer* peer, ServerPacketType packet_type, const std::vector<uint8_t>& data, bool reliable = true) {
            std::vector<uint8_t> fullData;
            fullData.reserve(1 + data.size());
    
            fullData.push_back(static_cast<uint8_t>(packet_type));
            fullData.insert(fullData.end(), data.begin(), data.end());

            ENetPacket* pkt = enet_packet_create(
                fullData.data(), 
                fullData.size(),
                reliable ? ENET_PACKET_FLAG_RELIABLE : 0
            );
            enet_peer_send(peer, 0, pkt);
        }
        
        void broadcastPacket(ServerPacketType type, const std::vector<uint8_t>& data, bool reliable = true, ENetPeer* excludePeer = nullptr) {
            for (auto const& [peer, instance] : connectedPlayers) {
                if (peer != excludePeer) {
                    sendPacketToPeer(peer, type, data, reliable);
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

        void handleOnInstanceMove(Instance* i, InstanceMoveType state) {
            if (i->local) return;

            if (state == InstanceMoveType::Created) {
                return handleInstanceCreated(i);
            }

            BinaryPacket b;
            b.write(i->InstanceID);

            if (state == InstanceMoveType::Removed) b.write((uint8_t)1);
            if (state == InstanceMoveType::Moved) b.write((uint8_t)2);

            if (state != InstanceMoveType::Removed) b.write(i->ParentID);

            if (state == InstanceMoveType::Removed) {
                clearDirtyRecursive(i);
            }

            broadcastPacket(ServerPacketType::INSTANCE_CHILD_MOVE, b.buffer);
        }

        void handleInstanceCreated(Instance* i) {
            if (i->local) return;

            BinaryPacket b;
            b.write(i->ParentID);

            serializeInstanceRecursive(i, b);
    
            broadcastPacket(ServerPacketType::INSTANCE_CREATE, b.buffer);
        }


        void handleOnInstanceMutation(Instance* i, PropertyID key, std::string whoami = "idk") {
            if (i->local) return;

            auto& pdata = i->getPropertyData(key);

            long long now = std::chrono::duration_cast<std::chrono::milliseconds>(
				std::chrono::system_clock::now().time_since_epoch()
			).count();
            long long delta = now - pdata.lastChanged;

            ENetPeer *peerOwn = nullptr;
            if (i->Owner && connectedPlayersByInstance.count(i->Owner)) {
                peerOwn = connectedPlayersByInstance[i->Owner];
            }

            if (delta < 100 && !pdata.cannotBeDirty) { // Если долбят часто
                pdata.isStreaming = true;
                pdata.isStramingEarlyWent = false;
        
                // Добавляем в очередь на проверку "остывания"
                dirtyProperties.insert({i, key});
            } else {
                // Обычное редкое изменение
                reliableProperties.insert({i, key});
            }
        }
        
        void sendProperties(bool clearly = true) {
            //std::cout << "[Server] Ready to send properties..." << std::endl;

            auto& targetCollection = clearly ? reliableProperties : dirtyProperties;
            if (targetCollection.empty()) return;

            BinaryPacket b;
            int writes = 0;
            const int maxWrites = 100;

            
            // Временный вектор для элементов, которые мы успешно обработали и хотим удалить/пропустить
            std::vector<std::pair<Instance*, PropertyID>> processed;

            for (auto const& pair : targetCollection) {
                Instance* i = pair.first;
                PropertyID key = pair.second;  // uint8_t


                // Потенциальная проблема:
                // Во время удаления инстанса происходит Segmentation Fault. Только
                // если какие-нибудь свойства постоянно обновлялись(например, позиия CFrame)
                // Однако, я наконец-то нашёл софт для отслеживания SegFault
                // им стал... оператор индекса (operator[]) у хэш-мапа
                /*auto it = i->PropertiesData.find(key);
                if (it == i->PropertiesData.end()) {
                    // Аномальный случай
                    continue;
                }
                    
                
                PropertyData& propdata = it->second;*/

                auto& propdata = i->getPropertyData(key);

                if (!clearly) {
                    // Если свойство не транслируется или уже улетело ненадежным пакетом

                    if (!((!propdata.isStramingEarlyWent) && propdata.isStreaming)) {
                        continue;
                    }
                    propdata.isStramingEarlyWent = true;
                }

                // Записываем данные в буфер пакета
                b.write(i->InstanceID);
                b.write((uint8_t)key);
                BinaryPropertyWR::writeProperty(b, i, propdata); 



                processed.push_back(pair);
                writes++;

                // Если буфер заполнился, отправляем накопленную пачку
                if (writes >= maxWrites) {
                    broadcastPacket(INSTANCE_MUTATION, b.buffer, clearly);
                    b.buffer.clear();
                    writes = 0;
                }
            }

            // Отправляем оставшиеся в буфере свойства
            if (!b.buffer.empty()) {
                broadcastPacket(INSTANCE_MUTATION, b.buffer, clearly);
            }

            // Только ПОСЛЕ завершения итерации безопасно удаляем отправленные надежные свойства
            if (clearly) {
                for (auto const& pair : processed) {
                    targetCollection.erase(pair);
                }
            }
            
            //std::cout << "[Server] Successfull!!!" << std::endl;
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

                        reliableProperties.insert({i, key});

                        pdata.isStreaming = false;
                    }
                    it = dirtyProperties.erase(it); // Убираем из очереди на проверку
                } else {
                    ++it;
                }
            }
        }

        void handleOwnerChange(Instance* instance, std::optional<Instance*> newOwner = std::nullopt) {
            if (instance->local) return;

            /*nlohmann::json j;
            j["InstanceID"] = instance->InstanceID;
            j["NewOwnerID"] = newOwner.has_value() ? newOwner.value()->InstanceID : nullptr;

            broadcastPacket(INSTANCE_OWNER_CHANGE, j.dump(), true);*/
            BinaryPacket b;
            b.write(instance->InstanceID);
            b.write(newOwner.has_value() ? newOwner.value()->InstanceID : (uint64_t)0);
            broadcastPacket(INSTANCE_OWNER_CHANGE, b.buffer, true);
        }

        void InitialiseWorld(Instance* i) {
            Worlds[i] = setupMpJtWorld(i);
            i->onDestroy.connect([this,i] {
                mpJtWorld* w = Worlds[i];
                Worlds.erase(i);
                delete w;
            });
        }
        
        void finalizeLoading() {
            std::cout << "[Server] Finalizing Dream OvO" << std::endl;
            DreamModel->si = &inf;

            // Надо напомнить себе отключить, если она нерабочае
            LuaSol_setInstanceRoot(DreamModel);

            DreamModel->appendChild(InstanceFactory::getInstance().create("CharacterManagerService"));

            // Изменение чего-то там и все-такое ляляля
            Players = InstanceFactory::getInstance().create("Players");
            DreamModel->appendChild(Players);

            //std::cout << "[Server] Creating Asset Manager" << std::endl;
            //asstsMngr = InstanceFactory::getInstance().create("AssetManager");
            //std::cout << "[Server] Appending Asset Manager" << std::endl;
            // asstsMngr по-умолчаниб local
            //DreamModel->appendChild(*asstsMngr);
            //std::cout << "[Server] Done! 0w0" << std::endl;

            DreamModel->_onChildMoved.connect([this](Instance* i, InstanceMoveType state) {
                this->handleOnInstanceMove(i, state);
            });
            DreamModel->_onPropertyChanged.connect([this](Instance* i, PropertyID key, std::string whoami) {
                this->handleOnInstanceMutation(i, key, whoami);
            });
            DreamModel->_onOwnerChanged.connect([this](Instance* i, std::optional<Instance*> o = std::nullopt) {
                this->handleOwnerChange(i, o);
            });

            std::cout << "[Server] Initializing World >w<" << std::endl;
            for (Instance* i : DreamModel->children) {
                if (i->isA("World")) {
                    InitialiseWorld(i);
                }
            }

            std::cout << "[Server] Your Dream is ready :>" << std::endl;
        }

        bool running = false;
        int ms = 0;
    public:
        Instance* DreamModel;
        Instance* Players;

        //Instance* asstsMngr = nullptr;

        GameServer(std::optional<int> port = std::nullopt, std::optional<std::string> Dream = std::nullopt) {
            static bool once = true;
            if (once) {
                once = false;
                
                MipuWorldAssetManager::finalize();
                mpJtWorldMdlImport::Init();
            }


            std::cout << "[Server] Hewwooooo!! OwO" << std::endl;

            loadInstanceClasses(); // На всякий случай
            if (enet_initialize() != 0) throw std::runtime_error("ENet init failed");

            std::cout << "[Server] Successfully initalized ENet :D" << std::endl;

            address.host = ENET_HOST_ANY;
            address.port = port.value_or(defaultPort);

            std::cout << "[Server] Listening *:" << std::to_string(address.port) << ", if anything UwU" << std::endl;

            server = enet_host_create(&address, 32, 2, 256000 / 8, 0);
            if (!server) throw std::runtime_error("Could not create ENet host");

            bool isModelInitialized = false;
            if (Dream.has_value()) {
                try {
                    loadDreamModel(Dream.value());
                    isModelInitialized = true;
                } catch (...) {
                    std::cout << "[Server] Something happened while tried to load your Dream :<" << std::endl;
                }
            }
            if (!isModelInitialized) { loadEmptyDreamModel(); }
        }

        ~GameServer() {
            delete DreamModel;
            enet_host_destroy(server);
            enet_deinitialize();
        }

        void update(int timeoutMs) {
            ENetEvent event;
            auto startTime = std::chrono::high_resolution_clock::now();
            
            while (enet_host_service(server, &event, timeoutMs) > 0) {
                switch (event.type) {
                    case ENET_EVENT_TYPE_CONNECT:
                        handleConnect(event.peer);
                        break;
                    case ENET_EVENT_TYPE_RECEIVE:
                        try {
                            handleReceive(event.peer, event.packet);
                        } catch(const std::exception& err) {
                            uint8_t packetId = (event.packet && event.packet->dataLength > 0) 
                                ? event.packet->data[0] 
                                : 0;

                            auto packetName = magic_enum::enum_name((ServerPacketType)packetId);
        
                            std::cerr << "[Server] Cannot resolve the " 
                              << (!packetName.empty() ? packetName : "UNKNOWN")
                              << " packet. Error: " << (err.what() ? err.what() : "No message") 
                              << std::endl;
                        }
                        enet_packet_destroy(event.packet);
                        break;
                    case ENET_EVENT_TYPE_DISCONNECT:
                        handleDisconnect(event.peer);
                        break;
                }

                /*packetsProcessed++;
                if (packetsProcessed >= MAX_PACKETS_PER_TICK) break;*/
                auto currentTime = std::chrono::high_resolution_clock::now();
                float elapsed = std::chrono::duration<float>(currentTime - startTime).count();
                if (elapsed > 0.008f) break;
            }
        }

        void run() {
            this->running = true;
            std::cout << "[Server] Listening!!!!" << std::endl;

            auto lastTime = std::chrono::high_resolution_clock::now();
            const float targetFrameTime = 1.0f / 60.0f;

            while (this->running) {
                auto currentTime = std::chrono::high_resolution_clock::now();
                float dt = std::chrono::duration<float>(currentTime - lastTime).count();
                lastTime = currentTime;

                this->update(0);

                float clampedDt = std::min(dt, 0.1f);
                for (auto const& [instance, world] : Worlds) {
                    world->mpSimulationAndUpdate(clampedDt);
                }

                MipuWorldAssetManager::tickGetted();
                if (ms % 7200 == 0) {
                    Instance::ClearGarbage();
                    MipuWorldAssetManager::tickUnused();
                }

                if (ms % 60 == 0) {
                    this->processCooldowns();
                }

                this->sendProperties();
                if (ms % 2 == 0) {
                    this->sendProperties(false);
                    //this->sendDirtyProperties();
                }
                DreamModel->update(dt);
                ms++;

                auto workDoneTime = std::chrono::high_resolution_clock::now();
                float workDuration = std::chrono::duration<float>(workDoneTime - currentTime).count();

                if (workDuration < targetFrameTime) {
                    auto sleepTime = std::chrono::microseconds(
                        (int)((targetFrameTime - workDuration) * 1000000)
                    );
                    std::this_thread::sleep_for(sleepTime);
                }
            }
        }

        void shutdown() {
            std::cout << "[Server] Shutdown" << std::endl;
            this->running = false;
        }
};