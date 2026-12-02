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
#include "ConductorCatalogManager.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <set>
#include <sstream>

namespace fs = std::filesystem;

#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif
static fs::path u8Path(const std::string& s) {
    return fs::u8path(s);
}
static std::string pathToU8(const fs::path& p) {
    return p.u8string();
}
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

namespace LineCalc {

ConductorCatalogManager::ConductorCatalogManager() = default;

std::string ConductorCatalogManager::trim(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && static_cast<unsigned char>(s[start]) <= 32) {
        ++start;
    }
    size_t end = s.size();
    while (end > start && static_cast<unsigned char>(s[end - 1]) <= 32) {
        --end;
    }
    return s.substr(start, end - start);
}

std::string ConductorCatalogManager::toLowerAscii(const std::string& s) {
    std::string out = s;
    for (char& ch : out) {
        if (ch >= 'A' && ch <= 'Z') {
            ch = static_cast<char>(ch - 'A' + 'a');
        }
    }
    return out;
}

double ConductorCatalogManager::parseDoubleSafe(const std::string& text, double defaultVal) {
    std::string cleaned = trim(text);
    if (cleaned.empty()) return defaultVal;
    for (char& ch : cleaned) {
        if (ch == ',') ch = '.';
    }
    std::istringstream iss(cleaned);
    iss.imbue(std::locale::classic());
    double val = defaultVal;
    if (iss >> val) {
        return val;
    }
    return defaultVal;
}

int ConductorCatalogManager::parseIntSafe(const std::string& text, int defaultVal) {
    std::string cleaned = trim(text);
    if (cleaned.empty()) return defaultVal;
    try {
        return std::stoi(cleaned);
    } catch (...) {
        return defaultVal;
    }
}

std::string ConductorCatalogManager::fmtDouble(double val, int precision) {
    std::ostringstream oss;
    oss.imbue(std::locale::classic());
    oss << std::fixed << std::setprecision(precision) << val;
    std::string s = oss.str();
    // Remove zeros à direita desnecessários preservando ao menos uma casa decimal se houver ponto
    if (s.find('.') != std::string::npos) {
        while (s.size() > 2 && s.back() == '0' && s[s.size() - 2] != '.') {
            s.pop_back();
        }
    }
    return s;
}

std::vector<std::string> ConductorCatalogManager::splitCsvLine(const std::string& line, char delimiter) {
    std::vector<std::string> tokens;
    std::string current;
    bool inQuotes = false;
    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (c == '"' && (inQuotes || current.empty())) {
            if (inQuotes && i + 1 < line.size() && line[i + 1] == '"') {
                current.push_back('"');
                ++i;
            } else {
                inQuotes = !inQuotes;
            }
        } else if (c == delimiter && !inQuotes) {
            tokens.push_back(trim(current));
            current.clear();
        } else {
            current.push_back(c);
        }
    }
    tokens.push_back(trim(current));
    return tokens;
}

std::string ConductorCatalogManager::resolveDataDirectory(const std::string& hintDir) const {
    std::vector<fs::path> candidates;
    if (!hintDir.empty()) {
        fs::path hp = u8Path(hintDir);
        candidates.emplace_back(hp);
        candidates.emplace_back(hp / "data");
        candidates.emplace_back(hp.parent_path() / "data");
    }
    candidates.emplace_back(fs::current_path() / "data");
    candidates.emplace_back(fs::current_path().parent_path() / "data");
    candidates.emplace_back(fs::current_path());

    for (const auto& dir : candidates) {
        std::error_code ec;
        if (fs::exists(dir / "condutores_nus_pararaios.csv", ec) ||
            fs::exists(dir / "cabos_protegidos_compacta.csv", ec) ||
            fs::exists(dir / "cabos_isolados_subterraneos.csv", ec)) {
            return pathToU8(dir);
        }
    }

    // Caso todos os CSVs tenham sido apagados, define pasta data/ junto do executável para recriação automática
    fs::path fallback = !hintDir.empty() ? (u8Path(hintDir) / "data") : (fs::current_path() / "data");
    if (!hintDir.empty()) {
        std::error_code ecParent;
        fs::path parentData = u8Path(hintDir).parent_path() / "data";
        if (fs::exists(parentData, ecParent)) {
            fallback = parentData;
        }
    }
    std::error_code ec;
    fs::create_directories(fallback, ec);
    return pathToU8(fallback);
}

