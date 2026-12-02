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
#include "LineGeometry.hpp"

#include <algorithm>
#include <cmath>

namespace LineCalc {

InstallationMethod LineGeometry::resolveInstallation(InstallationMethod method, double y_m) {
    if (method != InstallationMethod::AutoByY) {
        return method;
    }
    return (y_m < 0.0) ? InstallationMethod::DirectBuried : InstallationMethod::Overhead;
}

void LineGeometry::computeSagAndEffectiveY(const ConductorRowInput& row,
                                           InstallationMethod effectiveInst,
                                           const SystemInput& sys,
                                           double& outSagM,
                                           double& outEffectiveY_m) {
    // Para instalações subterrâneas (vala, eletroduto ou galeria), não há catenária aérea
    if (effectiveInst != InstallationMethod::Overhead) {
        outSagM = 0.0;
        // Garante coordenada negativa para subsolo (caso o usuário tenha selecionado Diretamente Enterrado com Y positivo)
        outEffectiveY_m = (row.y_m > 0.0) ? -row.y_m : row.y_m;
        if (std::abs(outEffectiveY_m) < 0.05) outEffectiveY_m = -0.90;
        return;
    }

    // Instalação Aérea: y_m representa a altura na estrutura (torre/poste)
    const double yTower = std::max(1.0, std::abs(row.y_m));

    if (sys.autoCalculateSag && row.cable.weightKgPerM > 0.0 && row.tensileLoadKgf > 1.0 && sys.spanLengthM > 1.0) {
        // Cálculo mecânico parabólico sob peso próprio e manguito de gelo na tração horizontal informada
        const double dCondM = std::max(0.004, row.cable.overallDiameterMm * 1.0e-3);
        const double tIceM = std::max(0.0, sys.iceThicknessMm * 1.0e-3);
        const double rhoIceKgM3 = 915.0; // Densidade típica de camada de gelo [kg/m³]

        const double wCond = row.cable.weightKgPerM; // [kgf/m]
        const double wIce = Constants::PI * tIceM * (dCondM + tIceM) * rhoIceKgM3;
        const double wVert = wCond + wIce;

        outSagM = (wVert * sys.spanLengthM * sys.spanLengthM) / (8.0 * row.tensileLoadKgf);
        outSagM = std::min(outSagM, yTower * 0.85);
    } else if (row.sagOrMidSpan_m > 0.0) {
        // Flecha informada diretamente pelo usuário na grade
        outSagM = std::min(row.sagOrMidSpan_m, yTower * 0.85);
    } else {
        outSagM = 0.0;
    }

    // Altura média equivalente recomendada pelo EMTP / Dommel: h_média = y_torre - (2/3)*d_flecha
    outEffectiveY_m = std::max(0.5, yTower - (2.0 / 3.0) * outSagM);
}

std::vector<std::pair<double, double>> LineGeometry::expandBundleSubconductors(double centerX_m,
                                                                               double centerY_m,
                                                                               const ConductorRowInput& row) {
    const int N = std::max(1, row.numSubconductors);
    if (N == 1 || row.bundleSpacing_m <= 1.0e-4) {
        return {{centerX_m, centerY_m}};
    }

    std::vector<std::pair<double, double>> coords;
    coords.reserve(static_cast<size_t>(N));
    const double S = row.bundleSpacing_m;
    const double alpha = row.bundleAngle_deg * Constants::PI / 180.0;

    if (N == 2) {
        const double halfS = 0.5 * S;
        coords.emplace_back(centerX_m - halfS * std::cos(alpha), centerY_m - halfS * std::sin(alpha));
        coords.emplace_back(centerX_m + halfS * std::cos(alpha), centerY_m + halfS * std::sin(alpha));
    } else if (N == 3 && row.bundleArrangement == BundleArrangement::Triangular) {
        const double A = S / std::sqrt(3.0);
        for (int k = 0; k < 3; ++k) {
            double ang = alpha + (2.0 * Constants::PI * static_cast<double>(k)) / 3.0;
            coords.emplace_back(centerX_m + A * std::cos(ang), centerY_m + A * std::sin(ang));
        }
    } else if (N == 4 && row.bundleArrangement == BundleArrangement::Square) {
        const double A = S / std::sqrt(2.0);
        for (int k = 0; k < 4; ++k) {
            double ang = alpha + (Constants::PI / 4.0) + (static_cast<double>(k) * Constants::PI / 2.0);
            coords.emplace_back(centerX_m + A * std::cos(ang), centerY_m + A * std::sin(ang));
        }
    } else {
        // Polígono regular circunscrito de N lados
        const double A = S / (2.0 * std::sin(Constants::PI / static_cast<double>(N)));
        for (int k = 0; k < N; ++k) {
            double ang = alpha + (2.0 * Constants::PI * static_cast<double>(k)) / static_cast<double>(N);
            coords.emplace_back(centerX_m + A * std::cos(ang), centerY_m + A * std::sin(ang));
        }
    }
    return coords;
}

static ConductorRecord pickOrFallback(const ConductorCatalogManager& cat,
                                      CableFamily fam,
                                      const std::string& keyword) {
    auto matches = cat.filterRecords(static_cast<int>(fam), "Todos", keyword);
    if (!matches.empty()) return matches.front();
    auto anyFam = cat.filterRecords(static_cast<int>(fam), "Todos", "");
    if (!anyFam.empty()) return anyFam.front();
    ConductorRecord rec;
    rec.family = fam;
    rec.name = keyword;
    rec.totalAreaMm2 = 240.0;
    rec.conductingAreaMm2 = 240.0;
    rec.conductorDiameterMm = 18.4;
    rec.overallDiameterMm = 18.4;
    rec.rDc20OhmKm = 0.125;
    rec.gmrMm = 7.07;
    rec.alpha20PerC = 0.00403;
    return rec;
}

std::vector<ConductorRowInput> LineGeometry::createConventionalSingleCircuit(const ConductorCatalogManager& cat) {
    ConductorRecord drake = pickOrFallback(cat, CableFamily::BareOverhead, "Drake");
    ConductorRecord shield = pickOrFallback(cat, CableFamily::BareOverhead, "Steel 3/8");

    std::vector<ConductorRowInput> rows(4);
    // Circuito 1 - 230 kV Horizontal com 2x Drake + 1 cabo para-raios EHS 3/8"
    rows[0] = {1, ConductorRole::PhaseA, InstallationMethod::Overhead, GroundingMode::SolidBothEnds, -6.5, 24.0, 6.0, 1800.0, 2, 0.45, 0.0, BundleArrangement::Horizontal, drake};
    rows[1] = {1, ConductorRole::PhaseB, InstallationMethod::Overhead, GroundingMode::SolidBothEnds,  0.0, 24.0, 6.0, 1800.0, 2, 0.45, 0.0, BundleArrangement::Horizontal, drake};
    rows[2] = {1, ConductorRole::PhaseC, InstallationMethod::Overhead, GroundingMode::SolidBothEnds, +6.5, 24.0, 6.0, 1800.0, 2, 0.45, 0.0, BundleArrangement::Horizontal, drake};
    rows[3] = {0, ConductorRole::ShieldWire, InstallationMethod::Overhead, GroundingMode::SolidBothEnds, 0.0, 30.5, 4.2, 1200.0, 1, 0.0, 0.0, BundleArrangement::Single, shield};
    return rows;
}

std::vector<ConductorRowInput> LineGeometry::createConventionalDoubleCircuit(const ConductorCatalogManager& cat) {
    ConductorRecord rail = pickOrFallback(cat, CableFamily::BareOverhead, "Rail (");
    ConductorRecord hawk = pickOrFallback(cat, CableFamily::BareOverhead, "Hawk (");
    ConductorRecord opgw = pickOrFallback(cat, CableFamily::BareOverhead, "OPGW 14,4 24FO");

    std::vector<ConductorRowInput> rows(8);
    // Circuito 1 à esquerda (2x Rail)
    rows[0] = {1, ConductorRole::PhaseA, InstallationMethod::Overhead, GroundingMode::SolidBothEnds, -4.2, 29.0, 6.5, 1800.0, 2, 0.45, 0.0, BundleArrangement::Horizontal, rail};
    rows[1] = {1, ConductorRole::PhaseB, InstallationMethod::Overhead, GroundingMode::SolidBothEnds, -4.8, 23.0, 6.5, 1800.0, 2, 0.45, 0.0, BundleArrangement::Horizontal, rail};
    rows[2] = {1, ConductorRole::PhaseC, InstallationMethod::Overhead, GroundingMode::SolidBothEnds, -4.2, 17.0, 6.5, 1800.0, 2, 0.45, 0.0, BundleArrangement::Horizontal, rail};
    // Circuito 2 à direita (1x Hawk - circuito heterogêneo)
    rows[3] = {2, ConductorRole::PhaseA, InstallationMethod::Overhead, GroundingMode::SolidBothEnds, +4.2, 29.0, 6.0, 1400.0, 1, 0.0, 0.0, BundleArrangement::Single, hawk};
    rows[4] = {2, ConductorRole::PhaseB, InstallationMethod::Overhead, GroundingMode::SolidBothEnds, +4.8, 23.0, 6.0, 1400.0, 1, 0.0, 0.0, BundleArrangement::Single, hawk};
    rows[5] = {2, ConductorRole::PhaseC, InstallationMethod::Overhead, GroundingMode::SolidBothEnds, +4.2, 17.0, 6.0, 1400.0, 1, 0.0, 0.0, BundleArrangement::Single, hawk};
    // 2 Cabos Para-Raios OPGW no topo
    rows[6] = {0, ConductorRole::ShieldWire, InstallationMethod::Overhead, GroundingMode::SolidBothEnds, -3.2, 34.5, 4.5, 1200.0, 1, 0.0, 0.0, BundleArrangement::Single, opgw};
    rows[7] = {0, ConductorRole::ShieldWire, InstallationMethod::Overhead, GroundingMode::SolidBothEnds, +3.2, 34.5, 4.5, 1200.0, 1, 0.0, 0.0, BundleArrangement::Single, opgw};
    return rows;
}

std::vector<ConductorRowInput> LineGeometry::createCompactSpacer15kV(const ConductorCatalogManager& cat) {
    ConductorRecord covered = pickOrFallback(cat, CableFamily::CoveredCompact, "15 kV 1x185");
    ConductorRecord messenger = pickOrFallback(cat, CableFamily::CoveredCompact, "Mensageiro Aço 3/8");

    // Geometria típica de espaçador losangular de 15 kV (mensageiro a 9,80 m, fases a ~20 cm entre si)
    std::vector<ConductorRowInput> rows(4);
    rows[0] = {1, ConductorRole::PhaseA, InstallationMethod::Overhead, GroundingMode::SolidBothEnds, -0.115, 9.58, 0.60, 900.0, 1, 0.0, 0.0, BundleArrangement::Single, covered};
    rows[1] = {1, ConductorRole::PhaseB, InstallationMethod::Overhead, GroundingMode::SolidBothEnds, +0.115, 9.58, 0.60, 900.0, 1, 0.0, 0.0, BundleArrangement::Single, covered};
    rows[2] = {1, ConductorRole::PhaseC, InstallationMethod::Overhead, GroundingMode::SolidBothEnds,  0.000, 9.38, 0.60, 900.0, 1, 0.0, 0.0, BundleArrangement::Single, covered};
    rows[3] = {0, ConductorRole::Messenger, InstallationMethod::Overhead, GroundingMode::SolidBothEnds, 0.000, 9.80, 0.60, 1200.0, 1, 0.0, 0.0, BundleArrangement::Single, messenger};
    return rows;
}

std::vector<ConductorRowInput> LineGeometry::createUndergroundTrefoil15kV(const ConductorCatalogManager& cat) {
    ConductorRecord isoCable = pickOrFallback(cat, CableFamily::InsulatedUnderground, "8.7/15 kV 1x240 mm² Al + Blind. Fios");
    const double De_m = std::max(0.032, isoCable.overallDiameterMm * 1.0e-3);
    const double halfD = 0.52 * De_m; // Trifólio justo tocando (~1.04*De entre centros)
    const double hTri = std::sqrt(3.0) * halfD;

    std::vector<ConductorRowInput> rows(3);
    rows[0] = {1, ConductorRole::PhaseA, InstallationMethod::DirectBuried, GroundingMode::SolidBothEnds, -halfD, -0.95,          0.0, 0.0, 1, 0.0, 0.0, BundleArrangement::Single, isoCable};
    rows[1] = {1, ConductorRole::PhaseB, InstallationMethod::DirectBuried, GroundingMode::SolidBothEnds, +halfD, -0.95,          0.0, 0.0, 1, 0.0, 0.0, BundleArrangement::Single, isoCable};
    rows[2] = {1, ConductorRole::PhaseC, InstallationMethod::DirectBuried, GroundingMode::SolidBothEnds,  0.000, -0.95 + hTri,   0.0, 0.0, 1, 0.0, 0.0, BundleArrangement::Single, isoCable};
    return rows;
}

std::vector<ConductorRowInput> LineGeometry::createUndergroundFlatGallery(const ConductorCatalogManager& cat) {
    ConductorRecord isoCable = pickOrFallback(cat, CableFamily::InsulatedUnderground, "EPR 8.7/15 kV 1x240 mm² Cu + Blind. Fita");
    std::vector<ConductorRowInput> rows(3);
    // Formação plana afastada 15 cm em bandeja dentro de galeria subterrânea a Y = -1,80 m
    rows[0] = {1, ConductorRole::PhaseA, InstallationMethod::UndergroundGallery, GroundingMode::SolidBothEnds, -0.15, -1.80, 0.0, 0.0, 1, 0.0, 0.0, BundleArrangement::Single, isoCable};
    rows[1] = {1, ConductorRole::PhaseB, InstallationMethod::UndergroundGallery, GroundingMode::SolidBothEnds,  0.00, -1.80, 0.0, 0.0, 1, 0.0, 0.0, BundleArrangement::Single, isoCable};
    rows[2] = {1, ConductorRole::PhaseC, InstallationMethod::UndergroundGallery, GroundingMode::SolidBothEnds, +0.15, -1.80, 0.0, 0.0, 1, 0.0, 0.0, BundleArrangement::Single, isoCable};
    return rows;
}

} // namespace LineCalc
