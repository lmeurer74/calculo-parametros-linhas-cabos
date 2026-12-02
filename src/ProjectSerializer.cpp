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
#include "ProjectSerializer.hpp"
#include "ConductorCatalogManager.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <map>
#include <sstream>

namespace LineCalc {

namespace {

std::string xmlEscape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 16);
    for (char c : s) {
        switch (c) {
            case '&':  out += "&amp;"; break;
            case '<':  out += "&lt;"; break;
            case '>':  out += "&gt;"; break;
            case '"':  out += "&quot;"; break;
            case '\'': out += "&apos;"; break;
            default:   out.push_back(c); break;
        }
    }
    return out;
}

std::string xmlUnescape(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '&') {
            if (s.compare(i, 5, "&amp;") == 0)       { out.push_back('&');  i += 4; continue; }
            if (s.compare(i, 4, "&lt;") == 0)        { out.push_back('<');  i += 3; continue; }
            if (s.compare(i, 4, "&gt;") == 0)        { out.push_back('>');  i += 3; continue; }
            if (s.compare(i, 6, "&quot;") == 0)      { out.push_back('"');  i += 5; continue; }
            if (s.compare(i, 6, "&apos;") == 0)      { out.push_back('\''); i += 5; continue; }
        }
        out.push_back(s[i]);
    }
    return out;
}

std::string fmtXmlNum(double v, int prec = 6) {
    std::ostringstream oss;
    oss.imbue(std::locale::classic());
    oss << std::fixed << std::setprecision(prec) << v;
    std::string s = oss.str();
    if (s.find('.') != std::string::npos) {
        while (s.size() > 2 && s.back() == '0' && s[s.size() - 2] != '.') {
            s.pop_back();
        }
    }
    return s;
}

// Extrai todos os pares atributo="valor" de uma tag XML simples
std::map<std::string, std::string> parseXmlAttributes(const std::string& tagContent) {
    std::map<std::string, std::string> attrs;
    size_t i = 0;
    const size_t n = tagContent.size();
    while (i < n) {
        while (i < n && static_cast<unsigned char>(tagContent[i]) <= 32) ++i;
        if (i >= n || tagContent[i] == '/' || tagContent[i] == '>') break;

        size_t keyStart = i;
        while (i < n && tagContent[i] != '=' && static_cast<unsigned char>(tagContent[i]) > 32) ++i;
        std::string key = tagContent.substr(keyStart, i - keyStart);

        while (i < n && static_cast<unsigned char>(tagContent[i]) <= 32) ++i;
        if (i >= n || tagContent[i] != '=') {
            ++i;
            continue;
        }
        ++i; // pula '='
        while (i < n && static_cast<unsigned char>(tagContent[i]) <= 32) ++i;
        if (i >= n || (tagContent[i] != '"' && tagContent[i] != '\'')) continue;

        const char quote = tagContent[i++];
        size_t valStart = i;
        while (i < n && tagContent[i] != quote) ++i;
        std::string val = xmlUnescape(tagContent.substr(valStart, i - valStart));
        if (i < n && tagContent[i] == quote) ++i;

        if (!key.empty()) {
            attrs[key] = val;
        }
    }
    return attrs;
}

std::string getAttr(const std::map<std::string, std::string>& m, const std::string& k, const std::string& def = "") {
    auto it = m.find(k);
    return (it != m.end()) ? it->second : def;
}

double getAttrDbl(const std::map<std::string, std::string>& m, const std::string& k, double def = 0.0) {
    auto it = m.find(k);
    return (it != m.end()) ? ConductorCatalogManager::parseDoubleSafe(it->second, def) : def;
}

int getAttrInt(const std::map<std::string, std::string>& m, const std::string& k, int def = 0) {
    auto it = m.find(k);
    return (it != m.end()) ? ConductorCatalogManager::parseIntSafe(it->second, def) : def;
}

bool getAttrBool(const std::map<std::string, std::string>& m, const std::string& k, bool def = false) {
    auto it = m.find(k);
    if (it == m.end()) return def;
    return (it->second == "1" || it->second == "true" || it->second == "TRUE");
}

} // namespace

#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif

static std::filesystem::path toWinPath(const std::string& utf8Path) {
    return std::filesystem::u8path(utf8Path);
}

#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

bool ProjectSerializer::saveProject(const SystemInput& in,
                                    const std::string& filePath,
                                    std::string& outErrorMsg) {
    std::ofstream ofs(toWinPath(filePath), std::ios::binary | std::ios::trunc);
    if (!ofs.is_open()) {
        outErrorMsg = "Não foi possível criar/gravar o arquivo de projeto em:\n" + filePath;
        return false;
    }

    ofs << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    ofs << "<LineCalcProject format=\"SEPROJ\" version=\"2.0\">\n";
    ofs << "  <General title=\"" << xmlEscape(in.projectTitle) << "\""
        << " frequencyHz=\"" << fmtXmlNum(in.frequencyHz, 3) << "\""
        << " earthResistivityOhmM=\"" << fmtXmlNum(in.earthResistivityOhmM, 3) << "\""
        << " lineLengthKm=\"" << fmtXmlNum(in.lineLengthKm, 4) << "\""
        << " spanLengthM=\"" << fmtXmlNum(in.spanLengthM, 3) << "\""
        << " vBaseKv=\"" << fmtXmlNum(in.vBaseKv, 4) << "\""
        << " sBaseMva=\"" << fmtXmlNum(in.sBaseMva, 4) << "\""
        << " isTransposed=\"" << (in.isTransposed ? "1" : "0") << "\""
        << " earthMethod=\"" << static_cast<int>(in.earthMethod) << "\""
        << " autoCalculateSag=\"" << (in.autoCalculateSag ? "1" : "0") << "\" />\n";

    ofs << "  <Environment"
        << " ambientTempC=\"" << fmtXmlNum(in.ambientTempC, 2) << "\""
        << " galleryAmbientTempC=\"" << fmtXmlNum(in.galleryAmbientTempC, 2) << "\""
        << " operatingTempC=\"" << fmtXmlNum(in.operatingTempC, 2) << "\""
        << " useCustomShieldTemp=\"" << (in.useCustomShieldTemp ? "1" : "0") << "\""
        << " shieldOperatingTempC=\"" << fmtXmlNum(in.shieldOperatingTempC, 2) << "\""
        << " windSpeedMs=\"" << fmtXmlNum(in.windSpeedMs, 3) << "\""
        << " windAngleDeg=\"" << fmtXmlNum(in.windAngleDeg, 2) << "\""
        << " altitudeM=\"" << fmtXmlNum(in.altitudeM, 2) << "\""
        << " solarRadiationWm2=\"" << fmtXmlNum(in.solarRadiationWm2, 2) << "\""
        << " windPressureKgM2=\"" << fmtXmlNum(in.windPressureKgM2, 2) << "\""
        << " iceThicknessMm=\"" << fmtXmlNum(in.iceThicknessMm, 2) << "\" />\n";

    ofs << "  <ThermalAndShortCircuit"
        << " soilThermalResistivityKmW=\"" << fmtXmlNum(in.soilThermalResistivityKmW, 3) << "\""
        << " conduitInnerDiamMm=\"" << fmtXmlNum(in.conduitInnerDiamMm, 2) << "\""
        << " conduitOuterDiamMm=\"" << fmtXmlNum(in.conduitOuterDiamMm, 2) << "\""
        << " conduitThermalResKmW=\"" << fmtXmlNum(in.conduitThermalResKmW, 3) << "\""
        << " skinFactorKs=\"" << fmtXmlNum(in.skinFactorKs, 4) << "\""
        << " proximityFactorKp=\"" << fmtXmlNum(in.proximityFactorKp, 4) << "\""
        << " forceDielectricLosses=\"" << (in.forceDielectricLosses ? "1" : "0") << "\""
        << " overrideThermalResistances=\"" << (in.overrideThermalResistances ? "1" : "0") << "\""
        << " manualT1KmW=\"" << fmtXmlNum(in.manualT1KmW, 4) << "\""
        << " manualT3KmW=\"" << fmtXmlNum(in.manualT3KmW, 4) << "\""
        << " manualT4KmW=\"" << fmtXmlNum(in.manualT4KmW, 4) << "\""
        << " manualLambda1=\"" << fmtXmlNum(in.manualLambda1, 5) << "\""
        << " faultDurationS=\"" << fmtXmlNum(in.faultDurationS, 4) << "\" />\n";

    ofs << "  <Conductors count=\"" << in.rows.size() << "\">\n";
    for (const auto& r : in.rows) {
        const auto& c = r.cable;
        ofs << "    <Row"
            << " circuitId=\"" << r.circuitId << "\""
            << " role=\"" << static_cast<int>(r.role) << "\""
            << " installation=\"" << static_cast<int>(r.installation) << "\""
            << " grounding=\"" << static_cast<int>(r.grounding) << "\""
            << " x_m=\"" << fmtXmlNum(r.x_m, 4) << "\""
            << " y_m=\"" << fmtXmlNum(r.y_m, 4) << "\""
            << " sag_m=\"" << fmtXmlNum(r.sagOrMidSpan_m, 4) << "\""
            << " tensileKgf=\"" << fmtXmlNum(r.tensileLoadKgf, 2) << "\""
            << " numSub=\"" << r.numSubconductors << "\""
            << " bundleSpacing_m=\"" << fmtXmlNum(r.bundleSpacing_m, 4) << "\""
            << " bundleAngle_deg=\"" << fmtXmlNum(r.bundleAngle_deg, 2) << "\""
            << " bundleArrangement=\"" << static_cast<int>(r.bundleArrangement) << "\""
            << " family=\"" << static_cast<int>(c.family) << "\""
            << " typeCode=\"" << xmlEscape(c.typeCode) << "\""
            << " seriesOrClass=\"" << xmlEscape(c.seriesOrClass) << "\""
            << " name=\"" << xmlEscape(c.name) << "\""
            << " material=\"" << xmlEscape(c.material) << "\""
            << " totalAreaMm2=\"" << fmtXmlNum(c.totalAreaMm2, 3) << "\""
            << " conductingAreaMm2=\"" << fmtXmlNum(c.conductingAreaMm2, 3) << "\""
            << " stranding=\"" << xmlEscape(c.stranding) << "\""
            << " numConductingStrands=\"" << c.numConductingStrands << "\""
            << " strandDiameterMm=\"" << fmtXmlNum(c.strandDiameterMm, 4) << "\""
            << " conductorDiameterMm=\"" << fmtXmlNum(c.conductorDiameterMm, 4) << "\""
            << " weightKgPerM=\"" << fmtXmlNum(c.weightKgPerM, 5) << "\""
            << " rDc20OhmKm=\"" << fmtXmlNum(c.rDc20OhmKm, 6) << "\""
            << " gmrMm=\"" << fmtXmlNum(c.gmrMm, 4) << "\""
            << " alpha20PerC=\"" << fmtXmlNum(c.alpha20PerC, 6) << "\""
            << " skinRatioTD=\"" << fmtXmlNum(c.skinRatioTD, 4) << "\""
            << " catalogAmpacityA=\"" << fmtXmlNum(c.catalogAmpacityA, 2) << "\""
            << " emissivity=\"" << fmtXmlNum(c.emissivity, 3) << "\""
            << " solarAbsorptivity=\"" << fmtXmlNum(c.solarAbsorptivity, 3) << "\""
            << " maxOpTempC=\"" << fmtXmlNum(c.maxOpTempC, 2) << "\""
            << " maxShortCircuitTempC=\"" << fmtXmlNum(c.maxShortCircuitTempC, 2) << "\""
            << " insulationMaterial=\"" << xmlEscape(c.insulationMaterial) << "\""
            << " semiCondInnerMm=\"" << fmtXmlNum(c.semiCondInnerMm, 3) << "\""
            << " insulationThicknessMm=\"" << fmtXmlNum(c.insulationThicknessMm, 3) << "\""
            << " semiCondOuterMm=\"" << fmtXmlNum(c.semiCondOuterMm, 3) << "\""
            << " diameterOverInsulationMm=\"" << fmtXmlNum(c.diameterOverInsulationMm, 3) << "\""
            << " relativePermittivity=\"" << fmtXmlNum(c.relativePermittivity, 3) << "\""
            << " tanDelta=\"" << fmtXmlNum(c.tanDelta, 5) << "\""
            << " thermalResInsulationKmW=\"" << fmtXmlNum(c.thermalResInsulationKmW, 3) << "\""
            << " shieldType=\"" << static_cast<int>(c.shieldType) << "\""
            << " shieldMaterial=\"" << xmlEscape(c.shieldMaterial) << "\""
            << " numShieldWires=\"" << c.numShieldWires << "\""
            << " shieldWireDiameterMm=\"" << fmtXmlNum(c.shieldWireDiameterMm, 4) << "\""
            << " shieldTapeThicknessMm=\"" << fmtXmlNum(c.shieldTapeThicknessMm, 4) << "\""
            << " shieldTapeOverlapPct=\"" << fmtXmlNum(c.shieldTapeOverlapPct, 2) << "\""
            << " outerJacketMaterial=\"" << xmlEscape(c.outerJacketMaterial) << "\""
            << " outerJacketThicknessMm=\"" << fmtXmlNum(c.outerJacketThicknessMm, 3) << "\""
            << " thermalResJacketKmW=\"" << fmtXmlNum(c.thermalResJacketKmW, 3) << "\""
            << " overallDiameterMm=\"" << fmtXmlNum(c.overallDiameterMm, 3) << "\" />\n";
    }
    ofs << "  </Conductors>\n";
    ofs << "</LineCalcProject>\n";

    if (!ofs.good()) {
        outErrorMsg = "Erro de E/S ao finalizar a gravação do arquivo de projeto.";
        return false;
    }
    return true;
}