std::string ConductorCatalogManager::getCsvPathForFamily(CableFamily family) const {
    fs::path base = u8Path(m_dataDir);
    switch (family) {
        case CableFamily::BareOverhead:
            return pathToU8(base / "condutores_nus_pararaios.csv");
        case CableFamily::CoveredCompact:
            return pathToU8(base / "cabos_protegidos_compacta.csv");
        case CableFamily::InsulatedUnderground:
            return pathToU8(base / "cabos_isolados_subterraneos.csv");
    }
    return pathToU8(base / "condutores_nus_pararaios.csv");
}

static void stripUtf8Bom(std::string& s) {
    if (s.size() >= 3 &&
        static_cast<unsigned char>(s[0]) == 0xEF &&
        static_cast<unsigned char>(s[1]) == 0xBB &&
        static_cast<unsigned char>(s[2]) == 0xBF) {
        s.erase(0, 3);
    }
}

bool ConductorCatalogManager::loadAll(const std::string& customDataDir) {
    m_dataDir = resolveDataDirectory(customDataDir);
    m_records.clear();

    bool ok1 = loadBareCsv(getCsvPathForFamily(CableFamily::BareOverhead));
    bool ok2 = loadCompactCsv(getCsvPathForFamily(CableFamily::CoveredCompact));
    bool ok3 = loadInsulatedCsv(getCsvPathForFamily(CableFamily::InsulatedUnderground));
    return ok1 || ok2 || ok3;
}

bool ConductorCatalogManager::loadBareCsv(const std::string& path) {
    std::ifstream ifs(u8Path(path), std::ios::binary);
    if (!ifs.is_open()) return false;

    std::string line;
    bool firstLine = true;
    while (std::getline(ifs, line)) {
        if (firstLine) {
            stripUtf8Bom(line);
            firstLine = false;
            continue; // Ignora linha de cabeçalho
        }
        line = trim(line);
        if (line.empty()) continue;

        auto cols = splitCsvLine(line, ';');
        if (cols.size() < 17) continue;

        ConductorRecord rec;
        rec.family = CableFamily::BareOverhead;
        rec.typeCode = cols[1];
        rec.seriesOrClass = cols[2];
        rec.name = cols[3];
        rec.material = cols[4];
        rec.totalAreaMm2 = parseDoubleSafe(cols[5]);
        rec.conductingAreaMm2 = parseDoubleSafe(cols[6], rec.totalAreaMm2);
        rec.stranding = cols[7];
        rec.numConductingStrands = parseIntSafe(cols[8], 7);
        rec.strandDiameterMm = parseDoubleSafe(cols[9], 0.0);
        rec.conductorDiameterMm = parseDoubleSafe(cols[10], 0.0);
        rec.overallDiameterMm = rec.conductorDiameterMm;
        rec.weightKgPerM = parseDoubleSafe(cols[11], 0.0);
        rec.rDc20OhmKm = parseDoubleSafe(cols[12], 0.0);
        rec.gmrMm = parseDoubleSafe(cols[13], 0.0);
        rec.alpha20PerC = parseDoubleSafe(cols[14], 0.00403);
        rec.skinRatioTD = parseDoubleSafe(cols[15], 0.5);
        rec.catalogAmpacityA = parseDoubleSafe(cols[16], 0.0);
        if (cols.size() > 17) rec.emissivity = parseDoubleSafe(cols[17], 0.5);
        if (cols.size() > 18) rec.solarAbsorptivity = parseDoubleSafe(cols[18], 0.5);
        if (cols.size() > 19) rec.maxOpTempC = parseDoubleSafe(cols[19], 75.0);
        if (cols.size() > 20) rec.maxShortCircuitTempC = parseDoubleSafe(cols[20], 200.0);
        rec.insulationMaterial = "Nenhuma";
        rec.shieldType = ShieldType::None;
        m_records.push_back(std::move(rec));
    }
    return true;
}

