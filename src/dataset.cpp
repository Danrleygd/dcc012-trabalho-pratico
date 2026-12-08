#include "dataset.hpp"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <numeric>
#include <random>
#include <stdexcept>

namespace dataset {
namespace {

constexpr char kMagic[4] = {'M', 'Q', 'B', '1'};
constexpr const char* kBinFileName = "medquad_records.bin";

struct IndexEntry {
    uint64_t offset;
    uint32_t length;
};

template <typename T>
void write_pod(std::ofstream& out, const T& value) {
    out.write(reinterpret_cast<const char*>(&value), sizeof(T));
}

template <typename T>
bool read_pod(std::ifstream& in, T& value) {
    return static_cast<bool>(in.read(reinterpret_cast<char*>(&value), sizeof(T)));
}

std::string serialize_record(const Record& rec) {
    std::string buf;
    const uint32_t num_fields = static_cast<uint32_t>(rec.fields.size());
    buf.append(reinterpret_cast<const char*>(&num_fields), sizeof(num_fields));
    for (const auto& f : rec.fields) {
        const uint32_t len = static_cast<uint32_t>(f.size());
        buf.append(reinterpret_cast<const char*>(&len), sizeof(len));
        buf.append(f);
    }
    return buf;
}

Record deserialize_record(const std::string& buf) {
    Record rec;
    std::size_t pos = 0;
    if (buf.size() < sizeof(uint32_t)) {
        return rec;
    }
    uint32_t num_fields = 0;
    std::memcpy(&num_fields, buf.data() + pos, sizeof(num_fields));
    pos += sizeof(num_fields);

    rec.fields.reserve(num_fields);
    for (uint32_t i = 0; i < num_fields; ++i) {
        if (pos + sizeof(uint32_t) > buf.size()) {
            break;
        }
        uint32_t len = 0;
        std::memcpy(&len, buf.data() + pos, sizeof(len));
        pos += sizeof(len);
        if (pos + len > buf.size()) {
            break;
        }
        rec.fields.emplace_back(buf.data() + pos, len);
        pos += len;
    }
    return rec;
}

// Parser CSV compatível com RFC 4180 (suporta aspas, aspas escapadas "" e quebras de linha internas).
std::vector<Record> parse_csv(const std::string& csv_path) {
    std::ifstream in(csv_path, std::ios::binary);
    if (!in) {
        throw std::runtime_error("Nao foi possivel abrir o dataset CSV: " + csv_path);
    }

    std::vector<Record> records;
    Record current_record;
    std::string current_field;
    bool in_quotes = false;
    bool is_header = true;

    char ch = '\0';
    while (in.get(ch)) {
        if (in_quotes) {
            if (ch == '"') {
                if (in.peek() == '"') {
                    in.get(ch);
                    current_field.push_back('"');
                } else {
                    in_quotes = false;
                }
            } else {
                current_field.push_back(ch);
            }
        } else {
            if (ch == '"') {
                in_quotes = true;
            } else if (ch == ',') {
                current_record.fields.push_back(std::move(current_field));
                current_field.clear();
            } else if (ch == '\r') {
                // Ignora CR; LF encerrara a linha
            } else if (ch == '\n') {
                current_record.fields.push_back(std::move(current_field));
                current_field.clear();
                if (is_header) {
                    is_header = false;
                } else if (!current_record.fields.empty()) {
                    records.push_back(std::move(current_record));
                }
                current_record.fields.clear();
            } else {
                current_field.push_back(ch);
            }
        }
    }

    // Último registro sem '\n' final
    if (!current_field.empty() || !current_record.fields.empty()) {
        current_record.fields.push_back(std::move(current_field));
        if (!is_header) {
            records.push_back(std::move(current_record));
        }
    }

    return records;
}

bool is_valid_binary(const std::string& bin_path) {
    std::ifstream in(bin_path, std::ios::binary);
    if (!in) {
        return false;
    }
    char magic[4]{};
    if (!in.read(magic, 4)) {
        return false;
    }
    return std::memcmp(magic, kMagic, 4) == 0;
}

} // namespace

bool ensure_preprocessed(const std::string& data_dir) {
    namespace fs = std::filesystem;
    const fs::path base(data_dir);
    const fs::path bin_path = base / kBinFileName;

    if (fs::exists(bin_path) && is_valid_binary(bin_path.string())) {
        return true;
    }

    fs::path csv_path = base / "medquad.csv";
    if (!fs::exists(csv_path)) {
        csv_path = base / "medquad.txt";
    }
    if (!fs::exists(csv_path)) {
        throw std::runtime_error("Arquivo medquad.csv (ou medquad.txt) nao encontrado em: " + data_dir);
    }

    const std::vector<Record> records = parse_csv(csv_path.string());
    const uint64_t count = static_cast<uint64_t>(records.size());

    std::ofstream out(bin_path, std::ios::binary | std::ios::trunc);
    if (!out) {
        throw std::runtime_error("Nao foi possivel criar o arquivo binario: " + bin_path.string());
    }

    out.write(kMagic, 4);
    write_pod(out, count);

    // Reserva espaço para a tabela de índices
    const uint64_t index_start = static_cast<uint64_t>(out.tellp());
    std::vector<IndexEntry> index(count);
    out.write(reinterpret_cast<const char*>(index.data()),
              static_cast<std::streamsize>(count * sizeof(IndexEntry)));

    for (uint64_t i = 0; i < count; ++i) {
        const std::string payload = serialize_record(records[i]);
        index[i].offset = static_cast<uint64_t>(out.tellp());
        index[i].length = static_cast<uint32_t>(payload.size());
        out.write(payload.data(), static_cast<std::streamsize>(payload.size()));
    }

    // Volta e grava a tabela de índices preenchida
    out.seekp(static_cast<std::streamoff>(index_start), std::ios::beg);
    out.write(reinterpret_cast<const char*>(index.data()),
              static_cast<std::streamsize>(count * sizeof(IndexEntry)));

    return true;
}

std::vector<Record> load_random_records(const std::string& data_dir, std::size_t n) {
    ensure_preprocessed(data_dir);

    const std::filesystem::path bin_path = std::filesystem::path(data_dir) / kBinFileName;
    std::ifstream in(bin_path, std::ios::binary);
    if (!in) {
        throw std::runtime_error("Nao foi possivel abrir o arquivo binario: " + bin_path.string());
    }

    char magic[4]{};
    in.read(magic, 4);
    if (std::memcmp(magic, kMagic, 4) != 0) {
        throw std::runtime_error("Formato invalido em: " + bin_path.string());
    }

    uint64_t count = 0;
    if (!read_pod(in, count) || count == 0 || n == 0) {
        return {};
    }

    std::vector<IndexEntry> index(count);
    in.read(reinterpret_cast<char*>(index.data()),
            static_cast<std::streamsize>(count * sizeof(IndexEntry)));

    std::random_device rd;
    std::mt19937_64 rng(rd());

    std::vector<uint64_t> chosen;
    chosen.reserve(n);

    if (n <= count) {
        std::vector<uint64_t> all_indices(count);
        std::iota(all_indices.begin(), all_indices.end(), 0);
        // Fisher-Yates parcial para sortear N registros sem repetição em O(N)
        for (std::size_t i = 0; i < n; ++i) {
            std::uniform_int_distribution<uint64_t> dist(i, count - 1);
            const uint64_t j = dist(rng);
            std::swap(all_indices[i], all_indices[j]);
            chosen.push_back(all_indices[i]);
        }
    } else {
        std::uniform_int_distribution<uint64_t> dist(0, count - 1);
        for (std::size_t i = 0; i < n; ++i) {
            chosen.push_back(dist(rng));
        }
    }

    std::vector<Record> result;
    result.reserve(n);
    std::string buffer;

    for (const uint64_t idx : chosen) {
        const IndexEntry& entry = index[idx];
        buffer.resize(entry.length);
        in.seekg(static_cast<std::streamoff>(entry.offset), std::ios::beg);
        in.read(&buffer[0], entry.length);
        result.push_back(deserialize_record(buffer));
    }

    return result;
}

std::string concatenate_records(const std::vector<Record>& records) {
    std::string result;
    for (const auto& rec : records) {
        for (std::size_t i = 0; i < rec.fields.size(); ++i) {
            if (i > 0) {
                result.push_back('\t');
            }
            result += rec.fields[i];
        }
        result.push_back('\n');
    }
    return result;
}

} // namespace dataset