bool ProjectSerializer::loadProject(const std::string& filePath,
                                    SystemInput& outInput,
                                    std::string& outErrorMsg) {
    std::ifstream ifs(toWinPath(filePath), std::ios::binary);
    if (!ifs.is_open()) {
        outErrorMsg = "Não foi possível abrir o arquivo de projeto:\n" + filePath;
        return false;
    }

    std::ostringstream ss;
    ss << ifs.rdbuf();
    const std::string content = ss.str();

    if (content.find("<LineCalcProject") == std::string::npos) {
        outErrorMsg = "O arquivo selecionado não é um projeto válido (.seproj) do aplicativo.";
        return false;
    }

    SystemInput loaded;
    loaded.rows.clear();

    size_t pos = 0;
    while (true) {
        size_t lt = content.find('<', pos);
        if (lt == std::string::npos) break;
        size_t gt = content.find('>', lt + 1);
        if (gt == std::string::npos) break;

        std::string inside = content.substr(lt + 1, gt - lt - 1);
        pos = gt + 1;

        if (inside.empty() || inside[0] == '?' || inside[0] == '!' || inside[0] == '/') {
            continue;
        }

        // Extrai o nome da tag
        size_t nameEnd = 0;
        while (nameEnd < inside.size() && static_cast<unsigned char>(inside[nameEnd]) > 32 &&
               inside[nameEnd] != '/') {
            ++nameEnd;
        }
        std::string tagName = inside.substr(0, nameEnd);
        std::string attrPart = (nameEnd < inside.size()) ? inside.substr(nameEnd) : "";
        auto attrs = parseXmlAttributes(attrPart);

        if (tagName == "General") {
            loaded.projectTitle = getAttr(attrs, "title", loaded.projectTitle);
            loaded.frequencyHz = getAttrDbl(attrs, "frequencyHz", 60.0);
            loaded.earthResistivityOhmM = getAttrDbl(attrs, "earthResistivityOhmM", 100.0);
            loaded.lineLengthKm = getAttrDbl(attrs, "lineLengthKm", 50.0);
            loaded.spanLengthM = getAttrDbl(attrs, "spanLengthM", 300.0);
            loaded.vBaseKv = getAttrDbl(attrs, "vBaseKv", 138.0);
            loaded.sBaseMva = getAttrDbl(attrs, "sBaseMva", 100.0);
            loaded.isTransposed = getAttrBool(attrs, "isTransposed", true);
            loaded.earthMethod = (getAttrInt(attrs, "earthMethod", 0) == 1)
                               ? EarthReturnMethod::ModifiedCarson
                               : EarthReturnMethod::DubantonDeri;
            loaded.autoCalculateSag = getAttrBool(attrs, "autoCalculateSag", false);
        } else if (tagName == "Environment") {
            loaded.ambientTempC = getAttrDbl(attrs, "ambientTempC", 30.0);
            loaded.galleryAmbientTempC = getAttrDbl(attrs, "galleryAmbientTempC", 35.0);
            loaded.operatingTempC = getAttrDbl(attrs, "operatingTempC", 75.0);
            loaded.useCustomShieldTemp = getAttrBool(attrs, "useCustomShieldTemp", false);
            loaded.shieldOperatingTempC = getAttrDbl(attrs, "shieldOperatingTempC", 70.0);
            loaded.windSpeedMs = getAttrDbl(attrs, "windSpeedMs", 1.0);
            loaded.windAngleDeg = getAttrDbl(attrs, "windAngleDeg", 90.0);
            loaded.altitudeM = getAttrDbl(attrs, "altitudeM", 500.0);
            loaded.solarRadiationWm2 = getAttrDbl(attrs, "solarRadiationWm2", 1000.0);
            loaded.windPressureKgM2 = getAttrDbl(attrs, "windPressureKgM2", 45.0);
            loaded.iceThicknessMm = getAttrDbl(attrs, "iceThicknessMm", 0.0);
        } else if (tagName == "ThermalAndShortCircuit") {
            loaded.soilThermalResistivityKmW = getAttrDbl(attrs, "soilThermalResistivityKmW", 1.2);
            loaded.conduitInnerDiamMm = getAttrDbl(attrs, "conduitInnerDiamMm", 125.0);
            loaded.conduitOuterDiamMm = getAttrDbl(attrs, "conduitOuterDiamMm", 140.0);
            loaded.conduitThermalResKmW = getAttrDbl(attrs, "conduitThermalResKmW", 6.0);
            loaded.skinFactorKs = getAttrDbl(attrs, "skinFactorKs", 1.0);
            loaded.proximityFactorKp = getAttrDbl(attrs, "proximityFactorKp", 1.0);
            loaded.forceDielectricLosses = getAttrBool(attrs, "forceDielectricLosses", false);
            loaded.overrideThermalResistances = getAttrBool(attrs, "overrideThermalResistances", false);
            loaded.manualT1KmW = getAttrDbl(attrs, "manualT1KmW", 0.5);
            loaded.manualT3KmW = getAttrDbl(attrs, "manualT3KmW", 0.15);
            loaded.manualT4KmW = getAttrDbl(attrs, "manualT4KmW", 1.1);
            loaded.manualLambda1 = getAttrDbl(attrs, "manualLambda1", 0.05);
            loaded.faultDurationS = getAttrDbl(attrs, "faultDurationS", 0.5);
        } else if (tagName == "Row") {
            ConductorRowInput r;
            r.circuitId = getAttrInt(attrs, "circuitId", 1);
            r.role = static_cast<ConductorRole>(std::clamp(getAttrInt(attrs, "role", 0), 0, 5));
            r.installation = static_cast<InstallationMethod>(std::clamp(getAttrInt(attrs, "installation", 0), 0, 4));
            r.grounding = static_cast<GroundingMode>(std::clamp(getAttrInt(attrs, "grounding", 0), 0, 1));
            r.x_m = getAttrDbl(attrs, "x_m", 0.0);
            r.y_m = getAttrDbl(attrs, "y_m", 10.0);
            r.sagOrMidSpan_m = getAttrDbl(attrs, "sag_m", 0.0);
            r.tensileLoadKgf = getAttrDbl(attrs, "tensileKgf", 1200.0);
            r.numSubconductors = std::max(1, getAttrInt(attrs, "numSub", 1));
            r.bundleSpacing_m = getAttrDbl(attrs, "bundleSpacing_m", 0.45);
            r.bundleAngle_deg = getAttrDbl(attrs, "bundleAngle_deg", 0.0);
            r.bundleArrangement = static_cast<BundleArrangement>(std::clamp(getAttrInt(attrs, "bundleArrangement", 0), 0, 4));

            auto& c = r.cable;
            c.family = static_cast<CableFamily>(std::clamp(getAttrInt(attrs, "family", 0), 0, 2));
            c.typeCode = getAttr(attrs, "typeCode", "CAA");
            c.seriesOrClass = getAttr(attrs, "seriesOrClass", "KCMIL");
            c.name = getAttr(attrs, "name", "Condutor");
            c.material = getAttr(attrs, "material", "ACSR_Al_Aco");
            c.totalAreaMm2 = getAttrDbl(attrs, "totalAreaMm2", 100.0);
            c.conductingAreaMm2 = getAttrDbl(attrs, "conductingAreaMm2", c.totalAreaMm2);
            c.stranding = getAttr(attrs, "stranding", "7");
            c.numConductingStrands = getAttrInt(attrs, "numConductingStrands", 7);
            c.strandDiameterMm = getAttrDbl(attrs, "strandDiameterMm", 0.0);
            c.conductorDiameterMm = getAttrDbl(attrs, "conductorDiameterMm", 10.0);
            c.weightKgPerM = getAttrDbl(attrs, "weightKgPerM", 0.5);
            c.rDc20OhmKm = getAttrDbl(attrs, "rDc20OhmKm", 0.2);
            c.gmrMm = getAttrDbl(attrs, "gmrMm", 0.0);
            c.alpha20PerC = getAttrDbl(attrs, "alpha20PerC", 0.00403);
            c.skinRatioTD = getAttrDbl(attrs, "skinRatioTD", 0.5);
            c.catalogAmpacityA = getAttrDbl(attrs, "catalogAmpacityA", 0.0);
            c.emissivity = getAttrDbl(attrs, "emissivity", 0.5);
            c.solarAbsorptivity = getAttrDbl(attrs, "solarAbsorptivity", 0.5);
            c.maxOpTempC = getAttrDbl(attrs, "maxOpTempC", 75.0);
            c.maxShortCircuitTempC = getAttrDbl(attrs, "maxShortCircuitTempC", 200.0);

            c.insulationMaterial = getAttr(attrs, "insulationMaterial", "Nenhuma");
            c.semiCondInnerMm = getAttrDbl(attrs, "semiCondInnerMm", 0.0);
            c.insulationThicknessMm = getAttrDbl(attrs, "insulationThicknessMm", 0.0);
            c.semiCondOuterMm = getAttrDbl(attrs, "semiCondOuterMm", 0.0);
            c.diameterOverInsulationMm = getAttrDbl(attrs, "diameterOverInsulationMm", 0.0);
            c.relativePermittivity = getAttrDbl(attrs, "relativePermittivity", 2.5);
            c.tanDelta = getAttrDbl(attrs, "tanDelta", 0.001);
            c.thermalResInsulationKmW = getAttrDbl(attrs, "thermalResInsulationKmW", 3.5);

            c.shieldType = static_cast<ShieldType>(std::clamp(getAttrInt(attrs, "shieldType", 0), 0, 2));
            c.shieldMaterial = getAttr(attrs, "shieldMaterial", "Cobre");
            c.numShieldWires = getAttrInt(attrs, "numShieldWires", 0);
            c.shieldWireDiameterMm = getAttrDbl(attrs, "shieldWireDiameterMm", 0.0);
            c.shieldTapeThicknessMm = getAttrDbl(attrs, "shieldTapeThicknessMm", 0.0);
            c.shieldTapeOverlapPct = getAttrDbl(attrs, "shieldTapeOverlapPct", 15.0);
            c.outerJacketMaterial = getAttr(attrs, "outerJacketMaterial", "PE");
            c.outerJacketThicknessMm = getAttrDbl(attrs, "outerJacketThicknessMm", 0.0);
            c.thermalResJacketKmW = getAttrDbl(attrs, "thermalResJacketKmW", 3.5);
            c.overallDiameterMm = getAttrDbl(attrs, "overallDiameterMm", c.conductorDiameterMm);

            loaded.rows.push_back(std::move(r));
        }
    }

    if (loaded.rows.empty()) {
        outErrorMsg = "O arquivo de projeto não contém nenhum condutor cadastrado na grade.";
        return false;
    }

    outInput = std::move(loaded);
    return true;
}

} // namespace LineCalc
