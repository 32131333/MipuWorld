#include <random>
#include <cstdint>


// Алгоритм: Xoshiro256
// Встроен в C++20

#include <random>
#include <cstdint>

class IDGenerator {
private:
    std::random_device rd;
    std::mt19937_64 gen;
    uint64_t author_mask;

public:   
    IDGenerator(bool is_client) {
        gen.seed(rd());
        // Если это клиент, ставим самый первый бит в 1
        author_mask = is_client ? (1ULL << 63) : 0ULL;
    }

    uint64_t generate_id() {
        uint64_t random_bits = gen() & ~(1ULL << 63);
        return author_mask | random_bits;
    }
};
