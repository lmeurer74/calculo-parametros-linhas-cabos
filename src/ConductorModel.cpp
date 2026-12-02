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
#include "ConductorModel.hpp"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace LineCalc {

double ConductorModel::defaultAlpha20ForMaterial(const std::string& mat) {
    if (mat.find("ACSR") != std::string::npos || mat.find("CAA") != std::string::npos ||
        mat.find("1350") != std::string::npos || mat == "CA") return 0.00403;
    if (mat.find("1120") != std::string::npos) return 0.00390;
    if (mat.find("Cobre") != std::string::npos || mat == "CC") return 0.00393;
    if (mat.find("6201") != std::string::npos || mat == "CAL") return 0.00347;
    if (mat.find("Alumoweld") != std::string::npos || mat == "AW" || mat == "OPGW") return 0.00360;
    if (mat.find("Aco") != std::string::npos || mat.find("Aço") != std::string::npos || mat == "EHS") return 0.00450;
    if (mat.find("Chumbo") != std::string::npos) return 0.00400;
    return 0.00403; // Alumínio 1350 (CA / CAA)
}

double ConductorModel::resistivity20ForMaterial(const std::string& mat) {
    if (mat.find("ACSR") != std::string::npos || mat.find("CAA") != std::string::npos ||
        mat.find("1350") != std::string::npos || mat == "CA") return 2.8264e-8;
    if (mat.find("1120") != std::string::npos) return 2.9300e-8;
    if (mat.find("Cobre") != std::string::npos || mat == "CC") return 1.7241e-8;
    if (mat.find("6201") != std::string::npos || mat == "CAL") return 3.2530e-8;
    if (mat.find("Alumoweld") != std::string::npos || mat == "AW" || mat == "OPGW") return 8.6200e-8;
    if (mat.find("Aco") != std::string::npos || mat.find("Aço") != std::string::npos || mat == "EHS") return 1.9200e-7;
    if (mat.find("Chumbo") != std::string::npos) return 2.1400e-7;
    return 2.8264e-8; // Alumínio 1350 (61% IACS)
}

double ConductorModel::calculateAnalyticalSkinTD(const ConductorRecord& rec) {
    if (rec.material.find("ACSR") != std::string::npos || rec.typeCode.find("CAA") != std::string::npos ||
        rec.typeCode == "OPGW") {
        // Estima diâmetro interno da alma de aço pela diferença de seções ou formação
        double dOuter = rec.conductorDiameterMm;
        if (dOuter > 0.0 && rec.totalAreaMm2 > rec.conductingAreaMm2 && rec.conductingAreaMm2 > 0.0) {
            double steelArea = rec.totalAreaMm2 - rec.conductingAreaMm2;
            // Fator de enchimento típico de encordoamento ~ 0.78
            double dInner = std::sqrt((4.0 * steelArea) / (Constants::PI * 0.78));
            if (dInner > 0.0 && dInner < dOuter * 0.90) {
                return std::clamp(0.5 * (1.0 - dInner / dOuter), 0.10, 0.50);
            }
        }
        return 0.35; // Valor médio representativo para cabos CAA
    }
    return 0.5; // Condutor homogêneo maciço ou encordoado sem alma ferromagnética
}

double ConductorModel::calculateAnalyticalGmrMm(const ConductorRecord& rec) {
    const double R = 0.5 * rec.conductorDiameterMm;
    if (R <= 0.0) return 1.0;

    // Se o cabo for compactado (comum em cabos protegidos NBR 11873 e isolados NBR 7287)
    if (rec.stranding.find("compact") != std::string::npos ||
        rec.family == CableFamily::CoveredCompact ||
        rec.family == CableFamily::InsulatedUnderground) {
        return 0.7680 * R;
    }

    int m = rec.numConductingStrands;
    if (m <= 1) {
        return std::exp(-0.25) * R; // 0.7788 * R (condutor sólido)
    }

    // Para cabos CAA (ACSR), constrói as coordenadas dos fios de alumínio nas coroas externas
    if ((rec.material.find("ACSR") != std::string::npos || rec.typeCode.find("CAA") != std::string::npos) &&
        rec.strandDiameterMm > 0.0 && m >= 6) {
        const double rWire = 0.5 * rec.strandDiameterMm;
        const double rSelf = 0.7788 * rWire;

        // Distribui os m fios em camadas concêntricas de fora para dentro a partir de R - rWire
        std::vector<std::pair<double, double>> coords;
        int remaining = m;
        double currentLayerR = R - rWire;
        while (remaining > 0 && currentLayerR > 0.5 * rWire) {
            int countInLayer = remaining;
            // Em camadas múltiplas (ex: 26, 30, 54 fios), a camada externa comporta aprox. pi / asin(rWire/layerR)
            int maxCap = std::max(6, static_cast<int>(std::round(Constants::PI * currentLayerR / rWire)));
            if (remaining > maxCap + 3) {
                countInLayer = maxCap;
            }
            for (int k = 0; k < countInLayer; ++k) {
                double ang = 2.0 * Constants::PI * static_cast<double>(k) / static_cast<double>(countInLayer);
                coords.emplace_back(currentLayerR * std::cos(ang), currentLayerR * std::sin(ang));
            }
            remaining -= countInLayer;
            currentLayerR -= 2.0 * rWire;
        }

        if (!coords.empty()) {
            double sumLn = 0.0;
            const size_t nW = coords.size();
            for (size_t i = 0; i < nW; ++i) {
                for (size_t j = 0; j < nW; ++j) {
                    if (i == j) {
                        sumLn += std::log(rSelf);
                    } else {
                        double dx = coords[i].first - coords[j].first;
                        double dy = coords[i].second - coords[j].second;
                        sumLn += 0.5 * std::log(dx * dx + dy * dy);
                    }
                }
            }
            return std::exp(sumLn / static_cast<double>(nW * nW));
        }
    }

    // Relações exatas deduzidas do produto das m² distâncias para encordoamentos concêntricos normais
    if (m == 3)  return 0.6778 * R;
    if (m == 7)  return 0.7257 * R;
    if (m == 12) return 0.7420 * R;
    if (m == 19) return 0.7577 * R;
    if (m == 37) return 0.7678 * R;
    if (m == 61) return 0.7722 * R;
    if (m == 91) return 0.7745 * R;
    if (m >= 127) return 0.7756 * R;

    // Interpolação suave para outras quantidades de fios
    double ratio = 0.7788 - 0.37 / static_cast<double>(m);
    return std::clamp(ratio, 0.68, 0.7788) * R;
}