bool ConductorCatalogManager::loadCompactCsv(const std::string& path) {
    std::ifstream ifs(u8Path(path), std::ios::binary);
    if (!ifs.is_open()) return false;

    std::string line;
    bool firstLine = true;
    while (std::getline(ifs, line)) {
        if (firstLine) {
            stripUtf8Bom(line);
            firstLine = false;
            continue;
        }
        line = trim(line);
        if (line.empty()) continue;

        auto cols = splitCsvLine(line, ';');
        if (cols.size() < 22) continue;

        ConductorRecord rec;
        rec.family = CableFamily::CoveredCompact;
        rec.typeCode = cols[1];
        rec.seriesOrClass = cols[2];
        rec.name = cols[3];
        rec.material = cols[4];
        rec.totalAreaMm2 = parseDoubleSafe(cols[5]);
        rec.conductingAreaMm2 = rec.totalAreaMm2;
        rec.stranding = cols[6];
        rec.numConductingStrands = parseIntSafe(cols[7], 7);
        rec.strandDiameterMm = parseDoubleSafe(cols[8], 0.0);
        rec.conductorDiameterMm = parseDoubleSafe(cols[9], 0.0);
        rec.insulationMaterial = cols[10];
        rec.insulationThicknessMm = parseDoubleSafe(cols[11], 3.0);
        rec.overallDiameterMm = parseDoubleSafe(cols[12], rec.conductorDiameterMm + 2.0 * rec.insulationThicknessMm);
        rec.diameterOverInsulationMm = rec.overallDiameterMm;
        rec.weightKgPerM = parseDoubleSafe(cols[13], 0.0);
        rec.rDc20OhmKm = parseDoubleSafe(cols[14], 0.0);
        rec.gmrMm = parseDoubleSafe(cols[15], 0.0);
        rec.alpha20PerC = parseDoubleSafe(cols[16], 0.00403);
        rec.skinRatioTD = parseDoubleSafe(cols[17], 0.5);
        rec.relativePermittivity = parseDoubleSafe(cols[18], 2.5);
        rec.thermalResInsulationKmW = parseDoubleSafe(cols[19], 3.5);
        rec.solarAbsorptivity = parseDoubleSafe(cols[20], 0.4);
        rec.catalogAmpacityA = parseDoubleSafe(cols[21], 0.0);
        if (cols.size() > 22) rec.maxOpTempC = parseDoubleSafe(cols[22], 90.0);
        if (cols.size() > 23) rec.maxShortCircuitTempC = parseDoubleSafe(cols[23], 250.0);
        rec.shieldType = ShieldType::None;
        m_records.push_back(std::move(rec));
    }
    return true;
}

