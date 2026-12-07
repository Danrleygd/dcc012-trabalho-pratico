#include "analyzer.hpp"
#include "compressor.hpp"
#include "dataset.hpp"

#include <cstddef>
#include <iostream>
#include <string>

namespace {

void print_usage(const char* prog_name) {
    std::cerr << "Uso: " << prog_name << " <diretorio_dados> [N_registros]\n";
}

void print_menu() {
    std::cout << "\n=== DCC012 - Trabalho Pratico (Compressao) ===\n"
              << "1. Testar compressao/descompressao de string (Huffman)\n"
              << "2. Testar compressao/descompressao de string (LZW)\n"
              << "3. Comprimir arquivo medquad (Huffman) -> medquadComp.bin\n"
              << "4. Descomprimir arquivo medquadComp.bin (Huffman) -> medquadDesc.txt\n"
              << "5. Comprimir arquivo medquad (LZW) -> medquadComp.bin\n"
              << "6. Descomprimir arquivo medquadComp.bin (LZW) -> medquadDesc.txt\n"
              << "7. Executar analise comparativa (M >= 3) -> saida.txt\n"
              << "0. Sair\n"
              << "Escolha uma opcao: ";
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }

    const std::string data_dir = argv[1];
    std::size_t n_records = 100;
    if (argc >= 3) {
        try {
            n_records = static_cast<std::size_t>(std::stoull(argv[2]));
        } catch (...) {
            std::cerr << "Valor de N invalido: " << argv[2] << '\n';
            return 1;
        }
    }

    set_data_directory(data_dir);
    dataset::ensure_preprocessed(data_dir);

    int option = -1;
    while (option != 0) {
        print_menu();
        if (!(std::cin >> option)) {
            break;
        }

        try {
            switch (option) {
                case 1:
                case 2: {
                    const int method = (option == 1) ? 0 : 1;
                    const auto records = dataset::load_random_records(data_dir, n_records);
                    const std::string text = dataset::concatenate_records(records);
                    const std::string comp = comprime(text, method);
                    const std::string desc = descomprime(comp, method);
                    std::cout << "Original: " << text.size() << " bytes | Comprimido: "
                              << comp.size() << " bytes | Integro: "
                              << (text == desc ? "SIM" : "NAO") << '\n';
                    break;
                }
                case 3:
                    comprime(0);
                    std::cout << "Arquivo comprimido com Huffman.\n";
                    break;
                case 4:
                    descomprime(0);
                    std::cout << "Arquivo descomprimido com Huffman.\n";
                    break;
                case 5:
                    comprime(1);
                    std::cout << "Arquivo comprimido com LZW.\n";
                    break;
                case 6:
                    descomprime(1);
                    std::cout << "Arquivo descomprimido com LZW.\n";
                    break;
                case 7:
                    analyzer::run_benchmark(data_dir, n_records, 3);
                    break;
                case 0:
                    std::cout << "Encerrando...\n";
                    break;
                default:
                    std::cout << "Opcao invalida.\n";
                    break;
            }
        } catch (const std::exception& ex) {
            std::cerr << "Erro: " << ex.what() << '\n';
        }
    }

    return 0;
}