void ConductorModel::resolveMissingParameters(ConductorRecord& rec,
                                              bool& outGmrCalculated,
                                              bool& outSkinCalculated,
                                              std::vector<std::string>& notes) {
    outGmrCalculated = false;
    outSkinCalculated = false;

    if (rec.alpha20PerC <= 0.0) {
        rec.alpha20PerC = defaultAlpha20ForMaterial(rec.material);
        std::ostringstream oss;
        oss.imbue(std::locale::classic());
        oss.precision(5);
        oss << std::fixed << "Condutor '" << rec.name << "': Alpha20 não informado (0) -> adotado "
            << rec.alpha20PerC << " /°C pelo material (" << rec.material << ").";
        notes.push_back(oss.str());
    }

    if (rec.conductingAreaMm2 <= 0.0) {
        if (rec.totalAreaMm2 > 0.0) {
            rec.conductingAreaMm2 = rec.totalAreaMm2;
        } else if (rec.rDc20OhmKm > 0.0) {
            // Estima seção condutora efetiva pela resistência CC a 20°C e resistividade do material (fator de encordoamento 1,02)
            double rho20 = resistivity20ForMaterial(rec.material);
            rec.conductingAreaMm2 = (rho20 * 1.02 / (rec.rDc20OhmKm * 1.0e-3)) * 1.0e6;
            rec.totalAreaMm2 = rec.conductingAreaMm2;
            std::ostringstream oss;
            oss.imbue(std::locale::classic());
            oss.precision(2);
            oss << std::fixed << "Condutor '" << rec.name << "': Seção condutora estimada a partir de Rcc(20°C) e material = "
                << rec.conductingAreaMm2 << " mm².";
            notes.push_back(oss.str());
        } else if (rec.conductorDiameterMm > 0.0) {
            double fillFactor = (rec.family == CableFamily::BareOverhead) ? 0.75 : 0.88;
            rec.conductingAreaMm2 = fillFactor * (Constants::PI * rec.conductorDiameterMm * rec.conductorDiameterMm / 4.0);
            rec.totalAreaMm2 = rec.conductingAreaMm2;
            std::ostringstream oss;
            oss.imbue(std::locale::classic());
            oss.precision(2);
            oss << std::fixed << "Condutor '" << rec.name << "': Seção condutora estimada pelo diâmetro metálico = "
                << rec.conductingAreaMm2 << " mm².";
            notes.push_back(oss.str());
        }
    } else if (rec.totalAreaMm2 <= 0.0) {
        rec.totalAreaMm2 = rec.conductingAreaMm2;
    }

    if (rec.conductorDiameterMm <= 0.0 && rec.totalAreaMm2 > 0.0) {
        // Estima diâmetro metálico considerando fator de encordoamento/compactação
        double fillFactor = (rec.family == CableFamily::BareOverhead) ? 0.75 : 0.88;
        rec.conductorDiameterMm = std::sqrt((4.0 * rec.totalAreaMm2) / (Constants::PI * fillFactor));
        notes.push_back("Condutor '" + rec.name + "': Diâmetro metálico estimado automaticamente a partir da seção.");
    }

    if (rec.rDc20OhmKm <= 0.0 && rec.conductingAreaMm2 > 0.0) {
        double rho20 = resistivity20ForMaterial(rec.material);
        // Fator de espiralamento típico 1.02 (NBR 11301 Tabela 2)
        rec.rDc20OhmKm = (rho20 * 1.02 / (rec.conductingAreaMm2 * 1.0e-6)) * 1000.0;
        notes.push_back("Condutor '" + rec.name + "': Rcc a 20°C calculada pela resistividade e seção condutora.");
    }

    if (rec.skinRatioTD <= 0.0) {
        rec.skinRatioTD = calculateAnalyticalSkinTD(rec);
        outSkinCalculated = true;
    }

    if (rec.weightKgPerM <= 0.0 && rec.totalAreaMm2 > 0.0) {
        // Estima massa linear [kg/m] pela densidade metálica típica caso condutor tenha sido inserido manualmente
        double densKgPerMm2M = 0.002703; // Alumínio (~2,703 g/cm³)
        if (rec.material.find("Cobre") != std::string::npos || rec.material == "CC") densKgPerMm2M = 0.008890;
        else if (rec.material.find("ACSR") != std::string::npos || rec.material.find("CAA") != std::string::npos) densKgPerMm2M = 0.003450;
        else if (rec.material.find("Alumoweld") != std::string::npos || rec.material == "AW" || rec.material == "OPGW") densKgPerMm2M = 0.006590;
        else if (rec.material.find("Aco") != std::string::npos || rec.material.find("Aço") != std::string::npos) densKgPerMm2M = 0.007780;
        rec.weightKgPerM = rec.totalAreaMm2 * densKgPerMm2M * 1.02;
        if (rec.overallDiameterMm > rec.conductorDiameterMm + 0.5) {
            double polyAreaMm2 = (Constants::PI / 4.0) *
                                 (rec.overallDiameterMm * rec.overallDiameterMm - rec.conductorDiameterMm * rec.conductorDiameterMm);
            rec.weightKgPerM += polyAreaMm2 * 0.00095;
        }
        std::ostringstream oss;
        oss.imbue(std::locale::classic());
        oss.precision(3);
        oss << std::fixed << "Condutor '" << rec.name << "': Peso linear estimado automaticamente pela seção e material = "
            << rec.weightKgPerM << " kg/m.";
        notes.push_back(oss.str());
    }

    if (rec.gmrMm <= 0.0) {
        rec.gmrMm = calculateAnalyticalGmrMm(rec);
        outGmrCalculated = true;
        std::ostringstream oss;
        oss.precision(3);
        oss << std::fixed << "Condutor '" << rec.name << "': GMR não informado (0) -> calculado analiticamente = "
            << rec.gmrMm << " mm.";
        notes.push_back(oss.str());
    }

    // Resolução automática de camadas concêntricas de isolação / cobertura
    if (rec.family == CableFamily::CoveredCompact) {
        if (rec.overallDiameterMm <= 0.0) {
            rec.overallDiameterMm = rec.conductorDiameterMm + 2.0 * rec.insulationThicknessMm;
        }
        rec.diameterOverInsulationMm = rec.overallDiameterMm;
    } else if (rec.family == CableFamily::InsulatedUnderground) {
        if (rec.diameterOverInsulationMm <= 0.0) {
            rec.diameterOverInsulationMm = rec.conductorDiameterMm +
                2.0 * (rec.semiCondInnerMm + rec.insulationThicknessMm + rec.semiCondOuterMm);
        }
        if (rec.overallDiameterMm <= 0.0) {
            double shieldRadial = (rec.shieldType == ShieldType::TapeShield)
                                ? rec.shieldTapeThicknessMm
                                : rec.shieldWireDiameterMm;
            rec.overallDiameterMm = rec.diameterOverInsulationMm +
                2.0 * (shieldRadial + rec.outerJacketThicknessMm);
        }
    } else {
        if (rec.overallDiameterMm <= 0.0) {
            rec.overallDiameterMm = rec.conductorDiameterMm;
        }
    }
}