bool ConductorCatalogManager::loadInsulatedCsv(const std::string& path) {
    std::ifstream ifs(u8Path(path), std::ios::binary);
    if (!ifs.is_open()) return false;

    std::string line;
    bool firstLine = true;
    while (std::getline(ifs, line)) {
        if (firstLine) {
            stripUtf8Bom(line);
            firstLine = false;
            continue;
        }
        line = trim(line);
        if (line.empty()) continue;

        auto cols = splitCsvLine(line, ';');
        if (cols.size() < 32) continue;

        ConductorRecord rec;
        rec.family = CableFamily::InsulatedUnderground;
        rec.typeCode = cols[1];
        rec.seriesOrClass = cols[2];
        rec.name = cols[3];
        rec.material = cols[4];
        rec.totalAreaMm2 = parseDoubleSafe(cols[5]);
        rec.conductingAreaMm2 = rec.totalAreaMm2;
        rec.stranding = cols[6];
        rec.numConductingStrands = parseIntSafe(cols[7], 19);
        rec.conductorDiameterMm = parseDoubleSafe(cols[8], 0.0);
        rec.rDc20OhmKm = parseDoubleSafe(cols[9], 0.0);
        rec.gmrMm = parseDoubleSafe(cols[10], 0.0);
        rec.alpha20PerC = parseDoubleSafe(cols[11], 0.00393);
        rec.skinRatioTD = 0.5;
        rec.insulationMaterial = cols[12];
        rec.semiCondInnerMm = parseDoubleSafe(cols[13], 0.5);
        rec.insulationThicknessMm = parseDoubleSafe(cols[14], 4.5);
        rec.semiCondOuterMm = parseDoubleSafe(cols[15], 0.6);
        rec.diameterOverInsulationMm = parseDoubleSafe(cols[16], 0.0);
        rec.relativePermittivity = parseDoubleSafe(cols[17], 2.5);
        rec.tanDelta = parseDoubleSafe(cols[18], 0.001);
        rec.thermalResInsulationKmW = parseDoubleSafe(cols[19], 3.5);

        std::string stStr = toLowerAscii(cols[20]);
        if (stStr.find("fita") != std::string::npos || stStr.find("tape") != std::string::npos) {
            rec.shieldType = ShieldType::TapeShield;
        } else {
            rec.shieldType = ShieldType::ConcentricNeutral;
        }
        rec.shieldMaterial = cols[21];
        rec.numShieldWires = parseIntSafe(cols[22], 16);
        rec.shieldWireDiameterMm = parseDoubleSafe(cols[23], 1.0);
        rec.shieldTapeThicknessMm = parseDoubleSafe(cols[24], 0.127);
        rec.shieldTapeOverlapPct = parseDoubleSafe(cols[25], 15.0);
        rec.outerJacketMaterial = cols[26];
        rec.outerJacketThicknessMm = parseDoubleSafe(cols[27], 2.2);
        rec.thermalResJacketKmW = parseDoubleSafe(cols[28], 3.5);
        rec.overallDiameterMm = parseDoubleSafe(cols[29], 0.0);
        rec.weightKgPerM = parseDoubleSafe(cols[30], 0.0);
        rec.catalogAmpacityA = parseDoubleSafe(cols[31], 0.0);
        if (cols.size() > 32) rec.maxOpTempC = parseDoubleSafe(cols[32], 90.0);
        if (cols.size() > 33) rec.maxShortCircuitTempC = parseDoubleSafe(cols[33], 250.0);
        rec.solarAbsorptivity = (rec.outerJacketMaterial == "PVC") ? 0.6 : 0.4;
        m_records.push_back(std::move(rec));
    }
    return true;
}

