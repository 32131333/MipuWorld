#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include <variant>
#include <sstream>

#include <stdexcept>
#include <iostream>

// Возможно, я путаю байты(8 бит, или 255 чисел/uint8_t) с бинарными данными (нули и единицы)

struct BinaryOrText {
    uint8_t type = 1;
    std::variant<std::vector<uint8_t>, std::string> content = "";

    /*template<typename A>
    A& get() {
        return std::get<A>(content);
    }
    
    template<typename A>
    const A& get() const {
        return std::get<A>(content);
    }*/

    const std::string& getString() const {
        if (type == 1) {
            return std::get<std::string>(content);
        } else {
            std::cout << "[System] BinaryOrText: I am having a uint8_t buffer, but something trying get a string from me" << std::endl;

            // Я не могу вернуть пустой объект, поэтому мне придется вызвать ошибку
            throw std::out_of_range("binaryortext error");
        };
    }

    const std::vector<uint8_t>& getBinary() const {
        if (type == 0) {
            return std::get<std::vector<uint8_t>>(content);
        } else {
            std::cout << "[System] BinaryOrText: I am having a string, but something trying get a raw binary from me" << std::endl;
            
            // Я не могу вернуть пустой объект, поэтому мне придется вызвать ошибку
            throw std::out_of_range("binaryortext error");
        };
    }

    // Копии функций без константности

    std::string& getString() {
        if (type == 1) {
            return std::get<std::string>(content);
        } else {
            std::cout << "[System] BinaryOrText: I am having a uint8_t buffer, but something trying get a string from me" << std::endl;
            
            // Я не могу вернуть пустой объект, поэтому мне придется вызвать ошибку
            throw std::out_of_range("binaryortext error");
        };
    }

    std::vector<uint8_t>& getBinary() {
        if (type == 0) {
            return std::get<std::vector<uint8_t>>(content);
        } else {
            std::cout << "[System] BinaryOrText: I am having a string, but something trying get a raw binary from me" << std::endl;
            
            // Я не могу вернуть пустой объект, поэтому мне придется вызвать ошибку
            throw std::out_of_range("binaryortext error");
        };
    }


    std::string toString() const {
        std::stringstream ss;
        ss << "binaryortext:" << std::to_string(type) << ";";

        if (type == 1) {
            ss << getString();
        } else {
            static const char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
            const auto& bytes = getBinary();
        
            size_t val = 0;
            int valb = -6;
            for (uint8_t b : bytes) {
                val = (val << 8) + b;
                valb += 8;
                while (valb >= 0) {
                    ss << alphabet[(val >> valb) & 0x3F];
                    valb -= 6;
                }
            }
            if (valb > -6) {
                ss << alphabet[((val << (8 - (valb + 8))) >> 2) & 0x3F];
            }
            while (ss.str().size() % 4 != 0) { // выравнивание префикса не учитываем, считаем только base64 длину
                // Но чтобы не усложнять, проще дополнить паддингом именно часть base64:
            }
        
            std::string b64;
            int i = 0;
            int size = bytes.size();
            while (i < size) {
                uint32_t octet_a = bytes[i++];
                uint32_t octet_b = (i < size) ? bytes[i++] : 0;
                uint32_t octet_c = (i < size) ? bytes[i++] : 0;

                uint32_t triple = (octet_a << 16) + (octet_b << 8) + octet_c;

                b64 += alphabet[(triple >> 18) & 0x3F];
                b64 += alphabet[(triple >> 12) & 0x3F];
                b64 += (i > size + 1) ? '=' : alphabet[(triple >> 6) & 0x3F];
                b64 += (i > size) ? '=' : alphabet[triple & 0x3F];
            }
            ss << b64;
            return ss.str();
        }

        return ss.str();
    }

    static BinaryOrText fromString(const std::string& str) {
        const std::string prefix = "binaryortext:";
        size_t semiColonPos = str.find(';', prefix.size());

        std::string typeStr = str.substr(prefix.size(), semiColonPos - prefix.size());
        uint8_t type = static_cast<uint8_t>(std::stoi(typeStr));
        std::string payload = str.substr(semiColonPos + 1);

        BinaryOrText result;
        result.type = type;

        if (type == 1) {
            result.content = payload;
        } else {
            std::vector<uint8_t> bytes;
            if (payload.empty()) {
                result.content = bytes;
                return result;
            }

            // Декодер Base64
            std::vector<int> T(256, -1);
            const std::string alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
            for (int i = 0; i < 64; i++) T[alphabet[i]] = i;

            int val = 0, valb = -8;
            for (char c : payload) {
                if (c == '=') break; // Паддинг — прекращаем чтение значащих бит
                if (T[c] == -1) continue; // Игнорируем мусорные символы, если есть

                val = (val << 6) + T[c];
                valb += 6;
                if (valb >= 0) {
                    bytes.push_back(static_cast<uint8_t>((val >> valb) & 0xFF));
                    valb -= 8;
                }
            }
            result.content = bytes;
        }

        return result;
    }

    static BinaryOrText zero() {
        return {1, ""};
    }
};