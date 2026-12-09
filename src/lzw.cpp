#include "lzw.hpp"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <utility>
#include <vector>

namespace lzw {
namespace {

constexpr char kMagic[4] = {'L', 'Z', 'W', '1'};
constexpr uint32_t kMaxDictSize = 65536;
constexpr std::size_t kHashTableSize = 131072; // 2^17 (fator de carga <= 0.5)

struct HashSlot {
    uint32_t key;
    uint16_t code;
    bool used;
};

uint32_t make_key(uint16_t parent, uint8_t byte) noexcept {
    return (static_cast<uint32_t>(parent) << 8U) | static_cast<uint32_t>(byte);
}

std::size_t hash_key(uint32_t key) noexcept {
    key ^= key >> 16U;
    key *= 0x45d9f3bU;
    key ^= key >> 16U;
    return static_cast<std::size_t>(key) & (kHashTableSize - 1);
}

int32_t find_code(const std::vector<HashSlot>& table, uint16_t parent, uint8_t byte) noexcept {
    const uint32_t key = make_key(parent, byte);
    std::size_t idx = hash_key(key);
    while (table[idx].used) {
        if (table[idx].key == key) {
            return static_cast<int32_t>(table[idx].code);
        }
        idx = (idx + 1) & (kHashTableSize - 1);
    }
    return -1;
}

void insert_code(std::vector<HashSlot>& table, uint16_t parent, uint8_t byte, uint16_t code) noexcept {
    const uint32_t key = make_key(parent, byte);
    std::size_t idx = hash_key(key);
    while (table[idx].used) {
        idx = (idx + 1) & (kHashTableSize - 1);
    }
    table[idx] = HashSlot{key, code, true};
}

void write_u16_le(std::string& out, uint16_t val) {
    out.push_back(static_cast<char>(val & 0xFFU));
    out.push_back(static_cast<char>((val >> 8U) & 0xFFU));
}

uint16_t read_u16_le(const char* ptr) noexcept {
    return static_cast<uint16_t>(
        static_cast<uint8_t>(ptr[0]) |
        (static_cast<uint16_t>(static_cast<uint8_t>(ptr[1])) << 8U)
    );
}

} // namespace

std::string compress(const std::string& input) {
    std::string output;
    output.append(kMagic, 4);
    if (input.empty()) {
        return output;
    }

    output.reserve(4 + input.size());
    std::vector<HashSlot> table(kHashTableSize, HashSlot{0, 0, false});
    uint32_t next_code = 256;

    uint16_t current_code = static_cast<uint8_t>(input[0]);

    for (std::size_t i = 1; i < input.size(); ++i) {
        const uint8_t next_byte = static_cast<uint8_t>(input[i]);
        const int32_t found = find_code(table, current_code, next_byte);

        if (found != -1) {
            current_code = static_cast<uint16_t>(found);
        } else {
            write_u16_le(output, current_code);

            if (next_code < kMaxDictSize) {
                insert_code(table, current_code, next_byte, static_cast<uint16_t>(next_code));
                ++next_code;
            }
            if (next_code == kMaxDictSize) {
                std::fill(table.begin(), table.end(), HashSlot{0, 0, false});
                next_code = 256;
            }

            current_code = next_byte;
        }
    }

    write_u16_le(output, current_code);
    return output;
}

std::string decompress(const std::string& input) {
    if (input.size() < 4 || std::memcmp(input.data(), kMagic, 4) != 0) {
        throw std::runtime_error("Cabecalho LZW invalido.");
    }

    if (input.size() == 4) {
        return {};
    }

    if ((input.size() - 4) % 2 != 0) {
        throw std::runtime_error("Fluxo LZW corrompido (tamanho impar).");
    }

    std::vector<std::pair<int32_t, uint8_t>> dict(kMaxDictSize);
    for (uint32_t i = 0; i < 256; ++i) {
        dict[i] = {-1, static_cast<uint8_t>(i)};
    }

    uint32_t next_code = 256;
    int32_t prev_code = -1;
    uint8_t prev_first_byte = 0;

    std::string output;
    output.reserve((input.size() - 4) * 2);
    std::vector<uint8_t> stack;
    stack.reserve(4096);

    for (std::size_t pos = 4; pos < input.size(); pos += 2) {
        const uint16_t code = read_u16_le(input.data() + pos);

        if (prev_code == -1) {
            if (code >= 256) {
                throw std::runtime_error("Primeiro codigo LZW invalido apos reset.");
            }
            const uint8_t b = static_cast<uint8_t>(code);
            output.push_back(static_cast<char>(b));
            prev_code = code;
            prev_first_byte = b;
            continue;
        }

        stack.clear();
        if (code < next_code) {
            int32_t curr = code;
            while (curr != -1) {
                stack.push_back(dict[curr].second);
                curr = dict[curr].first;
            }
        } else if (code == next_code) {
            stack.push_back(prev_first_byte);
            int32_t curr = prev_code;
            while (curr != -1) {
                stack.push_back(dict[curr].second);
                curr = dict[curr].first;
            }
        } else {
            throw std::runtime_error("Codigo LZW fora do dicionario.");
        }

        const uint8_t first_byte = stack.back();
        for (auto it = stack.rbegin(); it != stack.rend(); ++it) {
            output.push_back(static_cast<char>(*it));
        }

        if (next_code < kMaxDictSize) {
            dict[next_code] = {prev_code, first_byte};
            ++next_code;
        }

        if (next_code == kMaxDictSize) {
            next_code = 256;
            prev_code = -1;
        } else {
            prev_code = code;
            prev_first_byte = first_byte;
        }
    }

    return output;
}

} // namespace lzw