bool ConductorCatalogManager::saveFamily(CableFamily family) const {
    std::error_code ecDir;
    if (!m_dataDir.empty()) {
        fs::create_directories(u8Path(m_dataDir), ecDir);
    }
    const std::string path = getCsvPathForFamily(family);
    std::ofstream ofs(u8Path(path), std::ios::binary | std::ios::trunc);
    if (!ofs.is_open()) return false;

    // Grava BOM UTF-8 para leitura perfeita de acentos no Microsoft Excel
    const unsigned char bom[3] = {0xEF, 0xBB, 0xBF};
    ofs.write(reinterpret_cast<const char*>(bom), 3);

    if (family == CableFamily::BareOverhead) {
        ofs << "Familia;Tipo;Serie;Nome;Material;Secao_Total_mm2;Secao_Condutora_mm2;Formacao;Num_Fios_Cond;Diam_Fio_mm;Diam_Condutor_mm;Peso_kg_m;Rcc20_Ohm_km;GMR_mm;Alpha20_1_C;Skin_TD;Ampacidade_Cat_A;Emissividade;Absorcao_Solar;Temp_Max_Op_C;Temp_Max_CC_C\r\n";
        for (const auto& r : m_records) {
            if (r.family != CableFamily::BareOverhead) continue;
            ofs << "Nus_Guarda;" << r.typeCode << ';' << r.seriesOrClass << ';' << r.name << ';'
                << r.material << ';' << fmtDouble(r.totalAreaMm2, 2) << ';' << fmtDouble(r.conductingAreaMm2, 2) << ';'
                << r.stranding << ';' << r.numConductingStrands << ';' << fmtDouble(r.strandDiameterMm, 3) << ';'
                << fmtDouble(r.conductorDiameterMm, 3) << ';' << fmtDouble(r.weightKgPerM, 4) << ';'
                << fmtDouble(r.rDc20OhmKm, 5) << ';' << fmtDouble(r.gmrMm, 3) << ';'
                << fmtDouble(r.alpha20PerC, 5) << ';' << fmtDouble(r.skinRatioTD, 3) << ';'
                << fmtDouble(r.catalogAmpacityA, 1) << ';' << fmtDouble(r.emissivity, 2) << ';'
                << fmtDouble(r.solarAbsorptivity, 2) << ';' << fmtDouble(r.maxOpTempC, 1) << ';'
                << fmtDouble(r.maxShortCircuitTempC, 1) << "\r\n";
        }
    } else if (family == CableFamily::CoveredCompact) {
        ofs << "Familia;Tipo;Classe_kV;Nome;Material;Secao_mm2;Formacao;Num_Fios;Diam_Fio_mm;Diam_Condutor_mm;Mat_Cobertura;Esp_Cobertura_mm;Diam_Externo_mm;Peso_kg_m;Rcc20_Ohm_km;GMR_mm;Alpha20_1_C;Skin_TD;Eps_Relativa;Rho_Term_Cob_Km_W;Absorcao_Solar;Ampacidade_Cat_A;Temp_Max_Op_C;Temp_Max_CC_C\r\n";
        for (const auto& r : m_records) {
            if (r.family != CableFamily::CoveredCompact) continue;
            ofs << "Protegido_Compacta;" << r.typeCode << ';' << r.seriesOrClass << ';' << r.name << ';'
                << r.material << ';' << fmtDouble(r.totalAreaMm2, 2) << ';' << r.stranding << ';'
                << r.numConductingStrands << ';' << fmtDouble(r.strandDiameterMm, 3) << ';'
                << fmtDouble(r.conductorDiameterMm, 3) << ';' << r.insulationMaterial << ';'
                << fmtDouble(r.insulationThicknessMm, 2) << ';' << fmtDouble(r.overallDiameterMm, 2) << ';'
                << fmtDouble(r.weightKgPerM, 4) << ';' << fmtDouble(r.rDc20OhmKm, 5) << ';'
                << fmtDouble(r.gmrMm, 3) << ';' << fmtDouble(r.alpha20PerC, 5) << ';'
                << fmtDouble(r.skinRatioTD, 3) << ';' << fmtDouble(r.relativePermittivity, 2) << ';'
                << fmtDouble(r.thermalResInsulationKmW, 2) << ';' << fmtDouble(r.solarAbsorptivity, 2) << ';'
                << fmtDouble(r.catalogAmpacityA, 1) << ';' << fmtDouble(r.maxOpTempC, 1) << ';'
                << fmtDouble(r.maxShortCircuitTempC, 1) << "\r\n";
        }
    } else {
        ofs << "Familia;Tipo;Classe_kV;Nome;Material;Secao_mm2;Formacao;Num_Fios_Cond;Diam_Condutor_mm;Rcc20_Ohm_km;GMR_Cond_mm;Alpha20_1_C;Mat_Isolacao;Esp_Semicond_Int_mm;Esp_Isolacao_mm;Esp_Semicond_Ext_mm;Diam_Sobre_Isol_mm;Eps_Relativa;Tan_Delta;Rho_Term_Isol_Km_W;Tipo_Blindagem;Mat_Blindagem;Num_Fios_Blind;Diam_Fio_Blind_mm;Esp_Fita_Blind_mm;Sobreposicao_Fita_pct;Mat_Capa_Ext;Esp_Capa_Ext_mm;Rho_Term_Capa_Km_W;Diam_Externo_mm;Peso_kg_m;Ampacidade_Cat_A;Temp_Max_Op_C;Temp_Max_CC_C\r\n";
        for (const auto& r : m_records) {
            if (r.family != CableFamily::InsulatedUnderground) continue;
            std::string stStr = (r.shieldType == ShieldType::TapeShield) ? "Fita_Metalica" : "Fios_Concentricos";
            ofs << "Isolado_Subterraneo;" << r.typeCode << ';' << r.seriesOrClass << ';' << r.name << ';'
                << r.material << ';' << fmtDouble(r.totalAreaMm2, 2) << ';' << r.stranding << ';'
                << r.numConductingStrands << ';' << fmtDouble(r.conductorDiameterMm, 2) << ';'
                << fmtDouble(r.rDc20OhmKm, 5) << ';' << fmtDouble(r.gmrMm, 3) << ';'
                << fmtDouble(r.alpha20PerC, 5) << ';' << r.insulationMaterial << ';'
                << fmtDouble(r.semiCondInnerMm, 2) << ';' << fmtDouble(r.insulationThicknessMm, 2) << ';'
                << fmtDouble(r.semiCondOuterMm, 2) << ';' << fmtDouble(r.diameterOverInsulationMm, 2) << ';'
                << fmtDouble(r.relativePermittivity, 2) << ';' << fmtDouble(r.tanDelta, 4) << ';'
                << fmtDouble(r.thermalResInsulationKmW, 2) << ';' << stStr << ';'
                << r.shieldMaterial << ';' << r.numShieldWires << ';' << fmtDouble(r.shieldWireDiameterMm, 3) << ';'
                << fmtDouble(r.shieldTapeThicknessMm, 3) << ';' << fmtDouble(r.shieldTapeOverlapPct, 1) << ';'
                << r.outerJacketMaterial << ';' << fmtDouble(r.outerJacketThicknessMm, 2) << ';'
                << fmtDouble(r.thermalResJacketKmW, 2) << ';' << fmtDouble(r.overallDiameterMm, 2) << ';'
                << fmtDouble(r.weightKgPerM, 4) << ';' << fmtDouble(r.catalogAmpacityA, 1) << ';'
                << fmtDouble(r.maxOpTempC, 1) << ';' << fmtDouble(r.maxShortCircuitTempC, 1) << "\r\n";
        }
    }
    return ofs.good();
}

