#include "huffman.hpp"

#include <array>
#include <cstring>
#include <queue>
#include <stdexcept>
#include <vector>

namespace huffman {
namespace {

constexpr char kMagic[4] = {'H', 'U', 'F', '1'};

class BitWriter {
public:
    void write_bit(uint8_t bit) {
        if (bit & 1U) {
            current_byte_ |= static_cast<uint8_t>(1U << (7 - bit_count_));
        }
        ++bit_count_;
        if (bit_count_ == 8) {
            buffer_.push_back(static_cast<char>(current_byte_));
            current_byte_ = 0;
            bit_count_ = 0;
        }
    }

    void write_byte(uint8_t byte) {
        for (int i = 7; i >= 0; --i) {
            write_bit(static_cast<uint8_t>((byte >> i) & 1U));
        }
    }

    void write_bits(const std::string& bits) {
        for (char c : bits) {
            write_bit(static_cast<uint8_t>(c == '1' ? 1 : 0));
        }
    }

    void flush() {
        if (bit_count_ > 0) {
            buffer_.push_back(static_cast<char>(current_byte_));
            current_byte_ = 0;
            bit_count_ = 0;
        }
    }

    std::string& data() noexcept {
        return buffer_;
    }

private:
    std::string buffer_;
    uint8_t current_byte_ = 0;
    int bit_count_ = 0;
};

class BitReader {
public:
    BitReader(const char* data, std::size_t size)
        : data_(data), size_(size), byte_pos_(0), bit_pos_(0) {}

    uint8_t read_bit() {
        if (byte_pos_ >= size_) {
            throw std::runtime_error("Fim inesperado do fluxo de bits Huffman.");
        }
        const uint8_t b = static_cast<uint8_t>(data_[byte_pos_]);
        const uint8_t bit = static_cast<uint8_t>((b >> (7 - bit_pos_)) & 1U);
        ++bit_pos_;
        if (bit_pos_ == 8) {
            bit_pos_ = 0;
            ++byte_pos_;
        }
        return bit;
    }

    uint8_t read_byte() {
        uint8_t result = 0;
        for (int i = 0; i < 8; ++i) {
            result = static_cast<uint8_t>((result << 1U) | read_bit());
        }
        return result;
    }

private:
    const char* data_;
    std::size_t size_;
    std::size_t byte_pos_;
    int bit_pos_;
};

struct RawNodeCompare {
    bool operator()(const Node* a, const Node* b) const noexcept {
        if (a->freq != b->freq) {
            return a->freq > b->freq;
        }
        return a->byte > b->byte;
    }
};

void build_codes(const Node* node, std::string& prefix, std::array<std::string, 256>& codes) {
    if (!node) {
        return;
    }
    if (node->is_leaf()) {
        codes[node->byte] = prefix.empty() ? "0" : prefix;
        return;
    }
    prefix.push_back('0');
    build_codes(node->left.get(), prefix, codes);
    prefix.pop_back();

    prefix.push_back('1');
    build_codes(node->right.get(), prefix, codes);
    prefix.pop_back();
}

void serialize_tree(const Node* node, BitWriter& writer) {
    if (node->is_leaf()) {
        writer.write_bit(1);
        writer.write_byte(node->byte);
        return;
    }
    writer.write_bit(0);
    serialize_tree(node->left.get(), writer);
    serialize_tree(node->right.get(), writer);
}

std::unique_ptr<Node> deserialize_tree(BitReader& reader) {
    const uint8_t flag = reader.read_bit();
    if (flag == 1) {
        const uint8_t byte = reader.read_byte();
        return std::make_unique<Node>(byte, 0);
    }
    auto left = deserialize_tree(reader);
    auto right = deserialize_tree(reader);
    return std::make_unique<Node>(0, std::move(left), std::move(right));
}

void write_u64_le(std::string& out, uint64_t val) {
    for (int i = 0; i < 8; ++i) {
        out.push_back(static_cast<char>((val >> (i * 8)) & 0xFFU));
    }
}

uint64_t read_u64_le(const char* ptr) {
    uint64_t val = 0;
    for (int i = 0; i < 8; ++i) {
        val |= (static_cast<uint64_t>(static_cast<uint8_t>(ptr[i])) << (i * 8));
    }
    return val;
}

} // namespace

std::string compress(const std::string& input) {
    std::string header;
    header.reserve(12);
    header.append(kMagic, 4);
    write_u64_le(header, static_cast<uint64_t>(input.size()));

    if (input.empty()) {
        return header;
    }

    std::array<uint64_t, 256> freqs{};
    for (unsigned char c : input) {
        ++freqs[c];
    }

    std::priority_queue<Node*, std::vector<Node*>, RawNodeCompare> pq;
    std::vector<std::unique_ptr<Node>> arena;
    arena.reserve(512);

    for (int b = 0; b < 256; ++b) {
        if (freqs[b] > 0) {
            auto node = std::make_unique<Node>(static_cast<uint8_t>(b), freqs[b]);
            pq.push(node.get());
            arena.push_back(std::move(node));
        }
    }

    while (pq.size() > 1) {
        Node* left_raw = pq.top();
        pq.pop();
        Node* right_raw = pq.top();
        pq.pop();

        // Transfere posse dos nós filhos para o novo nó pai
        std::unique_ptr<Node> left_ptr;
        std::unique_ptr<Node> right_ptr;
        for (auto& ptr : arena) {
            if (ptr.get() == left_raw) {
                left_ptr = std::move(ptr);
            } else if (ptr.get() == right_raw) {
                right_ptr = std::move(ptr);
            }
        }

        auto parent = std::make_unique<Node>(
            left_ptr->freq + right_ptr->freq,
            std::move(left_ptr),
            std::move(right_ptr)
        );
        pq.push(parent.get());
        arena.push_back(std::move(parent));
    }

    Node* root = pq.top();

    std::array<std::string, 256> codes;
    std::string prefix;
    build_codes(root, prefix, codes);

    BitWriter writer;
    serialize_tree(root, writer);

    if (!root->is_leaf()) {
        for (unsigned char c : input) {
            writer.write_bits(codes[c]);
        }
    }
    writer.flush();

    header.append(writer.data());
    return header;
}

std::string decompress(const std::string& input) {
    if (input.size() < 12 || std::memcmp(input.data(), kMagic, 4) != 0) {
        throw std::runtime_error("Cabecalho Huffman invalido.");
    }

    const uint64_t original_size = read_u64_le(input.data() + 4);
    if (original_size == 0) {
        return {};
    }

    BitReader reader(input.data() + 12, input.size() - 12);
    std::unique_ptr<Node> root = deserialize_tree(reader);

    if (root->is_leaf()) {
        return std::string(static_cast<std::size_t>(original_size), static_cast<char>(root->byte));
    }

    std::string output;
    output.reserve(static_cast<std::size_t>(original_size));

    for (uint64_t i = 0; i < original_size; ++i) {
        const Node* curr = root.get();
        while (!curr->is_leaf()) {
            const uint8_t bit = reader.read_bit();
            curr = (bit == 0) ? curr->left.get() : curr->right.get();
            if (!curr) {
                throw std::runtime_error("Arvore de Huffman corrompida durante descompressao.");
            }
        }
        output.push_back(static_cast<char>(curr->byte));
    }

    return output;
}

} // namespace huffman
