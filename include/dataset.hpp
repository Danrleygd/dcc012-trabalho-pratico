#ifndef DATASET_HPP
#define DATASET_HPP

#include <cstddef>
#include <string>
#include <vector>

namespace dataset {

struct Record {
    std::string question_type;
    std::string question;
    std::string answer;
};

// Verifica se os arquivos binários pré-processados existem; caso contrário, gera-os a partir do CSV.
bool ensure_preprocessed(const std::string& data_dir);

// Recupera N registros aleatórios a partir dos arquivos na pasta especificada.
std::vector<Record> load_random_records(const std::string& data_dir, std::size_t n);

// Concatena as representações textuais dos registros em uma única string.
std::string concatenate_records(const std::vector<Record>& records);

} // namespace dataset

#endif // DATASET_HPP
