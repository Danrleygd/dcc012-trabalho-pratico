#ifndef HUFFMAN_HPP
#define HUFFMAN_HPP

#include <cstdint>
#include <string>

namespace huffman {

struct Node {
    uint8_t byte;
    uint64_t freq;
    Node* left;
    Node* right;
};

std::string compress(const std::string& input);
std::string decompress(const std::string& input);

} // namespace huffman

#endif // HUFFMAN_HPP