bool ConductorCatalogManager::exportUnifiedCsv(const std::string& targetFilePath) const {
    std::ofstream ofs(u8Path(targetFilePath), std::ios::binary | std::ios::trunc);
    if (!ofs.is_open()) return false;

    const unsigned char bom[3] = {0xEF, 0xBB, 0xBF};
    ofs.write(reinterpret_cast<const char*>(bom), 3);
    ofs << "Familia;Tipo;Serie_ou_Classe;Nome;Material;Secao_Total_mm2;Secao_Condutora_mm2;Formacao;Num_Fios_Cond;Diam_Fio_mm;Diam_Condutor_mm;Diam_Sobre_Isol_mm;Diam_Externo_Total_mm;Peso_kg_m;Rcc20_Ohm_km;GMR_mm;Alpha20_1_C;Skin_TD;Mat_Isol_Cob;Esp_Isol_Cob_mm;Eps_Relativa;Tan_Delta;Rho_Term_Isol_Km_W;Tipo_Blindagem;Mat_Blindagem;Num_Fios_Blind;Diam_Fio_Blind_mm;Esp_Fita_mm;Mat_Capa_Ext;Esp_Capa_Ext_mm;Ampacidade_Cat_A;Temp_Max_Op_C;Temp_Max_CC_C\r\n";

    for (const auto& r : m_records) {
        std::string famStr = familyToLabelPtBr(r.family);
        std::string stStr = (r.shieldType == ShieldType::None) ? "Nenhuma"
                          : ((r.shieldType == ShieldType::TapeShield) ? "Fita_Metalica" : "Fios_Concentricos");
        ofs << famStr << ';' << r.typeCode << ';' << r.seriesOrClass << ';' << r.name << ';'
            << r.material << ';' << fmtDouble(r.totalAreaMm2, 2) << ';' << fmtDouble(r.conductingAreaMm2, 2) << ';'
            << r.stranding << ';' << r.numConductingStrands << ';' << fmtDouble(r.strandDiameterMm, 3) << ';'
            << fmtDouble(r.conductorDiameterMm, 2) << ';' << fmtDouble(r.diameterOverInsulationMm, 2) << ';'
            << fmtDouble(r.overallDiameterMm, 2) << ';' << fmtDouble(r.weightKgPerM, 4) << ';'
            << fmtDouble(r.rDc20OhmKm, 5) << ';' << fmtDouble(r.gmrMm, 3) << ';'
            << fmtDouble(r.alpha20PerC, 5) << ';' << fmtDouble(r.skinRatioTD, 3) << ';'
            << r.insulationMaterial << ';' << fmtDouble(r.insulationThicknessMm, 2) << ';'
            << fmtDouble(r.relativePermittivity, 2) << ';' << fmtDouble(r.tanDelta, 4) << ';'
            << fmtDouble(r.thermalResInsulationKmW, 2) << ';' << stStr << ';'
            << r.shieldMaterial << ';' << r.numShieldWires << ';' << fmtDouble(r.shieldWireDiameterMm, 3) << ';'
            << fmtDouble(r.shieldTapeThicknessMm, 3) << ';' << r.outerJacketMaterial << ';'
            << fmtDouble(r.outerJacketThicknessMm, 2) << ';' << fmtDouble(r.catalogAmpacityA, 1) << ';'
            << fmtDouble(r.maxOpTempC, 1) << ';' << fmtDouble(r.maxShortCircuitTempC, 1) << "\r\n";
    }
    return ofs.good();
}