double ConductorModel::calculateRdcAtTemp(double rDc20OhmKm, double alpha20, double tempC) {
    return rDc20OhmKm * (1.0 + alpha20 * (tempC - 20.0));
}

void ConductorModel::calculateSkinAndProximity(const ConductorRecord& rec,
                                               double rDcTempOhmKm,
                                               double freqHz,
                                               double spacingM,
                                               double ksUser,
                                               double kpUser,
                                               bool includeProximity,
                                               double& outYs,
                                               double& outYp) {
    outYs = 0.0;
    outYp = 0.0;
    if (rDcTempOhmKm <= 1.0e-12 || freqHz <= 0.0) return;

    const double rDcOhmM = rDcTempOhmKm / 1000.0;

    // Ajuste geométrico de ks para condutores tubulares ocos (como CAA/OPGW onde Skin_TD < 0.5)
    double effectiveKs = (ksUser > 0.0) ? ksUser : 1.0;
    if (rec.skinRatioTD > 0.0 && rec.skinRatioTD < 0.499) {
        // Relação diâmetro interno / externo: d/D = 1 - 2*(T/D)
        double q = std::clamp(1.0 - 2.0 * rec.skinRatioTD, 0.0, 0.95);
        double num = (1.0 - q) * (1.0 + 2.0 * q) * (1.0 + 2.0 * q);
        double den = (1.0 + q) * (1.0 + q) * (1.0 + q);
        effectiveKs *= (num / den);
    }

    // Efeito pelicular polinomial IEC 60287 / NBR 11301 Seção 5.3
    const double xs2 = (8.0 * Constants::PI * freqHz * effectiveKs * 1.0e-7) / rDcOhmM;
    const double xs = std::sqrt(std::max(0.0, xs2));
    if (xs <= 2.8) {
        const double xs4 = xs2 * xs2;
        outYs = xs4 / (192.0 + 0.8 * xs4);
    } else if (xs <= 3.8) {
        outYs = -0.136 - 0.0177 * xs + 0.0563 * xs2;
    } else {
        outYs = 0.354 * xs - 0.733;
    }

    // Efeito de proximidade IEC 60287 / NBR 11301 Seção 5.4 (relevante para cabos subterrâneos próximos)
    if (includeProximity && spacingM > 1.0e-4 && rec.conductorDiameterMm > 0.0) {
        const double dcM = rec.conductorDiameterMm * 1.0e-3;
        const double ratio = dcM / spacingM;
        if (ratio > 0.01 && ratio < 1.0) {
            const double effectiveKp = (kpUser > 0.0) ? kpUser : 1.0;
            const double xp2 = (8.0 * Constants::PI * freqHz * effectiveKp * 1.0e-7) / rDcOhmM;
            const double xp4 = xp2 * xp2;
            const double fXp = xp4 / (192.0 + 0.8 * xp4);
            outYp = fXp * (ratio * ratio) * (0.312 * (ratio * ratio) + 1.18 / (fXp + 0.27));
        }
    }
}

double ConductorModel::calculateRacAtTemp(const ConductorRecord& rec,
                                          double tempC,
                                          double freqHz,
                                          double spacingM,
                                          double ksUser,
                                          double kpUser,
                                          bool includeProximity,
                                          double* outYs,
                                          double* outYp) {
    const double rDc = calculateRdcAtTemp(rec.rDc20OhmKm, rec.alpha20PerC, tempC);
    double ys = 0.0, yp = 0.0;
    calculateSkinAndProximity(rec, rDc, freqHz, spacingM, ksUser, kpUser, includeProximity, ys, yp);
    if (outYs) *outYs = ys;
    if (outYp) *outYp = yp;
    return rDc * (1.0 + ys + yp);
}

