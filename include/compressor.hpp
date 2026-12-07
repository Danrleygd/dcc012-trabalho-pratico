#ifndef COMPRESSOR_HPP
#define COMPRESSOR_HPP

#include <string>

// Configura e consulta o diretório base informado via linha de comando
void set_data_directory(const std::string& dir);
const std::string& get_data_directory();

// Protótipos obrigatórios exigidos pelo enunciado (0 = Huffman, 1 = LZW)
std::string comprime(std::string str, int metodo);
std::string descomprime(std::string str, int metodo);
void comprime(int metodo);
void descomprime(int metodo);

#endif // COMPRESSOR_HPP
