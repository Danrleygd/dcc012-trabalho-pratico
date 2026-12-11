# DCC012 – Estruturas de Dados II (UFJF)
## Trabalho Prático – Compressão de Dados (Huffman & LZW)

Implementação em **C++17** (sem bibliotecas externas) dos algoritmos de compressão **Huffman** e **LZW** aplicados ao dataset `medquad.csv`.

---

## Estrutura do Projeto

```text
.
├── include/          # Arquivos de cabeçalho (.hpp)
│   ├── analyzer.hpp
│   ├── compressor.hpp
│   ├── dataset.hpp
│   ├── huffman.hpp
│   └── lzw.hpp
├── src/              # Implementações (.cpp)
│   ├── analyzer.cpp
│   ├── compressor.cpp
│   ├── dataset.cpp
│   ├── huffman.cpp
│   ├── lzw.cpp
│   └── main.cpp
├── data/             # Pasta local para o dataset (ignorada pelo Git)
├── Makefile
└── README.md
```

---

## Compilação (Linux / GCC)

Na raiz do projeto, execute:

```bash
make
```

Para executar a suíte de testes unitários:

```bash
make test
```

Para limpar os arquivos compilados:

```bash
make clean
```

---

## Execução

Passe o caminho do diretório contendo os arquivos de dados (`medquad.csv` / `medquad.txt`) e o valor `N` (quantidade de registros aleatórios) como argumentos na linha de comando:

```bash
./programa ./data/ 100
```

> **Nota:** Não inclua os arquivos `.csv` ou `.bin` no repositório Git. O `.gitignore` já está configurado para ignorá-los automaticamente.