double ConductorModel::resolveShieldTemperature(const SystemInput& sys) {
    if (sys.useCustomShieldTemp) {
        return sys.shieldOperatingTempC;
    }
    // Padrão NBR 11301 / Parâmetros de Cabos - Parte 2: queda térmica na isolação -> 75% da elevação
    return sys.ambientTempC + 0.75 * (sys.operatingTempC - sys.ambientTempC);
}

void ConductorModel::calculateShieldParameters(const ConductorRecord& rec,
                                               double shieldTempC,
                                               double& outShieldResOhmKm,
                                               double& outShieldGmrMm,
                                               double& outCouplingRadiusMm) {
    outShieldResOhmKm = 0.0;
    outShieldGmrMm = 1.0;
    outCouplingRadiusMm = 1.0;

    if (rec.family != CableFamily::InsulatedUnderground || rec.shieldType == ShieldType::None) {
        return;
    }

    const double rho20 = resistivity20ForMaterial(rec.shieldMaterial);
    const double alpha20 = defaultAlpha20ForMaterial(rec.shieldMaterial);
    const double rhoTemp = rho20 * (1.0 + alpha20 * (shieldTempC - 20.0));
    const double Di = rec.diameterOverInsulationMm;

    if (rec.shieldType == ShieldType::ConcentricNeutral) {
        const int k = std::max(1, rec.numShieldWires);
        const double ds = std::max(0.2, rec.shieldWireDiameterMm); // [mm]
        const double Rb = 0.5 * Di + 0.5 * ds;                     // Raio até o centro dos fios [mm]
        const double gmrWire = 0.7788 * (0.5 * ds);                // GMR individual do fio sólido [mm]

        // GMR_cn = (GMR_fio * k * Rb^(k-1))^(1/k) = Rb * (k * GMR_fio / Rb)^(1/k) (estável para qualquer k)
        outShieldGmrMm = Rb * std::pow((static_cast<double>(k) * gmrWire) / Rb, 1.0 / static_cast<double>(k));
        outCouplingRadiusMm = Rb;

        // Resistência equivalente da coroa de k fios em paralelo (incluindo passo helicoidal ~ 1.02)
        const double wireAreaMm2 = Constants::PI * ds * ds / 4.0;
        const double rSingleWireOhmKm = (rhoTemp * 1.02 / (wireAreaMm2 * 1.0e-6)) * 1000.0;
        outShieldResOhmKm = rSingleWireOhmKm / static_cast<double>(k);
    } else if (rec.shieldType == ShieldType::TapeShield) {
        const double T = std::max(0.02, rec.shieldTapeThicknessMm); // Espessura da fita [mm]
        const double dsOuter = Di + 2.0 * T;                        // Diâmetro externo sobre a fita [mm]

        // GMR da casca cilíndrica fina coincide com o raio médio da fita (Parâmetros de Cabos - Parte 2, Seção 3.1)
        outShieldGmrMm = 0.5 * (dsOuter - T);
        outCouplingRadiusMm = outShieldGmrMm;

        // Conversão rigorosa SI da fórmula de Kersting (com ajuste suave caso sobreposição difira de 15%)
        const double overlapScale = (1.0 + 0.15) / (1.0 + std::max(0.0, rec.shieldTapeOverlapPct) / 100.0);
        outShieldResOhmKm = ((4.2635e8 * rhoTemp) / (dsOuter * T)) * overlapScale;
    }
}

double ConductorModel::calculateInsulatedCableCapacitanceFm(const ConductorRecord& rec) {
    const double rc = 0.5 * rec.conductorDiameterMm;
    if (rc <= 0.0) return 0.0;
    const double epsR = std::max(1.0, rec.relativePermittivity);

    if (rec.shieldType == ShieldType::ConcentricNeutral) {
        const int k = std::max(1, rec.numShieldWires);
        const double rWire = 0.5 * std::max(0.2, rec.shieldWireDiameterMm);
        const double Rb = 0.5 * rec.diameterOverInsulationMm + rWire;
        double denom = std::log(Rb / rc) - (1.0 / static_cast<double>(k)) * std::log((static_cast<double>(k) * rWire) / Rb);
        if (denom <= 1.0e-6) denom = std::log(Rb / rc);
        return (2.0 * Constants::PI * Constants::EPS_0 * epsR) / denom;
    } else {
        // Cabo com blindagem em fita metálica (coaxial perfeito)
        const double Rshield = std::max(rc * 1.05, 0.5 * rec.diameterOverInsulationMm);
        return (2.0 * Constants::PI * Constants::EPS_0 * epsR) / std::log(Rshield / rc);
    }
}

