#ifndef DATASET_HPP
#define DATASET_HPP

#include <cstddef>
#include <string>
#include <vector>

namespace dataset {

struct Record {
    std::vector<std::string> fields;
};

// Verifica se o arquivo binário pré-processado existe; caso contrário, gera-o a partir do CSV.
bool ensure_preprocessed(const std::string& data_dir);

// Recupera N registros aleatórios do arquivo binário pré-processado.
std::vector<Record> load_random_records(const std::string& data_dir, std::size_t n);

// Concatena as representações textuais dos registros em uma única string.
std::string concatenate_records(const std::vector<Record>& records);

} // namespace dataset

#endif // DATASET_HPP
