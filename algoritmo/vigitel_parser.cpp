/*
 * vigitel_parser.cpp
 *
 * Lê o CSV do VIGITEL, extrai as colunas relevantes e gera:
 *   1. create_table.sql  → DDL da tabela
 *   2. insert_data.sql   → INSERTs com os dados
 *
 * Colunas mapeadas:
 *   chave, q9 (peso), q11 (altura), q6 (idade), q7 (sexo),
 *   q27 (freq_fruta), q29 (freq_refrigerante), q42 (freq_exercicio),
 *   r301_a (alimento_natural), r302_a (alimento_industrializado),
 *   fesc (faixa_escolaridade), q74 (percepcao_saude), civil (estado_conjugal)
 *
 * Compilar: g++ -std=c++17 -o vigitel_parser vigitel_parser.cpp
 * Usar:     ./vigitel_parser <arquivo.csv>
 */

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <stdexcept>
#include <random>
#include <numeric>

// ---------------------------------------------------------------------------
// Utilitários de string
// ---------------------------------------------------------------------------

static std::string trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n\"");
    size_t end   = s.find_last_not_of(" \t\r\n\"");
    return (start == std::string::npos) ? "" : s.substr(start, end - start + 1);
}

static std::vector<std::string> splitCSVLine(const std::string& line, char sep = ',') {
    std::vector<std::string> fields;
    std::string field;
    bool inQuotes = false;
    for (char c : line) {
        if (c == '"') {
            inQuotes = !inQuotes;
        } else if (c == sep && !inQuotes) {
            fields.push_back(trim(field));
            field.clear();
        } else {
            field += c;
        }
    }
    fields.push_back(trim(field));
    return fields;
}

// Detecta separador (',' ou ';') a partir da primeira linha
static char detectSeparator(const std::string& header) {
    size_t commas     = std::count(header.begin(), header.end(), ',');
    size_t semicolons = std::count(header.begin(), header.end(), ';');
    return (semicolons > commas) ? ';' : ',';
}

// ---------------------------------------------------------------------------
// Escapa string para SQL
// ---------------------------------------------------------------------------
static std::string sqlStr(const std::string& v) {
    if (v.empty() || v == "NA" || v == "NaN" || v == "nan") return "NULL";
    std::string out = "'";
    for (char c : v) {
        if (c == '\'') out += "''";
        else out += c;
    }
    out += "'";
    return out;
}

// Retorna NULL se valor for "código especial" (777/888) ou vazio
static std::string numOrNull(const std::string& v, bool allow777 = false) {
    if (v.empty() || v == "NA" || v == "NaN" || v == "nan") return "NULL";
    try {
        double d = std::stod(v);
        // códigos de "não sabe" / "não quis informar"
        if (d == 777 || d == 888) return "NULL";
        return v;
    } catch (...) {
        return "NULL";
    }
}

// ---------------------------------------------------------------------------
// Tabelas de mapeamento (label amigável)
// ---------------------------------------------------------------------------

static std::string mapFreqAlimento(const std::string& v) {
    if (v.empty() || v == "NULL") return "NULL";
    std::map<std::string,std::string> m = {
        {"1","1 a 2 dias/semana"}, {"2","3 a 4 dias/semana"},
        {"3","5 a 6 dias/semana"}, {"4","Todos os dias"},
        {"5","Quase nunca"},       {"6","Nunca"}
    };
    auto it = m.find(v);
    return (it != m.end()) ? sqlStr(it->second) : "NULL";
}

static std::string mapFreqExercicio(const std::string& v) {
    if (v.empty() || v == "NULL") return "NULL";
    std::map<std::string,std::string> m = {
        {"1","1 a 2 dias/semana"}, {"2","3 a 4 dias/semana"},
        {"3","5 a 6 dias/semana"}, {"4","Todos os dias"}
    };
    auto it = m.find(v);
    return (it != m.end()) ? sqlStr(it->second) : "NULL";
}

static std::string mapSexo(const std::string& v) {
    if (v == "1") return sqlStr("Masculino");
    if (v == "2") return sqlStr("Feminino");
    return "NULL";
}

// r301_ e r302_ no CSV usam 0=não / 1=sim
static std::string mapSimNao01(const std::string& v) {
    if (v == "1") return sqlStr("Sim");
    if (v == "0") return sqlStr("Não");
    // suporte ao padrão 1=sim / 2=não mencionado na documentação
    if (v == "2") return sqlStr("Não");
    return "NULL";
}

static std::string mapEscolaridade(const std::string& v) {
    if (v == "1") return sqlStr("0 a 8 anos");
    if (v == "2") return sqlStr("9 a 11 anos");
    if (v == "3") return sqlStr("12 anos e mais");
    return "NULL";
}

