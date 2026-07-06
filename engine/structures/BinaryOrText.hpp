#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include <variant>
#include <sstream>

struct BinaryOrText {
    uint8_t type = 0;
    std::variant<std::vector<uint8_t>, std::string> content;

    template<typename A>
    A& get() {
        return std::get<A>(content);
    }
    
    template<typename A>
    const A& get() const {
        return std::get<A>(content);
    }

    std::string toString() const {
        static std::string alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

        std::stringstream ss;
        ss << "binaryortext:";
        ss << std::to_string(type) << ";";

        if (type == 1) {
            ss << get<std::string>();
        } else {
            const auto& bytes = get<std::vector<uint8_t>>();
            size_t i = 0;
            
            while (i < bytes.size()) {
                uint32_t octet_a = i < bytes.size() ? bytes[i++] : 0;
                uint32_t octet_b = i < bytes.size() ? bytes[i++] : 0;
                uint32_t octet_c = i < bytes.size() ? bytes[i++] : 0;

                uint32_t triple = (octet_a << 16) + (octet_b << 8) + octet_c;

                ss << alphabet[(triple >> 18) & 0x3F];
                ss << alphabet[(triple >> 12) & 0x3F];
                ss << alphabet[(triple >> 6) & 0x3F];
                ss << alphabet[triple & 0x3F];
            }

            std::string res = ss.str();
            size_t mod = bytes.size() % 3;
            if (mod == 1) {
                res[res.size() - 1] = '=';
                res[res.size() - 2] = '=';
            } else if (mod == 2) {
                res[res.size() - 1] = '=';
            }
            return res;
        }

        return ss.str();
    }

    static int getBase64CharIndex(char c) {
        if (c >= 'A' && c <= 'Z') return c - 'A';
        if (c >= 'a' && c <= 'z') return c - 'a' + 26;
        if (c >= '0' && c <= '9') return c - '0' + 52;
        if (c == '+') return 62;
        if (c == '/') return 63;
        if (c == '=') return -1;
        return 0;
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

            for (size_t i = 0; i < payload.size(); i += 4) {
                int idx0 = getBase64CharIndex(payload[i]);
                int idx1 = getBase64CharIndex(payload[i + 1]);
                int idx2 = getBase64CharIndex(payload[i + 2]);
                int idx3 = getBase64CharIndex(payload[i + 3]);

                uint32_t triple = (idx0 << 18) + (idx1 << 12) + 
                                  ((idx2 == -1 ? 0 : idx2) << 6) + 
                                  (idx3 == -1 ? 0 : idx3);

                bytes.push_back((triple >> 16) & 0xFF);
                if (payload[i + 2] != '=') {
                    bytes.push_back((triple >> 8) & 0xFF);
                }
                if (payload[i + 3] != '=') {
                    bytes.push_back(triple & 0xFF);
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