#include "compressor.hpp"
#include "huffman.hpp"
#include "lzw.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {
std::string g_data_dir = ".";

std::string read_file_bytes(const std::string& path) {
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    if (!in) {
        throw std::runtime_error("Nao foi possivel abrir o arquivo para leitura: " + path);
    }
    const std::streamsize size = in.tellg();
    in.seekg(0, std::ios::beg);
    std::string buffer(static_cast<std::size_t>(size), '\0');
    if (size > 0 && !in.read(&buffer[0], size)) {
        throw std::runtime_error("Erro ao ler arquivo: " + path);
    }
    return buffer;
}

void write_file_bytes(const std::string& path, const std::string& data) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) {
        throw std::runtime_error("Nao foi possivel abrir o arquivo para escrita: " + path);
    }
    if (!data.empty()) {
        out.write(data.data(), static_cast<std::streamsize>(data.size()));
    }
}
} // namespace

void set_data_directory(const std::string& dir) {
    g_data_dir = dir;
}

const std::string& get_data_directory() {
    return g_data_dir;
}

std::string comprime(std::string str, int metodo) {
    if (metodo == 0) {
        return huffman::compress(str);
    }
    if (metodo == 1) {
        return lzw::compress(str);
    }
    throw std::invalid_argument("Metodo de compressao invalido (use 0 = Huffman, 1 = LZW).");
}

std::string descomprime(std::string str, int metodo) {
    if (metodo == 0) {
        return huffman::decompress(str);
    }
    if (metodo == 1) {
        return lzw::decompress(str);
    }
    throw std::invalid_argument("Metodo de descompressao invalido (use 0 = Huffman, 1 = LZW).");
}

void comprime(int metodo) {
    namespace fs = std::filesystem;
    const fs::path base(g_data_dir);
    fs::path input_path = base / "medquad.txt";
    if (!fs::exists(input_path)) {
        input_path = base / "medquad.csv";
    }

    const std::string raw = read_file_bytes(input_path.string());
    const std::string compressed = comprime(raw, metodo);
    const fs::path output_path = base / "medquadComp.bin";
    write_file_bytes(output_path.string(), compressed);
}

void descomprime(int metodo) {
    namespace fs = std::filesystem;
    const fs::path base(g_data_dir);
    const fs::path input_path = base / "medquadComp.bin";

    const std::string compressed = read_file_bytes(input_path.string());
    const std::string decompressed = descomprime(compressed, metodo);
    const fs::path output_path = base / "medquadDesc.txt";
    write_file_bytes(output_path.string(), decompressed);
}