static std::string mapPercepcaoSaude(const std::string& v) {
    if (v.empty() || v == "NA") return "NULL";
    try { double d = std::stod(v); if (d == 777 || d == 888) return "NULL"; } catch(...) { return "NULL"; }
    std::map<std::string,std::string> m = {
        {"1","Muito bom"}, {"2","Bom"}, {"3","Regular"},
        {"4","Ruim"},      {"5","Muito ruim"}
    };
    auto it = m.find(v);
    return (it != m.end()) ? sqlStr(it->second) : "NULL";
}

static std::string mapCivil(const std::string& v) {
    if (v.empty() || v == "NA") return "NULL";
    try { double d = std::stod(v); if (d == 888) return "NULL"; } catch(...) { return "NULL"; }
    std::map<std::string,std::string> m = {
        {"1","Solteiro"},
        {"2","Casado legalmente"},
        {"3","União estável (> 6 meses)"},
        {"4","Viúvo"},
        {"5","Separado ou divorciado"}
    };
    auto it = m.find(v);
    return (it != m.end()) ? sqlStr(it->second) : "NULL";
}

// ---------------------------------------------------------------------------
// Estrutura de uma linha processada
// ---------------------------------------------------------------------------
struct Pessoa {
    std::string chave;
    std::string peso_kg;          // q9
    std::string altura_cm;        // q11
    std::string idade_anos;       // q6
    std::string sexo;             // q7
    std::string freq_fruta;       // q27
    std::string freq_refrigerante;// q29
    std::string freq_exercicio;   // q42
    std::string alimento_natural; // r301_a
    std::string alimento_industrializado; // r302_a
    std::string faixa_escolaridade;  // fesc
    std::string percepcao_saude;     // q74
    std::string estado_conjugal;     // civil
};

