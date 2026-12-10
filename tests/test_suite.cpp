#include "compressor.hpp"
#include "dataset.hpp"
#include "huffman.hpp"
#include "lzw.hpp"

#include <cassert>
#include <iostream>
#include <string>

namespace {

void test_roundtrip(const std::string& label, const std::string& input) {
    for (int method : {0, 1}) {
        const std::string comp = comprime(input, method);
        const std::string desc = descomprime(comp, method);
        assert(desc == input);
        std::cout << "PASS [" << label << "] method=" << method
                  << " | orig=" << input.size() << " B -> comp=" << comp.size() << " B\n";
    }
}

} // namespace

int main() {
    test_roundtrip("empty", "");
    test_roundtrip("single_char_1", "A");
    test_roundtrip("single_char_1000", std::string(1000, 'Z'));

    std::string all_bytes;
    for (int i = 0; i < 256; ++i) {
        all_bytes.push_back(static_cast<char>(i));
    }
    test_roundtrip("all_256_bytes", all_bytes);

    std::string large_text;
    large_text.reserve(500000);
    for (int i = 0; i < 20000; ++i) {
        large_text += "Question: What is treatment #" + std::to_string(i) +
                      "? Answer: Standard medical protocol applies for case " +
                      std::to_string(i % 97) + ".\n";
    }
    test_roundtrip("large_lzw_reset", large_text);

    std::cout << "ALL TESTS PASSED.\n";
    return 0;
}
