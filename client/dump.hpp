#include <string>
#include <sstream>
#include <iostream>
#include <fstream>
#include <filesystem>

#include "GameClient.hpp"

#include <nlohmann/json.hpp>

#include "../engine/instance/Instance.hpp"
#include "../engine/instance/InstanceDeserialize.hpp"
#include "../engine/utils/get_executable_path.hpp"



namespace fs = std::filesystem;

std::string makeDump(GameClient& client) {
    std::stringstream ss;

    ss << "MipuWorld dump (woaw)\n--------------------\n\n";

    ss << "Disconnected: " << std::to_string(client.disconnected) << "\n";

    if (client.LocalPlayer) {
        ss << "I am: " << std::to_string(client.LocalPlayer->InstanceID) << " (Player InstanceID)\n";
    } else {
        ss << "I don't know who I am :<\n";
    }
    
    if (client.Root) {
        std::cout << "[Client] Creating JSON..." << std::endl;
        nlohmann::json h = client.Root->toJSON(true);
        std::cout << "[Client] Dumping......" << std::endl;
        std::string du = h.dump(4, ' ', false, nlohmann::json::error_handler_t::replace);
        std::cout << "[Client] Great!..." << std::endl;
        ss << "\n\n\n\nRoot dump (JSON):\n\n" << du << "\n\n\n";
    } else {
        ss << "\n\n\nOh... I don't got any Root...\n\n\n";
    }

    ss << "By Mipu with love <3";

    return ss.str();
}

void createDumpFile(const std::string& data) {
    std::cout << "[Client] Creating dump...";

    fs::path p = get_executable_path();
    std::ofstream outFile(p / "dump.txt");

    if (outFile.is_open()) {
        outFile << data;
        std::cout << " done!!!!" << std::endl;
    } else {
        std::cout << " oh... cannot create file..." << std::endl;
    }

    outFile.close();
}