// ---------------------------------------------------------------------------
// main
// ---------------------------------------------------------------------------
int main(int argc, char* argv[]) {

    if (argc < 2) {
        std::cerr << "Uso: " << argv[0] << " <arquivo.csv>\n";
        return 1;
    }

    std::ifstream csvFile(argv[1]);
    if (!csvFile.is_open()) {
        std::cerr << "Erro: não foi possível abrir '" << argv[1] << "'\n";
        return 1;
    }

    // -----------------------------------------------------------------------
    // 1. Lê o cabeçalho e descobre índices das colunas
    // -----------------------------------------------------------------------
    std::string headerLine;
    std::getline(csvFile, headerLine);

    char sep = detectSeparator(headerLine);
    std::vector<std::string> headers = splitCSVLine(headerLine, sep);

    // Mapa nome→índice
    std::map<std::string, int> colIdx;
    for (int i = 0; i < (int)headers.size(); ++i)
        colIdx[headers[i]] = i;

    // Colunas obrigatórias
    std::vector<std::string> required = {
        "chave","q9","q11","q6","q7","q27","q29","q42",
        "r301_a","r302_a","fesc","q74","civil"
    };

    for (const auto& col : required) {
        if (colIdx.find(col) == colIdx.end()) {
            std::cerr << "Aviso: coluna '" << col << "' não encontrada no CSV — será NULL.\n";
        }
    }

    // Helper: busca valor de uma coluna ou "" se inexistente
    auto getVal = [&](const std::vector<std::string>& row, const std::string& name) -> std::string {
        auto it = colIdx.find(name);
        if (it == colIdx.end()) return "";
        if (it->second >= (int)row.size()) return "";
        return row[it->second];
    };

    // -----------------------------------------------------------------------
    // 2. Processa linhas
    // -----------------------------------------------------------------------
    std::vector<Pessoa> pessoas;
    std::string line;
    int lineNum = 1;

    while (std::getline(csvFile, line)) {
        ++lineNum;
        if (line.empty()) continue;

        std::vector<std::string> row = splitCSVLine(line, sep);

        Pessoa p;
        p.chave                    = getVal(row, "chave");
        p.peso_kg                  = numOrNull(getVal(row, "q9"));
        p.altura_cm                = numOrNull(getVal(row, "q11"));
        p.idade_anos               = numOrNull(getVal(row, "q6"));
        p.sexo                     = mapSexo(getVal(row, "q7"));
        p.freq_fruta               = mapFreqAlimento(getVal(row, "q27"));
        p.freq_refrigerante        = mapFreqAlimento(getVal(row, "q29"));
        p.freq_exercicio           = mapFreqExercicio(getVal(row, "q42"));
        p.alimento_natural         = mapSimNao01(getVal(row, "r301_a"));
        p.alimento_industrializado = mapSimNao01(getVal(row, "r302_a"));
        p.faixa_escolaridade       = mapEscolaridade(getVal(row, "fesc"));
        p.percepcao_saude          = mapPercepcaoSaude(getVal(row, "q74"));
        p.estado_conjugal          = mapCivil(getVal(row, "civil"));

        pessoas.push_back(p);
    }
    csvFile.close();

    std::cout << "[OK] " << pessoas.size() << " registro(s) lido(s).\n";

    // -----------------------------------------------------------------------
    // Amostragem aleatória: seleciona até 50 pessoas
    // -----------------------------------------------------------------------
    const size_t SAMPLE_SIZE = 50;
    if (pessoas.size() > SAMPLE_SIZE) {
        std::random_device rd;
        std::mt19937 rng(rd());

        // Gera índices embaralhados e pega os primeiros 50
        std::vector<size_t> indices(pessoas.size());
        std::iota(indices.begin(), indices.end(), 0);
        std::shuffle(indices.begin(), indices.end(), rng);
        indices.resize(SAMPLE_SIZE);
        std::sort(indices.begin(), indices.end()); // mantém ordem original

        std::vector<Pessoa> amostra;
        amostra.reserve(SAMPLE_SIZE);
        for (size_t idx : indices)
            amostra.push_back(pessoas[idx]);

        pessoas = std::move(amostra);
        std::cout << "[OK] Amostra aleatória de " << SAMPLE_SIZE << " pessoa(s) selecionada.\n";
    } else {
        std::cout << "[Aviso] Total de registros (" << pessoas.size()
                  << ") é menor que " << SAMPLE_SIZE
                  << ". Usando todos os registros.\n";
    }

    // -----------------------------------------------------------------------
    // 3. Gera create_table.sql
    // -----------------------------------------------------------------------
    {
        std::ofstream out("create_table.sql");
        out <<
R"(-- ============================================================
--  DDL: criação da tabela vigitel_dados
--  Gerado por vigitel_parser.cpp
-- ============================================================

CREATE TABLE IF NOT EXISTS vigitel_dados (
    id                      SERIAL PRIMARY KEY,
    chave                   VARCHAR(50)  NOT NULL UNIQUE,  -- identificador único do entrevistado
    peso_kg                 NUMERIC(5,1),                  -- q9  | 777=não sabe, 888=não quis informar → NULL
    altura_cm               NUMERIC(5,1),                  -- q11 | 777=não sabe, 888=não quis informar → NULL
    idade_anos              SMALLINT,                      -- q6
    sexo                    VARCHAR(15),                   -- q7  | Masculino / Feminino
    freq_fruta              VARCHAR(30),                   -- q27 | frequência de consumo de fruta
    freq_refrigerante       VARCHAR(30),                   -- q29 | frequência de consumo de refrigerante
    freq_exercicio          VARCHAR(30),                   -- q42 | frequência de prática de exercício (≥1x/semana)
    alimento_natural        VARCHAR(5),                    -- r301_a | Sim / Não
    alimento_industrializado VARCHAR(5),                   -- r302_a | Sim / Não
    faixa_escolaridade      VARCHAR(20),                   -- fesc | 0-8 / 9-11 / 12+ anos
    percepcao_saude         VARCHAR(15),                   -- q74 | Muito bom / Bom / Regular / Ruim / Muito ruim
    estado_conjugal         VARCHAR(30)                    -- civil | Solteiro / Casado / União estável / etc.
);
)";
        out.close();
        std::cout << "[OK] create_table.sql gerado.\n";
    }

    // -----------------------------------------------------------------------
    // 4. Gera insert_data.sql
    // -----------------------------------------------------------------------
    {
        std::ofstream out("insert_data.sql");
        out << "-- ============================================================\n";
        out << "--  DML: inserção dos dados em vigitel_dados\n";
        out << "--  Gerado por vigitel_parser.cpp\n";
        out << "--  Total de registros: " << pessoas.size() << "\n";
        out << "-- ============================================================\n\n";

        out << "INSERT INTO vigitel_dados (\n"
            << "    chave, peso_kg, altura_cm, idade_anos, sexo,\n"
            << "    freq_fruta, freq_refrigerante, freq_exercicio,\n"
            << "    alimento_natural, alimento_industrializado,\n"
            << "    faixa_escolaridade, percepcao_saude, estado_conjugal\n"
            << ") VALUES\n";

        for (size_t i = 0; i < pessoas.size(); ++i) {
            const Pessoa& p = pessoas[i];
            out << "    ("
                << sqlStr(p.chave)                    << ", "
                << (p.peso_kg.empty()   ? "NULL" : p.peso_kg)   << ", "
                << (p.altura_cm.empty() ? "NULL" : p.altura_cm) << ", "
                << (p.idade_anos.empty()? "NULL" : p.idade_anos) << ", "
                << p.sexo                             << ", "
                << p.freq_fruta                       << ", "
                << p.freq_refrigerante                << ", "
                << p.freq_exercicio                   << ", "
                << p.alimento_natural                 << ", "
                << p.alimento_industrializado         << ", "
                << p.faixa_escolaridade               << ", "
                << p.percepcao_saude                  << ", "
                << p.estado_conjugal
                << ")"
                << (i + 1 < pessoas.size() ? "," : ";")
                << "\n";
        }

        out.close();
        std::cout << "[OK] insert_data.sql gerado.\n";
    }

    std::cout << "\nArquivos gerados:\n"
              << "  create_table.sql\n"
              << "  insert_data.sql\n";

    return 0;
}