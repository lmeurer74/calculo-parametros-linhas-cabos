/*
 * Calculadora de Parâmetros Elétricos, Ampacidade e Curto-Circuito de Linhas e Cabos (SEP)
 * Autor: Luciano Meurer (Engenheiro Eletricista) — lmeurer74@gmail.com
 * Data de Desenvolvimento: Novembro/Dezembro de 2026
 * Versão: 1.0.0
 *
 * Licença: GNU General Public License v3.0 (GPLv3)
 * Este programa é um software livre; você pode redistribuí-lo e/ou modificá-lo
 * sob os termos da Licença Pública Geral GNU conforme publicada pela Free Software
 * Foundation, na versão 3 da Licença (https://www.gnu.org/licenses/gpl-3.0.html).
 */
#pragma once

#include "InputData.hpp"
#include <string>
#include <vector>

namespace LineCalc {

/**
 * @brief Gerenciador centralizado dos três catálogos CSV de condutores:
 * 1) data/condutores_nus_pararaios.csv
 * 2) data/cabos_protegidos_compacta.csv
 * 3) data/cabos_isolados_subterraneos.csv
 *
 * Localiza automaticamente a pasta data/ em relação ao executável ou diretório de trabalho,
 * realiza leitura/escrita em UTF-8 com BOM e separador ';', e suporta busca, atualização,
 * inclusão de novos cabos e exportação unificada.
 */
class ConductorCatalogManager {
public:
    ConductorCatalogManager();

    // Localiza a pasta data/ e carrega os três arquivos CSV
    bool loadAll(const std::string& customDataDir = "");

    // Salva todos os registros de uma determinada família de volta no seu respectivo arquivo CSV
    bool saveFamily(CableFamily family) const;

    // Exporta uma planilha CSV mestra unificada contendo todos os cabos das 3 famílias
    bool exportUnifiedCsv(const std::string& targetFilePath) const;

    // Acesso aos registros em memória
    const std::vector<ConductorRecord>& getAllRecords() const noexcept { return m_records; }

    // Filtra condutores por família (-1 = todas), código de tipo ("Todos" = todos) e texto contido no nome
    std::vector<ConductorRecord> filterRecords(int familyFilter,
                                               const std::string& typeFilter,
                                               const std::string& nameSubstring) const;

    // Lista os códigos de tipo únicos disponíveis para popular o filtro de tipos
    std::vector<std::string> getAvailableTypes(int familyFilter = -1) const;

    // Busca exata (case-insensitive) de um condutor pelo nome dentro de uma família (ou em todas)
    int findIndexByName(const std::string& name, int familyFilter = -1) const;

    // Atualiza um condutor existente (no índice informado) ou insere um novo e persiste no CSV correspondente
    bool upsertRecord(const ConductorRecord& record, bool allowOverwriteExisting, std::string& outErrorMsg);

    // Retorna o diretório data/ efetivamente resolvido
    const std::string& getDataDirectory() const noexcept { return m_dataDir; }

    // Utilitário estático tolerante a vírgula ou ponto decimal
    static double parseDoubleSafe(const std::string& text, double defaultVal = 0.0);
    static int parseIntSafe(const std::string& text, int defaultVal = 0);

private:
    std::string m_dataDir;
    std::vector<ConductorRecord> m_records;

    std::string resolveDataDirectory(const std::string& hintDir) const;
    std::string getCsvPathForFamily(CableFamily family) const;

    bool loadBareCsv(const std::string& path);
    bool loadCompactCsv(const std::string& path);
    bool loadInsulatedCsv(const std::string& path);

    static std::vector<std::string> splitCsvLine(const std::string& line, char delimiter = ';');
    static std::string trim(const std::string& s);
    static std::string toLowerAscii(const std::string& s);
    static std::string fmtDouble(double val, int precision = 5);
};

} // namespace LineCalc