std::vector<ConductorRecord> ConductorCatalogManager::filterRecords(int familyFilter,
                                                                    const std::string& typeFilter,
                                                                    const std::string& nameSubstring) const {
    std::vector<ConductorRecord> out;
    const std::string typeLower = toLowerAscii(trim(typeFilter));
    const std::string nameLower = toLowerAscii(trim(nameSubstring));
    const bool filterType = !typeLower.empty() && typeLower != "todos";

    for (const auto& r : m_records) {
        if (familyFilter >= 0 && static_cast<int>(r.family) != familyFilter) {
            continue;
        }
        if (filterType && toLowerAscii(r.typeCode) != typeLower) {
            continue;
        }
        if (!nameLower.empty()) {
            std::string hay = toLowerAscii(r.name + " " + r.typeCode + " " + r.seriesOrClass + " " + r.material);
            if (hay.find(nameLower) == std::string::npos) {
                continue;
            }
        }
        out.push_back(r);
    }
    return out;
}

std::vector<std::string> ConductorCatalogManager::getAvailableTypes(int familyFilter) const {
    std::set<std::string> uniqueTypes;
    for (const auto& r : m_records) {
        if (familyFilter >= 0 && static_cast<int>(r.family) != familyFilter) continue;
        if (!r.typeCode.empty()) uniqueTypes.insert(r.typeCode);
    }
    return std::vector<std::string>(uniqueTypes.begin(), uniqueTypes.end());
}

int ConductorCatalogManager::findIndexByName(const std::string& name, int familyFilter) const {
    const std::string target = toLowerAscii(trim(name));
    if (target.empty()) return -1;
    for (size_t i = 0; i < m_records.size(); ++i) {
        if (familyFilter >= 0 && static_cast<int>(m_records[i].family) != familyFilter) continue;
        if (toLowerAscii(trim(m_records[i].name)) == target) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

bool ConductorCatalogManager::upsertRecord(const ConductorRecord& record,
                                           bool allowOverwriteExisting,
                                           std::string& outErrorMsg) {
    if (trim(record.name).empty()) {
        outErrorMsg = "O nome do condutor não pode estar vazio.";
        return false;
    }

    int existingIdx = findIndexByName(record.name, static_cast<int>(record.family));
    if (existingIdx >= 0) {
        if (!allowOverwriteExisting) {
            outErrorMsg = "Já existe um condutor cadastrado com este nome. Digite outro nome para salvar como novo.";
            return false;
        }
        m_records[static_cast<size_t>(existingIdx)] = record;
    } else {
        m_records.push_back(record);
    }

    if (!saveFamily(record.family)) {
        outErrorMsg = "Não foi possível gravar o arquivo CSV do catálogo em: " + getCsvPathForFamily(record.family);
        return false;
    }
    return true;
}

} // namespace LineCalc
