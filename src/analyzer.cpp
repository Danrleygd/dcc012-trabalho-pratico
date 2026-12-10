#include "analyzer.hpp"
#include "compressor.hpp"
#include "dataset.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace analyzer {
namespace {

RunStats measure_method(const std::string& input, int method) {
    using Clock = std::chrono::steady_clock;

    const auto start = Clock::now();
    const std::string compressed = comprime(input, method);
    const auto end = Clock::now();

    const std::string decompressed = descomprime(compressed, method);
    if (decompressed != input) {
        throw std::runtime_error("Falha de integridade na descompressao (metodo " +
                                 std::to_string(method) + ").");
    }

    const double elapsed_ms =
        std::chrono::duration<double, std::milli>(end - start).count();
    const double ratio = input.empty()
        ? 1.0
        : static_cast<double>(compressed.size()) / static_cast<double>(input.size());

    return RunStats{
        method,
        input.size(),
        compressed.size(),
        ratio,
        elapsed_ms
    };
}

} // namespace

void run_benchmark(const std::string& data_dir, std::size_t n_records, int repetitions) {
    if (repetitions < 3) {
        repetitions = 3;
    }

    std::vector<RunStats> huffman_runs;
    std::vector<RunStats> lzw_runs;
    huffman_runs.reserve(static_cast<std::size_t>(repetitions));
    lzw_runs.reserve(static_cast<std::size_t>(repetitions));

    for (int i = 0; i < repetitions; ++i) {
        const auto records = dataset::load_random_records(data_dir, n_records);
        const std::string payload = dataset::concatenate_records(records);

        huffman_runs.push_back(measure_method(payload, 0));
        lzw_runs.push_back(measure_method(payload, 1));
    }

    auto compute_avg_ratio = [](const std::vector<RunStats>& runs) -> double {
        double sum = 0.0;
        for (const auto& r : runs) {
            sum += r.compression_ratio;
        }
        return sum / static_cast<double>(runs.size());
    };

    auto compute_avg_time = [](const std::vector<RunStats>& runs) -> double {
        double sum = 0.0;
        for (const auto& r : runs) {
            sum += r.elapsed_ms;
        }
        return sum / static_cast<double>(runs.size());
    };

    const double huf_avg_ratio = compute_avg_ratio(huffman_runs);
    const double lzw_avg_ratio = compute_avg_ratio(lzw_runs);
    const double huf_avg_time = compute_avg_time(huffman_runs);
    const double lzw_avg_time = compute_avg_time(lzw_runs);

    const std::filesystem::path out_path = std::filesystem::path(data_dir) / "saida.txt";
    std::ofstream out(out_path, std::ios::trunc);
    if (!out) {
        throw std::runtime_error("Nao foi possivel abrir saida.txt para escrita: " + out_path.string());
    }

    auto write_report = [&](std::ostream& os) {
        os << std::fixed << std::setprecision(4);
        os << "============================================================\n";
        os << "DCC012 - Analise Comparativa de Metodos de Compressao\n";
        os << "Registros por execucao (N): " << n_records << "\n";
        os << "Numero de execucoes (M):    " << repetitions << "\n";
        os << "============================================================\n\n";

        os << "--- Resultados Individuais: Huffman (metodo 0) ---\n";
        for (int i = 0; i < repetitions; ++i) {
            const auto& r = huffman_runs[static_cast<std::size_t>(i)];
            os << "Execucao " << (i + 1)
               << " | Original: " << r.original_bytes << " B"
               << " | Comprimido: " << r.compressed_bytes << " B"
               << " | Taxa: " << r.compression_ratio
               << " (" << (1.0 - r.compression_ratio) * 100.0 << "% reducao)"
               << " | Tempo: " << r.elapsed_ms << " ms\n";
        }

        os << "\n--- Resultados Individuais: LZW (metodo 1) ---\n";
        for (int i = 0; i < repetitions; ++i) {
            const auto& r = lzw_runs[static_cast<std::size_t>(i)];
            os << "Execucao " << (i + 1)
               << " | Original: " << r.original_bytes << " B"
               << " | Comprimido: " << r.compressed_bytes << " B"
               << " | Taxa: " << r.compression_ratio
               << " (" << (1.0 - r.compression_ratio) * 100.0 << "% reducao)"
               << " | Tempo: " << r.elapsed_ms << " ms\n";
        }

        os << "\n--- Medias Finais (" << repetitions << " execucoes) ---\n";
        os << "Huffman | Taxa media: " << huf_avg_ratio
           << " (" << (1.0 - huf_avg_ratio) * 100.0 << "% reducao)"
           << " | Tempo medio: " << huf_avg_time << " ms\n";
        os << "LZW     | Taxa media: " << lzw_avg_ratio
           << " (" << (1.0 - lzw_avg_ratio) * 100.0 << "% reducao)"
           << " | Tempo medio: " << lzw_avg_time << " ms\n";
        os << "============================================================\n";
    };

    write_report(out);
    write_report(std::cout);
    std::cout << "Resultados salvos em: " << out_path << '\n';
}

} // namespace analyzer
