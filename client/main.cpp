#include <iostream>
#include <string>
#include <sstream>

#include "client.hpp"

int main(int argc, char* argv[]) {
    std::cout << "Hewwo!!! :3" << std::endl;

    std::string address = "";
    if (argc > 1) {
        address = argv[1];
        std::cout << "Your address is " << address << "?" << std::endl;
    } else {
        std::cout << std::endl << std::endl << "Oh my cutie, I'm need to know whose to connect. Input your server here" << std::endl << "(localhost:2104 , something.domain:2104 , 192.168.1.42:2104)" << std::endl << std::endl << "> ";
        std::cin >> address;
        if (address == "") address = "localhost:2103";
    }


    std::stringstream ss(address);
	std::string item;

    std::string host = "";
    int port = 2104;

	while (std::getline(ss, item, ':')) {
		if (host == "") {
            host = item;
        } else {
            port = std::stoi(item);
        }
	}

    std::cout << std::endl << "Ready to connecting with " << host << ":" << std::to_string(port) << " :>" << std::endl;

    const char* hostc = host.c_str();

    Client client = Client(hostc, port);
    client.run();

    return 0;
}