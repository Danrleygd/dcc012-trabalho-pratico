#ifndef LZW_HPP
#define LZW_HPP

#include <string>

namespace lzw {

std::string compress(const std::string& input);
std::string decompress(const std::string& input);

} // namespace lzw

#endif // LZW_HPP
