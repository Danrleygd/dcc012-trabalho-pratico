#ifndef HUFFMAN_HPP
#define HUFFMAN_HPP

#include <cstdint>
#include <memory>
#include <string>

namespace huffman {

struct Node {
    uint8_t byte;
    uint64_t freq;
    std::unique_ptr<Node> left;
    std::unique_ptr<Node> right;

    Node(uint8_t b, uint64_t f) : byte(b), freq(f), left(nullptr), right(nullptr) {}
    Node(uint64_t f, std::unique_ptr<Node> l, std::unique_ptr<Node> r)
        : byte(0), freq(f), left(std::move(l)), right(std::move(r)) {}

    bool is_leaf() const noexcept {
        return !left && !right;
    }
};

std::string compress(const std::string& input);
std::string decompress(const std::string& input);

} // namespace huffman

#endif // HUFFMAN_HPP