AmpacityResult ConductorModel::calculateAmpacity(size_t targetRowIdx,
                                                 const std::vector<ConductorRowInput>& resolvedRows,
                                                 const std::vector<InstallationMethod>& effectiveInstalls,
                                                 const std::vector<double>& effectiveY_m,
                                                 const SystemInput& sys) {
    AmpacityResult res;
    const auto& row = resolvedRows[targetRowIdx];
    const auto& rec = row.cable;
    const InstallationMethod inst = effectiveInstalls[targetRowIdx];
    res.catalogAmpacityA = rec.catalogAmpacityA;

    // Distância mínima/média ao condutor de fase vizinho mais próximo (para efeito de proximidade e lambda1)
    double minPhaseSpacingM = 10.0;
    for (size_t j = 0; j < resolvedRows.size(); ++j) {
        if (j == targetRowIdx) continue;
        if (!isPhaseRole(resolvedRows[j].role)) continue;
        double dx = row.x_m - resolvedRows[j].x_m;
        double dy = effectiveY_m[targetRowIdx] - effectiveY_m[j];
        double d = std::hypot(dx, dy);
        if (d > 1.0e-4 && d < minPhaseSpacingM) {
            minPhaseSpacingM = d;
        }
    }

    const bool isBareOverhead = (rec.family == CableFamily::BareOverhead && inst == InstallationMethod::Overhead);
    const bool includeProx = (rec.family == CableFamily::InsulatedUnderground || minPhaseSpacingM < 0.5);

    res.rDcOpOhmKm = calculateRdcAtTemp(rec.rDc20OhmKm, rec.alpha20PerC, sys.operatingTempC);
    res.rAcOpOhmKm = calculateRacAtTemp(rec, sys.operatingTempC, sys.frequencyHz, minPhaseSpacingM,
                                        sys.skinFactorKs, sys.proximityFactorKp, includeProx,
                                        &res.skinEffectYs, &res.proximityEffectYp);

    const int nSub = std::max(1, row.numSubconductors);
    const double rAcOhmM = res.rAcOpOhmKm / 1000.0;
    if (rAcOhmM <= 1.0e-12) return res;

    // =========================================================================
    // CASO 1: Condutor Aéreo Nu -> Balanço Térmico IEEE Std 738 / ABNT NBR 5422
    // =========================================================================
    if (isBareOverhead) {
        res.methodUsed = "IEEE Std 738 / ABNT NBR 5422 (Balanço Convectivo-Radiativo Aéreo)";
        const double D_m = std::max(0.002, rec.overallDiameterMm * 1.0e-3);
        const double Tc = sys.operatingTempC;
        const double Ta = sys.ambientTempC;
        const double dT = Tc - Ta;

        if (dT <= 0.0) {
            res.admissibleCurrentPerSubA = 0.0;
            res.admissiblePhaseCurrentA = 0.0;
            return res;
        }

        // Propriedades termofísicas do filme de ar na temperatura média Tf (IEEE 738 Seção 4.4)
        const double Tf = 0.5 * (Tc + Ta);
        const double H_alt = sys.altitudeM;
        const double rhoAir = (1.293 - 1.525e-4 * H_alt + 6.379e-9 * H_alt * H_alt) / (1.0 + 0.00367 * Tf);
        const double muAir = (1.458e-6 * std::pow(Tf + 273.0, 1.5)) / (Tf + 383.4);
        const double kAir = 2.424e-2 + 7.477e-5 * Tf - 4.407e-9 * Tf * Tf;

        // Resfriamento por convecção natural (vento nulo) [W/m]
        const double q_cn = 3.645 * std::sqrt(std::max(0.1, rhoAir)) * std::pow(D_m, 0.75) * std::pow(dT, 1.25);

        // Resfriamento por convecção forçada pelo vento [W/m]
        double q_cf = 0.0;
        if (sys.windSpeedMs > 0.001) {
            const double phiRad = sys.windAngleDeg * Constants::PI / 180.0;
            const double sinPhi = std::sin(phiRad);
            const double cosPhi = std::cos(phiRad);
            const double kAngle = 1.194 - cosPhi + 0.194 * std::cos(2.0 * phiRad) + 0.368 * std::sin(2.0 * phiRad);
            const double nRe = (D_m * rhoAir * sys.windSpeedMs) / muAir;
            const double q_c1 = kAngle * (1.01 + 1.35 * std::pow(nRe, 0.52)) * kAir * dT;
            const double q_c2 = kAngle * 0.754 * std::pow(nRe, 0.60) * kAir * dT;
            q_cf = std::max(q_c1, q_c2);
            (void)sinPhi;
        }

        res.qcConvectiveWm = std::max(q_cn, q_cf);

        // Perda térmica por radiação de Stefan-Boltzmann [W/m]
        const double tkCond = (Tc + 273.15) / 100.0;
        const double tkAmb = (Ta + 273.15) / 100.0;
        res.qrRadiativeWm = 17.8 * D_m * std::clamp(rec.emissivity, 0.1, 0.99) *
                            (std::pow(tkCond, 4) - std::pow(tkAmb, 4));

        // Ganho térmico por radiação solar direta [W/m]
        res.qsSolarWm = std::clamp(rec.solarAbsorptivity, 0.1, 0.99) * std::max(0.0, sys.solarRadiationWm2) * D_m;

        const double netHeatDissipation = res.qcConvectiveWm + res.qrRadiativeWm - res.qsSolarWm;
        if (netHeatDissipation > 0.0) {
            res.admissibleCurrentPerSubA = std::sqrt(netHeatDissipation / rAcOhmM);
        }
        res.admissiblePhaseCurrentA = res.admissibleCurrentPerSubA * static_cast<double>(nSub);
        return res;
    }

    // =========================================================================
    // CASO 2: Cabos Protegidos e Isolados Subterrâneos -> ABNT NBR 11301 / IEC 60287
    // =========================================================================
    res.methodUsed = "ABNT NBR 11301 / IEC 60287 (Equilíbrio Térmico Multicorona)";

    const double dc = std::max(1.0, rec.conductorDiameterMm);
    const double Di = std::max(dc, rec.diameterOverInsulationMm);
    const double De = std::max(Di, rec.overallDiameterMm);
    const double De_m = De * 1.0e-3;

    // 1. Resistências térmicas internas T1, T2, T3 [K·m/W]
    if (sys.overrideThermalResistances) {
        res.T1_KmW = sys.manualT1KmW;
        res.T2_KmW = 0.0;
        res.T3_KmW = sys.manualT3KmW;
    } else {
        if (Di > dc * 1.001) {
            res.T1_KmW = (rec.thermalResInsulationKmW / (2.0 * Constants::PI)) * std::log(Di / dc);
        }
        res.T2_KmW = 0.0; // Cabos unipolares sem armação metálica
        if (rec.family == CableFamily::InsulatedUnderground && rec.outerJacketThicknessMm > 0.0) {
            double Dc_underJacket = De - 2.0 * rec.outerJacketThicknessMm;
            if (Dc_underJacket > 1.0 && De > Dc_underJacket) {
                res.T3_KmW = (rec.thermalResJacketKmW / (2.0 * Constants::PI)) * std::log(De / Dc_underJacket);
            }
        }
    }

    // 2. Perdas dielétricas W_d [W/m] (NBR 11301 Seção 6.1/6.2: isentas se XLPE/EPR com U_0 < 127 kV)
    const double U0_V = (sys.vBaseKv * 1000.0) / std::sqrt(3.0);
    if (rec.family == CableFamily::InsulatedUnderground && (U0_V >= 127000.0 || sys.forceDielectricLosses)) {
        const double c0_Fm = calculateInsulatedCableCapacitanceFm(rec);
        const double omega = 2.0 * Constants::PI * sys.frequencyHz;
        res.wdDielectricWm = omega * c0_Fm * U0_V * U0_V * rec.tanDelta;
    }

    // 3. Fator de perdas por correntes circulantes na blindagem metálica (lambda_1)
    if (sys.overrideThermalResistances) {
        res.lambda1 = sys.manualLambda1;
    } else if (rec.family == CableFamily::InsulatedUnderground &&
               rec.shieldType != ShieldType::None &&
               row.grounding == GroundingMode::SolidBothEnds) {
        double rsOhmKm = 0.0, gmrShieldMm = 1.0, rbMm = 1.0;
        calculateShieldParameters(rec, resolveShieldTemperature(sys), rsOhmKm, gmrShieldMm, rbMm);
        const double Rs = rsOhmKm / 1000.0; // [Ohm/m]
        const double dm_m = std::max(0.005, 2.0 * rbMm * 1.0e-3);
        const double s_m = std::max(dm_m * 1.05, minPhaseSpacingM);
        const double omega = 2.0 * Constants::PI * sys.frequencyHz;
        const double Xm = 2.0 * omega * 1.0e-7 * std::log((2.0 * s_m) / dm_m);
        if (Rs > 1.0e-9 && Xm > 1.0e-9) {
            const double ratioRX = Rs / Xm;
            res.lambda1 = (Rs / rAcOhmM) * (1.0 / (1.0 + ratioRX * ratioRX));
        }
    }

    // 4. Resistência térmica externa T4 e temperatura ambiente efetiva conforme meio de instalação
    double effectiveAmbientC = sys.ambientTempC;
    double deltaThetaSolar = 0.0;

    if (sys.overrideThermalResistances) {
        res.T4_KmW = sys.manualT4KmW;
        if (inst == InstallationMethod::Overhead && sys.solarRadiationWm2 > 0.0) {
            deltaThetaSolar = rec.solarAbsorptivity * De_m * sys.solarRadiationWm2 * res.T4_KmW;
        }
    } else if (inst == InstallationMethod::DirectBuried) {
        // Fórmula de Kennelly com fator de aquecimento mútuo F pelas imagens no solo
        const double depthM = std::max(De_m * 1.2, std::abs(effectiveY_m[targetRowIdx]));
        const double u = (2.0 * depthM) / De_m;
        double lnTerm = std::log(u + std::sqrt(std::max(0.0, u * u - 1.0)));

        // Aquecimento mútuo gerado pelos demais cabos de fase enterrados
        double mutualLnSum = 0.0;
        for (size_t k = 0; k < resolvedRows.size(); ++k) {
            if (k == targetRowIdx || !isPhaseRole(resolvedRows[k].role)) continue;
            if (effectiveInstalls[k] != InstallationMethod::DirectBuried &&
                effectiveInstalls[k] != InstallationMethod::BuriedConduit) continue;
            double dx = row.x_m - resolvedRows[k].x_m;
            double y1 = std::abs(effectiveY_m[targetRowIdx]);
            double y2 = std::abs(effectiveY_m[k]);
            double dpk = std::max(De_m, std::hypot(dx, y1 - y2));
            double dpkImg = std::hypot(dx, y1 + y2);
            if (dpkImg > dpk) {
                mutualLnSum += std::log(dpkImg / dpk);
            }
        }
        res.T4_KmW = (sys.soilThermalResistivityKmW / (2.0 * Constants::PI)) * (lnTerm + mutualLnSum);
    } else if (inst == InstallationMethod::BuriedConduit) {
        // NBR 11301 Seção 4.2.4: T4 = T4' (espaço de ar no duto) + T4'' (parede do duto) + T4''' (solo externo)
        const double Dd_mm = std::max(De * 1.15, sys.conduitInnerDiamMm);
        const double Do_mm = std::max(Dd_mm + 4.0, sys.conduitOuterDiamMm);
        const double Do_m = Do_mm * 1.0e-3;
        const double thetaMeanAir = 0.5 * (sys.operatingTempC + sys.ambientTempC);
        // Constantes padronizadas IEC 60287-2-1 para eletroduto plástico enterrado (U=1.87, V=0.312, Y=0.0037)
        const double T4_air = 1.87 / (1.0 + 0.1 * (0.312 + 0.0037 * thetaMeanAir) * De);
        const double T4_wall = (sys.conduitThermalResKmW / (2.0 * Constants::PI)) * std::log(Do_mm / Dd_mm);

        const double depthM = std::max(Do_m * 1.2, std::abs(effectiveY_m[targetRowIdx]));
        const double u = (2.0 * depthM) / Do_m;
        double lnSoil = std::log(u + std::sqrt(std::max(0.0, u * u - 1.0)));
        for (size_t k = 0; k < resolvedRows.size(); ++k) {
            if (k == targetRowIdx || !isPhaseRole(resolvedRows[k].role)) continue;
            if (effectiveInstalls[k] != InstallationMethod::BuriedConduit &&
                effectiveInstalls[k] != InstallationMethod::DirectBuried) continue;
            double dx = row.x_m - resolvedRows[k].x_m;
            double y1 = std::abs(effectiveY_m[targetRowIdx]);
            double y2 = std::abs(effectiveY_m[k]);
            double dpk = std::max(Do_m, std::hypot(dx, y1 - y2));
            double dpkImg = std::hypot(dx, y1 + y2);
            if (dpkImg > dpk) lnSoil += std::log(dpkImg / dpk);
        }
        const double T4_soil = (sys.soilThermalResistivityKmW / (2.0 * Constants::PI)) * lnSoil;
        res.T4_KmW = T4_air + T4_wall + T4_soil;
    } else {
        // Cabo ao ar livre (Rede Compacta) OU em Galeria Subterrânea (NBR 11301 Tabela 6: h = Z/De^g + E)
        const bool isGallery = (inst == InstallationMethod::UndergroundGallery);
        if (isGallery) {
            effectiveAmbientC = sys.galleryAmbientTempC;
        }
        // Coeficientes IEC 60287-2-1 Tabela 2 (cabo único afastado vs cabos em trifólio próximo)
        const bool isTouchingTrefoil = (minPhaseSpacingM <= 1.25 * De_m);
        const double Z_coef = isTouchingTrefoil ? 0.96 : 0.21;
        const double E_coef = isTouchingTrefoil ? 1.25 : 3.94;
        const double g_exp  = isTouchingTrefoil ? 0.20 : 0.60;
        const double h_conv = Z_coef / std::pow(De_m, g_exp) + E_coef;

        // Iteração rápida para convergir Delta_theta_s na superfície externa (NBR 11301 Seção 4.2.1)
        const double totalDeltaT = std::max(1.0, sys.operatingTempC - effectiveAmbientC);
        double dThetaSurf = 0.5 * totalDeltaT;
        for (int iter = 0; iter < 12; ++iter) {
            double t4Iter = 1.0 / (Constants::PI * De_m * h_conv * std::pow(std::max(0.5, dThetaSurf), 0.25));
            double rInt = res.T1_KmW + (1.0 + res.lambda1) * (res.T2_KmW + res.T3_KmW);
            dThetaSurf = totalDeltaT * (t4Iter / std::max(1.0e-4, rInt + t4Iter));
        }
        res.T4_KmW = 1.0 / (Constants::PI * De_m * h_conv * std::pow(std::max(0.5, dThetaSurf), 0.25));

        // Em galeria subterrânea não há radiação solar direta; no aéreo considera radiação solar
        if (!isGallery && sys.solarRadiationWm2 > 0.0) {
            deltaThetaSolar = rec.solarAbsorptivity * De_m * sys.solarRadiationWm2 * res.T4_KmW;
            res.qsSolarWm = rec.solarAbsorptivity * De_m * sys.solarRadiationWm2;
        }
    }

    // 5. Equação geral de ampacidade da ABNT NBR 11301 (n = 1 condutor carregado por cabo unipolar)
    const double deltaThetaPermissible = sys.operatingTempC - effectiveAmbientC;
    const double numerator = deltaThetaPermissible -
                             res.wdDielectricWm * (0.5 * res.T1_KmW + res.T2_KmW + res.T3_KmW + res.T4_KmW) -
                             deltaThetaSolar;
    const double denominator = rAcOhmM * res.T1_KmW +
                               rAcOhmM * (1.0 + res.lambda1) * (res.T2_KmW + res.T3_KmW + res.T4_KmW);

    if (numerator > 0.0 && denominator > 1.0e-12) {
        res.admissibleCurrentPerSubA = std::sqrt(numerator / denominator);
    }
    res.admissiblePhaseCurrentA = res.admissibleCurrentPerSubA * static_cast<double>(nSub);
    return res;
}

