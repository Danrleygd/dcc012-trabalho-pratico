#include "dataset.hpp"

namespace dataset {

bool ensure_preprocessed(const std::string& /*data_dir*/) {
    // TODO: Verificar existência dos arquivos binários; se ausentes, ler medquad.csv e gerar binários.
    return true;
}

std::vector<Record> load_random_records(const std::string& /*data_dir*/, std::size_t /*n*/) {
    // TODO: Selecionar N registros aleatórios do dataset pré-processado.
    return {};
}

std::string concatenate_records(const std::vector<Record>& records) {
    std::string result;
    for (const auto& rec : records) {
        result += rec.question_type;
        result += '\n';
        result += rec.question;
        result += '\n';
        result += rec.answer;
        result += '\n';
    }
    return result;
}

} // namespace dataset
