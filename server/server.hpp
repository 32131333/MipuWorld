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

#include "../engine/instance/assetmanager/assetmanager.hpp"

#include "../engine/structures/coords.hpp"
#include "../engine/structures/color.hpp"

#include "../engine/physics/jsetup.hpp"


const int defaultPort = 2104; // Выбрана неспроста !!


SideInfo inf{
    1, ""
};
class GameServer {
    private:
        ENetAddress address;
        ENetHost* server;
        Instance* DreamModel;
        Instance* Players;

        Instance* asstsMngr = nullptr;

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

            //std::cout << "Creating Lightning" << std::endl;
            DreamModel->appendChild(*(InstanceFactory::getInstance().create("Lightning")));

            
            //std::cout << "Creating World" << std::endl;
            Instance* World = InstanceFactory::getInstance().create("World");
            //std::cout << "Creating Part" << std::endl;
            Instance* BasePlate = InstanceFactory::getInstance().create("Part");
            BasePlate->setProperty("CFrame", CFrame{{0, -30, 0}, {0,0,0}});
            BasePlate->setProperty("Size", Vec3{1024, 60, 1024});
            BasePlate->setProperty("Color", Color4{237, 237, 237, 255});
            BasePlate->setProperty("Anchored", true);
            World->appendChild(*BasePlate);
            DreamModel->appendChild(*World);


            Instance* p1 = InstanceFactory::getInstance().create("Part");
            p1->setProperty("CFrame", CFrame{0, 250, 110, {0, 0, 0}});
            p1->setProperty("Color", Color4{168, 166, 50});
            p1->setProperty("Size", Vec3{30, 30, 30});

            Instance* p2 = InstanceFactory::getInstance().create("Part");
            p2->setProperty("CFrame", CFrame{-20, 100, 120, {0, 0, 0}});
            p2->setProperty("Color", Color4{255, 0, 76});
            p2->setProperty("Size", Vec3{10, 10, 10});
            p2->setProperty("Shape", 2);
            
            Instance* p3 = InstanceFactory::getInstance().create("Part");
            p3->setProperty("CFrame", CFrame{10, 75, 105, {0, 0, 0}});
            p3->setProperty("Color", Color4{255, 0, 208});
            p3->setProperty("Size", Vec3{10, 10, 10});
            p3->setProperty("Shape", 1);

            Instance* p4 = InstanceFactory::getInstance().create("MeshPart");
            p4->setProperty("Asset", "asset://can.glb");
            p4->setProperty("CFrame", CFrame{10, 10, 10, {0, 0, 0}});
            p4->setProperty("Color", Color4{255, 0, 208});
            p4->setProperty("Size", Vec3{0.5, 0.5, 0.5});

            Instance* p5 = InstanceFactory::getInstance().create("MeshPart");
            p5->setProperty("Asset", "asset://test.glb");
            p5->setProperty("CFrame", CFrame{10, 10, 20, {0, 0, 0}});
            p5->setProperty("Color", Color4{255, 255, 255});
            p5->setProperty("Size", Vec3{20, 20, 20});
            //Instance* p4 = InstanceFactory::getInstance().create("Part");
            //p4->setProperty("CFrame", CFrame{10, 1000, 105, {0, 0, 0}});
            //p4->setProperty("Color", Color4{255, 0, 208});
            //p4->setProperty("Size", Vec3{100, 100, 100});
            //p4->setProperty("Mass", 10.0f);

            Instance* p6 = InstanceFactory::getInstance().create("Part");
            p6->setProperty("CFrame", CFrame{-100, 300, -100, {0, 120, 0}});
            p6->setProperty("Color", Color4{20, 20, 60});
            p6->setProperty("Size", Vec3{300, 20, 60});
            p6->setProperty("Shape", 4);


            World->appendChild(*p1);
            World->appendChild(*p2);
            World->appendChild(*p3);
            World->appendChild(*p4);
            World->appendChild(*p5);
            World->appendChild(*p6);
            //World->appendChild(*p4);


