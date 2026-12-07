#ifndef ANALYZER_HPP
#define ANALYZER_HPP

#include <cstddef>
#include <string>

namespace analyzer {

struct RunStats {
    int method;
    std::size_t original_bytes;
    std::size_t compressed_bytes;
    double compression_ratio;
    double elapsed_ms;
};

// Executa a sequência de compressões M >= 3 vezes e grava resultados + média em saida.txt.
void run_benchmark(const std::string& data_dir, std::size_t n_records, int repetitions = 3);

} // namespace analyzer

#endif // ANALYZER_HPP