static void getShortCircuitMaterialConstants(const std::string& mat, double& outK, double& outBeta) {
    // Valores normativos IEC 60724 / IEC 60949 / Moore Cap. 9 (Curto-circuito em Cabos.docx Seção 1)
    if (mat.find("ACSR") != std::string::npos || mat.find("CAA") != std::string::npos ||
        mat.find("1350") != std::string::npos || mat.find("6201") != std::string::npos ||
        mat == "CA" || mat == "CAL") {
        // Alumínio 1350, Liga 6201 e coroa condutora de alumínio dos cabos CAA (ACSR_Al_Aco)
        outK = 148.0; outBeta = 228.0;
    } else if (mat.find("Cobre") != std::string::npos || mat == "CC") {
        outK = 226.0; outBeta = 234.5;
    } else if (mat.find("Alumoweld") != std::string::npos || mat == "AW" || mat == "OPGW") {
        outK = 98.0; outBeta = 215.0;
    } else if (mat.find("Aco") != std::string::npos || mat.find("Aço") != std::string::npos || mat == "EHS") {
        outK = 78.0; outBeta = 202.0;
    } else if (mat.find("Chumbo") != std::string::npos) {
        outK = 42.0; outBeta = 230.0;
    } else {
        outK = 148.0; outBeta = 228.0;
    }
}