            std::cout << "[Server] Loaded empty dream" << std::endl;
            finalizeLoading();
        }

        void handleConnect(ENetPeer* peer) {
            std::cout << "[Server] Player connected :>" << std::endl;

            Instance* pl = InstanceFactory::getInstance().create("Player");
            pl->setProperty("Name", "CutePleyer"); // Я не знаю, как от него ожидать то, что он скинет

            Players->appendChild(*pl);
            connectedPlayers[peer] = pl;
            connectedPlayersByInstance[pl] = peer;

            BinaryPacket DreamCopy;
            serializeInstanceRecursive(DreamModel, DreamCopy);
            sendPacketToPeer(peer, ServerPacketType::WORLD_FULL_DATA, DreamCopy.buffer);

            BinaryPacket b;
            b.writeString(pl->InstanceID);
            sendPacketToPeer(peer, ServerPacketType::HEWWO_MY_CUTE_PLAYER, b.buffer);

            /*std::string DreamCopy = DreamModel->toJSON().dump();
            sendPacketToPeer(peer, ServerPacketType::WORLD_FULL_DATA, DreamCopy);

            nlohmann::json d;
            d["ID"] = pl->InstanceID;
            sendPacketToPeer(peer, ServerPacketType::HEWWO_MY_CUTE_PLAYER, d.dump());*/
            //sendPacketToPeer(peer, ServerPacketType::HEWWO_MY_CUTE_PLAYER, std::string('{"ID": "')+pl->InstanceID+std::string('"}'));
        }
        void handleReceive(ENetPeer* peer, ENetPacket* p) {
            /*
            
            КРИТИЧЕСКАЯ ПРОБЛЕМА: ОБРАБОТКА ПАКЕТОВ ОЧЕНЬ МЕДЛЕННАЯ
            Я не могу никак исправить эту проблему
            Она настолько медленаня, что способна так долго затянуть ENet, что может
            просто взять и отключить всех клиентов

            При этом на стороне клиента этот фрагмент кода нормально обрабатывается

            */


            // Тут будет логика обработки команд от клиента (например, ввод игрока)
            
            //std::cout << "[Server] Received: " << (char*)p->data << std::endl;

            Instance* playerObj = nullptr;
            if (connectedPlayers.count(peer)) playerObj = connectedPlayers[peer];
            if (!playerObj) return;

            uint8_t packetID = p->data[0];
            BinaryReader b(p->data + 1, p->dataLength - 1);

            
            
            // ВЗЯТО С КЛИЕНТА
            if (packetID == ClientPacketType::REPLICATE_INSTANCE_MUTATION && playerObj != nullptr) {
                std::string instanceID = "";
                PropertyID property = PropertyID::Name;
                PropertyValue newValue = nullptr;

                Instance* i = nullptr;

                while (b.getOffset() < b.getSize()) {
                    try {
                        instanceID = b.readString();
                        i = &DreamModel->getInstanceByID(instanceID);

                        property = (PropertyID)b.read<uint8_t>();
                                
                        // Вот тут нам надо как-то узнать тип
                        // Ладно, тогда мы вручную достаем получаемый тип
                        if (i) {
                            StrictPropertyType p = i->PropertiesData[property].type;
                            //if (p == StrictPropertyType::String) std::cout << "[Client] Got a value" << std::endl;
                            newValue = readPropertyValue(b, p);
                        }
                                
                                
                                
                        bool canReplicate = false;
                        if (i->PropertiesData[property].ownableByPlayer && i->getOwner() == playerObj) {
                            canReplicate = true;
                        }

                        /*std::cout
                            << "[Client] Property name: "
                            << magic_enum::enum_name(property)
                            << ". Known type: "
                            << magic_enum::enum_name(i->PropertiesData[property].type);*/

                        //if (std::holds_alternative<std::string>(newValue)) std::cout << "[Client] Got a value" << std::endl;
                        if (canReplicate) i->setProperty(property, newValue, true, false, "sync");
                    } catch(const std::exception& err) {
                        std::cerr << "[Client] Oh!! I got a error during the instance mutation resolving: " << err.what() << std::endl;
                    }
                }
            }
            
            
            
            /*if (packetID == ClientPacketType::REPLICATE_INSTANCE_MUTATION && playerObj != nullptr) {
                std::string InstanceID = data["InstanceID"];
                PropertyID Key = data["Key"];
                PropertyValue newValue = string_to_property(data["NewValue"]);

                try {
                    Instance& i = DreamModel->getInstanceByID(InstanceID);

                    bool isReplicateable = i.PropertiesData[Key].ownableByPlayer;

                    if (i.getOwner() == playerObj && isReplicateable) {
                        i.setProperty(Key, newValue, true, false, "sync");
                    }
                } catch (...) {}
            }*/
        }

        void handleDisconnect(ENetPeer* peer) {
            std::cout << "[Server] Player disconnected :<" << std::endl;
            if (connectedPlayers.count(peer)) {
                Instance* playerObj = connectedPlayers[peer];
                connectedPlayers.erase(peer);

                if (connectedPlayersByInstance.count(playerObj)) {
                    connectedPlayersByInstance.erase(playerObj);
                }

                playerObj->destroy(true);
            }
        }

        /*void sendPacketToPeer(ENetPeer* peer, ServerPacketType packet_type, std::string data, bool reliable = true) {
            std::string d = std::string(1, packet_type) + data;

            ENetPacket* pkt = enet_packet_create(
                d.c_str(), d.size() + 1,
                reliable ? ENET_PACKET_FLAG_RELIABLE : 0);
            enet_peer_send(peer, 0, pkt);
        }*/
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
            for (auto const& [key, p] : i->getPropertiesName()) {
                dirtyProperties.erase({i, key});
                reliableProperties.erase({i, key});
            }

            // Идем глубже по дереву к детям
            for (Instance* child : i->children) {
                clearDirtyRecursive(child);
            }
        }

        void handleOnInstanceMove(Instance* i, std::string& state) {
            if (i->local) return;

            if (state == "created") {
                return handleInstanceCreated(i);
            }

            BinaryPacket b;
            b.writeString(i->InstanceID);

            if (state == "removed") b.write((uint8_t)1);
            if (state == "moved") b.write((uint8_t)2);

            if (state != "removed") b.writeString(i->ParentID);

            /*nlohmann::json j;
            j["InstanceID"] = i->InstanceID;
            j["NewParentID"] = state!="removed" ? i->ParentID : "";
            j["State"] = state;*/

            if (state == "removed") {
                /*for (auto const& [key, p] : i->getPropertiesName()) {
                    dirtyProperties.erase({i, key}); // С заявления документации, вроде ничем не скажется удаление несуществующего
                    // Но является ли {i, key} и {i, key} разными?
                }*/
                 // Вот тут магия: чистим объект и всех его потомков
                clearDirtyRecursive(i);
                i->destroy(true);
            }

            //broadcastPacket(ServerPacketType::INSTANCE_CHILD_MOVE, j.dump());
            broadcastPacket(ServerPacketType::INSTANCE_CHILD_MOVE, b.buffer);
        }

        void handleInstanceCreated(Instance* i) {
            if (i->local) return;

            /*std::string d = i->toJSON().dump();
            broadcastPacket(ServerPacketType::INSTANCE_CREATE, d);*/
            BinaryPacket b;
            b.writeString(i->ParentID);

            serializeInstanceRecursive(i, b);
    
            broadcastPacket(ServerPacketType::INSTANCE_CREATE, b.buffer);
        }

        /*void handleOnInstanceMutation(Instance* i, std::string key) {
            nlohmann::json j;
            j["InstanceID"] = i->InstanceID;
            j["Key"] = key;
            j["NewValue"] = property_to_json((*i)[key]);

            broadcastPacket(ServerPacketType::INSTANCE_MUTATION, j.dump(), i->isPropertyReliable(key));
        }*/

        void handleOnInstanceMutation(Instance* i, PropertyID key, std::string whoami = "idk") {
            if (i->local) return;

            /*nlohmann::json j;
            j["InstanceID"] = i->InstanceID;
            j["Key"] = key;
            j["NewValue"] = property_to_json((*i)[key]);
            j["whoami"] = whoami;*/

            long long now = std::chrono::duration_cast<std::chrono::milliseconds>(
				std::chrono::system_clock::now().time_since_epoch()
			).count();
            long long delta = now - i->PropertiesData[key].lastChanged;

            ENetPeer *peerOwn = nullptr;
            if (i->Owner && connectedPlayersByInstance.count(i->Owner)) {
                peerOwn = connectedPlayersByInstance[i->Owner];
            }

            if (delta < 100) { // Если долбят часто
                i->PropertiesData[key].isStreaming = true;
                i->PropertiesData[key].isStramingEarlyWent = false;
                //broadcastPacket(ServerPacketType::INSTANCE_MUTATION, j.dump(), false, peerOwn); // Unreliable
        
                // Добавляем в очередь на проверку "остывания"
                dirtyProperties.insert({i, key});
            } else {
                // Обычное редкое изменение
                //broadcastPacket(ServerPacketType::INSTANCE_MUTATION, j.dump(), true, peerOwn); // Reliable
                reliableProperties.insert({i, key});
            }
        }
        /*void handleOnPlayerInstanceMutationReplicate(ENetPeer *p, std::string InstanceID, PropertyID key, std::string newValue) {
            try {
                Instance& i = this->DreamModel->getInstanceByID(InstanceID);
                if (connectedPlayers.count(p)) {
                    Instance* Player = connectedPlayers[p];
                    if (i.Owner == Player && i.PropertiesData[key].ownableByPlayer) {
                        PropertyValue value = string_to_property(newValue);
                        i.setProperty(key, value, true, false, "sync"); // Интерполяция не так сильно нужна серверу
                    }
                }
            } catch(...) {};
        }*/

        /*void sendProperties(bool clearly = true) {
            BinaryPacket b;
            auto& targetCollection = clearly ? reliableProperties : dirtyProperties;
            auto it = targetCollection.begin();

            int writes = 0;
            const int maxWrites = 100;
            //b.write(ServerPacketType::INSTANCE_MUTATION); отведу отдельно
            while (it != targetCollection.end()) {
                Instance* i = it->first;
                PropertyID key = it->second;

                if (!clearly) {
                    if ((!i->PropertiesData[key].isStramingEarlyWent) && i->PropertiesData[key].isStreaming) {
                        it++;
                        continue;
                    }
                    i->PropertiesData[key].isStramingEarlyWent = true;
                }

                b.writeString(i->InstanceID);
                b.write((uint8_t)key);


                writePropertyValue(b, i->getCorrectlyProperty(key), i->PropertiesData[key].type);
                
                if (clearly) {
                    it = targetCollection.erase(it);
                } else {
                    it++;
                };
                writes++;
                if (writes > maxWrites) {
                    broadcastPacket(INSTANCE_MUTATION, b.buffer, clearly);
                    writes = 0;
                    b.buffer.clear();
                }
            }
            if (!b.buffer.empty()) {
                broadcastPacket(INSTANCE_MUTATION, b.buffer, clearly);
            }
        }*/

        // Gemini предложила мне свое исправление. Однако после шизы я ему не доверяю, пожтому на всякий закомментирую прошлый код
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
        }

        /*void sendDirtyProperties() {
            nlohmann::json result = nlohmann::json::array();
            auto it = dirtyProperties.begin();

            while (it != dirtyProperties.end()) {
                Instance* i = it->first;
                PropertyID key = it->second;

                if ((!i->PropertiesData[key].isStramingEarlyWent) && i->PropertiesData[key].isStreaming) {
                    nlohmann::json j;
                    j["InstanceID"] = i->InstanceID;
                    j["Key"] = key;
                    j["NewValue"] = property_to_json((*i)[key]);
                    result.push_back(j);
                    i->PropertiesData[key].isStramingEarlyWent = true;
                }

                ++it;

                if (result.size() > 50) {
                    // Слишком большой пакет
                    broadcastPacket(BULK_INSTANCE_MUTATION, result.dump(), false);
                    result.clear();
                }
            }
            if (!result.empty()) {
                broadcastPacket(BULK_INSTANCE_MUTATION, result.dump(), false);
            }
        }*/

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

                        
                        /*nlohmann::json j;
                        j["InstanceID"] = i->InstanceID;
                        j["Key"] = key;
                        j["NewValue"] = property_to_json((*i)[key]);
                        
                        broadcastPacket(INSTANCE_MUTATION, j.dump(), true);*/
                        //handleOnInstanceMutation(i, key);

                        reliableProperties.insert({i, key});

                        i->PropertiesData[key].isStreaming = false;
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
            b.writeString(instance->InstanceID);
            b.writeString(newOwner.has_value() ? newOwner.value()->InstanceID : "");
            broadcastPacket(INSTANCE_OWNER_CHANGE, b.buffer, true);
        }

        void InitialiseWorld(Instance* i) {
            Worlds[i] = setupMpJtWorld(i, asstsMngr);
            i->onDestroy.connect([this,i] {
                mpJtWorld* w = Worlds[i];
                Worlds.erase(i);
                delete w;
            });
        }
        
        void finalizeLoading() {
            std::cout << "[Server] Finalizing Dream OvO" << std::endl;
            DreamModel->si = &inf;

            DreamModel->appendChild(*InstanceFactory::getInstance().create("CharacterManagerService"));

            // Изменение чего-то там и все-такое ляляля
            Players = InstanceFactory::getInstance().create("Players");
            DreamModel->appendChild(*Players);

            std::cout << "[Server] Creating Asset Manager" << std::endl;
            asstsMngr = InstanceFactory::getInstance().create("AssetManager");
            std::cout << "[Server] Appending Asset Manager" << std::endl;
            // asstsMngr по-умолчаниб local
            DreamModel->appendChild(*asstsMngr);
            std::cout << "[Server] Done! 0w0" << std::endl;

            DreamModel->_onChildMoved.connect([this](Instance* i, std::string state) {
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

        GameServer(std::optional<int> port = std::nullopt, std::optional<std::string> Dream = std::nullopt) {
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
                            std::cerr
                                << "[Server] Cannot resolve the "
                                << magic_enum::enum_name((ServerPacketType)event.packet->data[0])
                                << " packet: " << err.what();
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