#include "analyzer.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>

namespace analyzer {

void run_benchmark(const std::string& data_dir, std::size_t n_records, int repetitions) {
    // TODO: Executar M >= 3 repetições para Huffman (0) e LZW (1) usando N registros aleatórios,
    // calcular taxas de compressão individuais e média final, e salvar em saida.txt.
    const std::filesystem::path out_path = std::filesystem::path(data_dir) / "saida.txt";
    std::ofstream out(out_path, std::ios::trunc);
    if (out) {
        out << "# Benchmark DCC012 (N=" << n_records << ", M=" << repetitions << ")\n";
        out << "# TODO: Registrar resultados individuais e media final.\n";
    }
    std::cout << "Benchmark placeholder salvo em: " << out_path << '\n';
}

} // namespace analyzer