ShortCircuitResult ConductorModel::calculateShortCircuit(const ConductorRecord& rec, const SystemInput& sys) {
    ShortCircuitResult sc;
    sc.faultDurationS = std::max(0.02, sys.faultDurationS);
    const double sqrtT = std::sqrt(sc.faultDurationS);

    // 1. Suportabilidade térmica da veia condutora principal (em T_amb e em T_projeto)
    sc.condEffectiveAreaMm2 = (rec.conductingAreaMm2 > 0.0) ? rec.conductingAreaMm2 : rec.totalAreaMm2;
    sc.condLimitTempC = (rec.maxShortCircuitTempC > 0.0) ? rec.maxShortCircuitTempC : 200.0;

    double K_cond = 148.0, beta_cond = 228.0;
    getShortCircuitMaterialConstants(rec.material, K_cond, beta_cond);

    if (sc.condLimitTempC > sys.ambientTempC && sc.condEffectiveAreaMm2 > 0.0) {
        sc.kFactorCondAmb = K_cond * std::sqrt(std::log((sc.condLimitTempC + beta_cond) / (sys.ambientTempC + beta_cond)));
        sc.iccCondFromAmb_kA = (sc.kFactorCondAmb * sc.condEffectiveAreaMm2 / sqrtT) / 1000.0;
    }

    if (sc.condLimitTempC > sys.operatingTempC && sc.condEffectiveAreaMm2 > 0.0) {
        sc.kFactorCondOp = K_cond * std::sqrt(std::log((sc.condLimitTempC + beta_cond) / (sys.operatingTempC + beta_cond)));
        sc.iccCondFromOp_kA = (sc.kFactorCondOp * sc.condEffectiveAreaMm2 / sqrtT) / 1000.0;
        sc.iccCond1sFromOp_kA = (sc.kFactorCondOp * sc.condEffectiveAreaMm2) / 1000.0;
    }

    // 2. Suportabilidade térmica da blindagem metálica (Adiabático IEC 60724 + Não-Adiabático IEC 60949)
    if (rec.family == CableFamily::InsulatedUnderground && rec.shieldType != ShieldType::None) {
        sc.hasMetallicShield = true;
        sc.shieldInitialOpTempC = resolveShieldTemperature(sys);

        // Temperatura limite da blindagem conforme material da cobertura externa (Curto-circuito em Cabos.docx Seção 5.1)
        if (rec.outerJacketMaterial == "XLPE") sc.shieldLimitTempC = 250.0;
        else if (rec.outerJacketMaterial == "PVC") sc.shieldLimitTempC = 200.0;
        else if (rec.shieldMaterial == "Chumbo") sc.shieldLimitTempC = 170.0;
        else sc.shieldLimitTempC = 150.0; // Polietileno (PE)

        // Seção transversal efetiva da blindagem (Seção 5.2)
        double deltaThicknessMm = 0.5;
        if (rec.shieldType == ShieldType::ConcentricNeutral) {
            const double ds = std::max(0.2, rec.shieldWireDiameterMm);
            sc.shieldEffectiveAreaMm2 = static_cast<double>(std::max(1, rec.numShieldWires)) * (Constants::PI * ds * ds / 4.0);
            deltaThicknessMm = ds;
        } else {
            const double T = std::max(0.02, rec.shieldTapeThicknessMm);
            const double dsOuter = rec.diameterOverInsulationMm + 2.0 * T;
            const double zOverlap = std::max(0.0, rec.shieldTapeOverlapPct) / 100.0;
            sc.shieldEffectiveAreaMm2 = Constants::PI * (dsOuter - T) * T * (1.0 + zOverlap);
            deltaThicknessMm = T;
        }

        double K_sh = 226.0, beta_sh = 234.5;
        getShortCircuitMaterialConstants(rec.shieldMaterial, K_sh, beta_sh);

        // Fator não-adiabático IEC 60949 (Seção 5.3): M e epsilon
        // Calor específico volumétrico sigma_1 (Cobre = 3.45e6 J/(K·m³), Al = 2.5e6) e meios poliméricos sigma_2,3 = 2.4e6
        const double sigma1 = (rec.shieldMaterial.find("Cobre") != std::string::npos) ? 3.45e6 : 2.50e6;
        const double sigmaPoly = 2.40e6;
        const double rho2 = std::max(1.0, rec.thermalResInsulationKmW);
        const double rho3 = std::max(1.0, rec.thermalResJacketKmW);
        const double F_contact = (rec.shieldType == ShieldType::TapeShield) ? 0.80 : 0.70;
        const double M_iec = (1.0 / (2.0 * sigma1 * deltaThicknessMm * 1.0e-3)) *
                             (std::sqrt(sigmaPoly / rho2) + std::sqrt(sigmaPoly / rho3)) * F_contact;
        const double mSqrtT = std::min(5.0, M_iec * sqrtT);
        sc.nonAdiabaticEpsilon = std::max(1.0,
            1.0 + 0.61 * mSqrtT - 0.069 * (mSqrtT * mSqrtT) + 0.0043 * (mSqrtT * mSqrtT * mSqrtT));

        if (sc.shieldLimitTempC > sys.ambientTempC && sc.shieldEffectiveAreaMm2 > 0.0) {
            double kAmb = K_sh * std::sqrt(std::log((sc.shieldLimitTempC + beta_sh) / (sys.ambientTempC + beta_sh)));
            sc.iccShieldAdiabAmb_kA = (kAmb * sc.shieldEffectiveAreaMm2 / sqrtT) / 1000.0;
            sc.iccShieldNonAdiabAmb_kA = sc.nonAdiabaticEpsilon * sc.iccShieldAdiabAmb_kA;
        }
        if (sc.shieldLimitTempC > sc.shieldInitialOpTempC && sc.shieldEffectiveAreaMm2 > 0.0) {
            double kOp = K_sh * std::sqrt(std::log((sc.shieldLimitTempC + beta_sh) / (sc.shieldInitialOpTempC + beta_sh)));
            sc.iccShieldAdiabOp_kA = (kOp * sc.shieldEffectiveAreaMm2 / sqrtT) / 1000.0;
            sc.iccShieldNonAdiabOp_kA = sc.nonAdiabaticEpsilon * sc.iccShieldAdiabOp_kA;
        }
    }

    return sc;
}

} // namespace LineCalc
