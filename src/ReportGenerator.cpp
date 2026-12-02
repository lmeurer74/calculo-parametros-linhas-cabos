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
#include "ReportGenerator.hpp"
#include "NumberFormat.hpp"

#include <cmath>
#include <iomanip>
#include <sstream>

namespace LineCalc {

namespace {

std::string fmtNum(double val, int prec = 4) {
    return NumberFormat::formatDouble(val, prec, false);
}

std::string fmtCpxRect(const Complex& c, int prec = 5) {
    return NumberFormat::formatDouble(c.real(), prec, false)
         + (c.imag() >= 0.0 ? " + j " : " - j ")
         + NumberFormat::formatDouble(std::abs(c.imag()), prec, false);
}

std::string fmtCpxPolar(const Complex& c, int precMag = 4) {
    const double mag = std::abs(c);
    const double angDeg = std::atan2(c.imag(), c.real()) * 180.0 / Constants::PI;
    return NumberFormat::formatDouble(mag, precMag, false)
         + " |_" + NumberFormat::formatDouble(angDeg, 2, false) + "°";
}

} // namespace

std::string ReportGenerator::generateReport(const SystemInput& input,
                                            const SystemCalculationResult& result) {
    std::ostringstream out;
    out.imbue(std::locale::classic());

    const std::string sepEq(96, '=');
    const std::string sepDash(96, '-');

    out << sepEq << "\n";
    out << " RELATÓRIO TÉCNICO DE ENGENHARIA — PARÂMETROS ELÉTRICOS, AMPACIDADE E CURTO-CIRCUITO\n";
    out << " Projeto: " << input.projectTitle << "\n";
    out << sepEq << "\n\n";

    // =========================================================================
    // SEÇÃO 1: DADOS GERAIS DO SISTEMA, BASES E CONDIÇÕES AMBIENTAIS / PROJETO
    // =========================================================================
    out << "1. PARÂMETROS GERAIS DO SISTEMA E CONDIÇÕES AMBIENTAIS DE PROJETO\n";
    out << sepDash << "\n";
    out << "  * Frequência Nominal (f): ......................... " << fmtNum(input.frequencyHz, 2) << " Hz\n";
    out << "  * Tensão Base de Linha (Vbase): ................... " << fmtNum(input.vBaseKv, 2) << " kV\n";
    out << "  * Potência Base Trifásica (Sbase): ................ " << fmtNum(input.sBaseMva, 2) << " MVA\n";
    out << "  * Impedância Base (Zbase = Vbase²/Sbase): ......... " << fmtNum(result.zBaseOhm, 4) << " Ohm\n";
    out << "  * Admitância Base (Ybase = 1/Zbase): .............. " << fmtNum(result.yBaseS * 1.0e6, 4) << " uS\n";
    out << "  * Comprimento Total da Linha/Alimentador (L): ..... " << fmtNum(input.lineLengthKm, 3) << " km\n";
    out << "  * Comprimento Médio do Vão (Lvão): ................ " << fmtNum(input.spanLengthM, 1) << " m\n";
    out << "  * Resistividade Elétrica do Solo (rho_terra): ..... " << fmtNum(input.earthResistivityOhmM, 1) << " Ohm.m\n";
    out << "  * Método de Retorno pela Terra: ................... "
        << (input.earthMethod == EarthReturnMethod::DubantonDeri
            ? "Profundidade Complexa de Dubanton / Deri (EMTP)"
            : "Equações Modificadas de Carson no SI (Kersting)") << "\n";
    out << "  * Regime de Transposição: ......................... "
        << (input.isTransposed ? "Idealmente Transposta (Balanceada)" : "Não Transposta (Assimetria Real)") << "\n";
    out << "  * Critério de Flecha dos Cabos Aéreos: ............ "
        << (input.autoCalculateSag
            ? "Calculada Mecanicamente pela Catenária (Peso, Vão e Tração)"
            : "Informada Manualmente na Grade") << "\n";
    out << "  * Temperatura Ambiente de Projeto (T_amb): ........ " << fmtNum(input.ambientTempC, 1) << " °C"
        << " (Galeria: " << fmtNum(input.galleryAmbientTempC, 1) << " °C)\n";
    out << "  * Temperatura de Operação/Projeto (T_op): ......... " << fmtNum(input.operatingTempC, 1) << " °C\n";
    out << "  * Vento (Ampacidade / Pressão Mecânica): .......... " << fmtNum(input.windSpeedMs, 2) << " m/s ("
        << fmtNum(input.windAngleDeg, 0) << "°) | " << fmtNum(input.windPressureKgM2, 1) << " kgf/m²\n";
    out << "  * Radiação Solar Direta / Altitude: ............... " << fmtNum(input.solarRadiationWm2, 0) << " W/m² | "
        << fmtNum(input.altitudeM, 0) << " m\n";
    out << "  * Resistividade Térmica do Solo (rho_solo): ....... " << fmtNum(input.soilThermalResistivityKmW, 2) << " K.m/W\n";
    out << "  * Tempo de Eliminação de Curto-Circuito (t_cc): ... " << fmtNum(input.faultDurationS, 3) << " s\n\n";

    if (!result.technicalNotes.empty()) {
        out << "  [NOTAS AUTOMÁTICAS DO MOTOR DE ENGENHARIA]\n";
        for (const auto& note : result.technicalNotes) {
            out << "    - " << note << "\n";
        }
        out << "\n";
    }

    // =========================================================================
    // SEÇÃO 2: CARACTERIZAÇÃO DOS CONDUTORES INFORMADOS, GEOMETRIA, AMPACIDADE E CURTO-CIRCUITO
    // =========================================================================
    out << "2. CONDUTORES INFORMADOS, PROPRIEDADES CONSTRUTIVAS, AMPACIDADE E CURTO-CIRCUITO\n";
    out << sepDash << "\n";
    for (const auto& cs : result.conductorSummaries) {
        const auto& r = cs.resolvedInput;
        const auto& c = r.cable;

        out << "  [Item #" << (cs.rowIndex + 1) << "] " << roleToLabelPtBr(r.role)
            << (r.circuitId > 0 ? (" — Circuito " + std::to_string(r.circuitId)) : " — Compartilhado")
            << " | Cabo: " << c.name << "\n";
        out << "    - Família / Tipo / Material: ...... " << familyToLabelPtBr(c.family)
            << " | " << c.typeCode << " (" << c.seriesOrClass << ") | " << c.material << "\n";
        out << "    - Formação / Fios / Seção: ........ Formação " << c.stranding
            << " (" << c.numConductingStrands << " fios condutores";
        if (c.strandDiameterMm > 0.0) out << ", d_fio = " << fmtNum(c.strandDiameterMm, 2) << " mm";
        out << ") | Seção Total = " << fmtNum(c.totalAreaMm2, 2) << " mm² (Condutora = "
            << fmtNum(c.conductingAreaMm2, 2) << " mm²)\n";
        out << "    - Diâmetros e Parâmetros Básicos: . D_cond = " << fmtNum(c.conductorDiameterMm, 2)
            << " mm | D_ext = " << fmtNum(c.overallDiameterMm, 2)
            << " mm | GMR = " << fmtNum(c.gmrMm, 3) << " mm" << (cs.gmrWasAutoCalculated ? " (calc.)" : "")
            << " | Skin(T/D) = " << fmtNum(c.skinRatioTD, 3) << "\n";
        out << "    - Geometria e Instalação: ......... Meio = " << installationToLabelPtBr(cs.effectiveInstall)
            << " | X = " << fmtNum(r.x_m, 3) << " m | Y_ref = " << fmtNum(r.y_m, 3) << " m";
        if (cs.effectiveInstall == InstallationMethod::Overhead) {
            out << " | Flecha = " << fmtNum(cs.calculatedSagM, 3) << " m"
                << (input.autoCalculateSag ? " (calc. mecânica)" : "")
                << " | h_média = " << fmtNum(cs.averageHeightOrDepthM, 3) << " m";
        } else {
            out << " | Profundidade = " << fmtNum(std::abs(cs.averageHeightOrDepthM), 3) << " m";
        }
        if (r.numSubconductors > 1) {
            out << " | Feixe: " << r.numSubconductors << "x (esp. " << fmtNum(r.bundleSpacing_m, 2) << " m)";
        }
        out << "\n";

        if (c.family == CableFamily::CoveredCompact) {
            out << "    - Cobertura Protetora: ............ " << c.insulationMaterial
                << ", espessura = " << fmtNum(c.insulationThicknessMm, 2)
                << " mm, eps_r = " << fmtNum(c.relativePermittivity, 2)
                << ", rho_térm = " << fmtNum(c.thermalResInsulationKmW, 2) << " K.m/W\n";
        } else if (c.family == CableFamily::InsulatedUnderground) {
            out << "    - Isolação e Blindagem: ........... " << c.insulationMaterial
                << " (esp. " << fmtNum(c.insulationThicknessMm, 2) << " mm, D_isol = "
                << fmtNum(c.diameterOverInsulationMm, 2) << " mm, eps_r = " << fmtNum(c.relativePermittivity, 2) << ") | ";
            if (c.shieldType == ShieldType::ConcentricNeutral) {
                out << "Neutro Concêntrico (" << c.numShieldWires << " fios x "
                    << fmtNum(c.shieldWireDiameterMm, 2) << " mm de " << c.shieldMaterial << ")";
            } else if (c.shieldType == ShieldType::TapeShield) {
                out << "Fita Metálica (" << c.shieldMaterial << ", esp. T = "
                    << fmtNum(c.shieldTapeThicknessMm, 3) << " mm, sobrepos. " << fmtNum(c.shieldTapeOverlapPct, 1) << "%)";
            }
            out << " | R_blind = " << fmtNum(cs.shieldResistanceOhmKm, 4)
                << " Ohm/km, GMR_blind = " << fmtNum(cs.shieldGmrMm, 3) << " mm\n";
        }

        // Ampacidade para Temperatura de Projeto e Impedância Própria de Laço
        const auto& amp = cs.ampacity;
        out << "    - Resistências Elétricas: ......... Rcc(20°C) = " << fmtNum(c.rDc20OhmKm, 5)
            << " Ohm/km (alpha20 = " << fmtNum(c.alpha20PerC, 5) << " /°C) -> Rcc(" << fmtNum(input.operatingTempC, 1)
            << "°C) = " << fmtNum(amp.rDcOpOhmKm, 5) << " Ohm/km | ys = " << fmtNum(amp.skinEffectYs, 4)
            << ", yp = " << fmtNum(amp.proximityEffectYp, 4) << " -> Rca(" << fmtNum(input.operatingTempC, 1)
            << "°C) = " << fmtNum(amp.rAcOpOhmKm, 5) << " Ohm/km\n";
        out << "    - Reatância Interna e Laço Solo: .. X_int = " << fmtNum(cs.internalReactanceOhmKm, 5)
            << " Ohm/km | Impedância Própria de Laço Z_ii = " << fmtCpxRect(cs.selfLoopImpedanceOhmKm, 5) << " Ohm/km\n";
        out << "    - AMPACIDADE NA TEMP. DE PROJETO: . I_adm(" << fmtNum(input.operatingTempC, 1) << "°C / T_amb "
            << fmtNum(input.ambientTempC, 1) << "°C) = " << fmtNum(amp.admissiblePhaseCurrentA, 1) << " A";
        if (r.numSubconductors > 1) {
            out << " (" << fmtNum(amp.admissibleCurrentPerSubA, 1) << " A/subcondutor)";
        }
        if (amp.catalogAmpacityA > 0.0) {
            out << " [Ref. Catálogo: " << fmtNum(amp.catalogAmpacityA, 0) << " A]";
        }
        out << " | Método: " << amp.methodUsed << "\n";
        if (amp.T4_KmW > 0.0) {
            out << "      * Detalhe Térmico NBR 11301: .... T1 = " << fmtNum(amp.T1_KmW, 3)
                << ", T3 = " << fmtNum(amp.T3_KmW, 3) << ", T4 = " << fmtNum(amp.T4_KmW, 3)
                << " K.m/W | lambda1 = " << fmtNum(amp.lambda1, 4)
                << " | Wd = " << fmtNum(amp.wdDielectricWm, 3) << " W/m\n";
        } else {
            out << "      * Detalhe Térmico IEEE 738: ..... q_conv = " << fmtNum(amp.qcConvectiveWm, 2)
                << " W/m, q_rad = " << fmtNum(amp.qrRadiativeWm, 2)
                << " W/m, q_sol = " << fmtNum(amp.qsSolarWm, 2) << " W/m\n";
        }

        // Curto-Circuito do Condutor e da Blindagem (em T_amb e em T_op)
        const auto& sc = cs.shortCircuit;
        out << "    - CURTO-CIRCUITO DO CONDUTOR (t = " << fmtNum(sc.faultDurationS, 2)
            << " s, T_lim = " << fmtNum(sc.condLimitTempC, 0) << "°C, S_ef = " << fmtNum(sc.condEffectiveAreaMm2, 2) << " mm²):\n";
        out << "      * Partindo de T_amb (" << fmtNum(input.ambientTempC, 1) << "°C): ... Icc_cond = "
            << fmtNum(sc.iccCondFromAmb_kA, 2) << " kA  (k = " << fmtNum(sc.kFactorCondAmb, 1) << " A.s^0.5/mm²)\n";
        out << "      * Partindo de T_proj (" << fmtNum(input.operatingTempC, 1) << "°C): .. Icc_cond = "
            << fmtNum(sc.iccCondFromOp_kA, 2) << " kA  (k = " << fmtNum(sc.kFactorCondOp, 1)
            << " A.s^0.5/mm² | Icc_1s = " << fmtNum(sc.iccCond1sFromOp_kA, 2) << " kA)\n";

        if (sc.hasMetallicShield) {
            out << "    - CURTO-CIRCUITO DA BLINDAGEM METÁLICA (t = " << fmtNum(sc.faultDurationS, 2)
                << " s, T_lim = " << fmtNum(sc.shieldLimitTempC, 0) << "°C, S_blind = "
                << fmtNum(sc.shieldEffectiveAreaMm2, 2) << " mm², eps_IEC60949 = " << fmtNum(sc.nonAdiabaticEpsilon, 3) << "):\n";
            out << "      * Partindo de T_amb (" << fmtNum(input.ambientTempC, 1) << "°C): ... Adiabático (IEC 60724) = "
                << fmtNum(sc.iccShieldAdiabAmb_kA, 2) << " kA | Não-Adiabático (IEC 60949) = "
                << fmtNum(sc.iccShieldNonAdiabAmb_kA, 2) << " kA\n";
            out << "      * Partindo de T_blind (" << fmtNum(sc.shieldInitialOpTempC, 1) << "°C): . Adiabático (IEC 60724) = "
                << fmtNum(sc.iccShieldAdiabOp_kA, 2) << " kA | Não-Adiabático (IEC 60949) = "
                << fmtNum(sc.iccShieldNonAdiabOp_kA, 2) << " kA\n";
        }
        out << "\n";
    }

    // =========================================================================
    // SEÇÃO 3: PARÂMETROS DE SEQUÊNCIA POSITIVA E ZERO (SEM KRON vs. COM REDUÇÃO DE KRON)
    // =========================================================================
    out << "3. PARÂMETROS DE SEQUÊNCIA POSITIVA E ZERO (ANTES E APÓS REDUÇÃO DE KRON)\n";
    out << sepDash << "\n";
    for (const auto& cir : result.circuits) {
        out << ">>> CIRCUITO TRIFÁSICO #" << cir.circuitId << " <<<\n\n";

        auto printSeqBlock = [&](const std::string& title, const SequenceSet& s) {
            out << "  " << title << "\n";
            out << "    [Sequência Positiva / Direta]\n";
            out << "      * Z1 (Ohm/km): ....... " << fmtCpxRect(s.z1_ohm_km, 5) << "   (" << fmtCpxPolar(s.z1_ohm_km, 4) << ")\n";
            out << "      * Z1 (pu/km): ........ " << fmtCpxRect(s.z1_pu_km, 6) << "\n";
            out << "      * C1 (nF/km | uF/km):  " << fmtNum(s.c1_nF_km, 4) << " nF/km  |  " << fmtNum(s.c1_nF_km * 1.0e-3, 6) << " uF/km\n";
            out << "      * Y1 (uS/km): ........ " << fmtCpxRect(s.y1_uS_km, 4) << " uS/km\n";
            out << "      * Y1 (pu/km): ........ " << fmtCpxRect(s.y1_pu_km, 6) << "\n";
            out << "      * Totais (" << fmtNum(input.lineLengthKm, 2) << " km): Z1_tot = " << fmtCpxRect(s.z1_total_ohm, 4)
                << " Ohm (" << fmtCpxRect(s.z1_total_pu, 5) << " pu) | C1_tot = " << fmtNum(s.c1_total_uF, 4)
                << " uF | Y1_tot = " << fmtCpxRect(s.y1_total_pu, 5) << " pu\n";

            out << "    [Sequência Zero / Homopolar]\n";
            out << "      * Z0 (Ohm/km): ....... " << fmtCpxRect(s.z0_ohm_km, 5) << "   (" << fmtCpxPolar(s.z0_ohm_km, 4) << ")\n";
            out << "      * Z0 (pu/km): ........ " << fmtCpxRect(s.z0_pu_km, 6) << "\n";
            out << "      * C0 (nF/km | uF/km):  " << fmtNum(s.c0_nF_km, 4) << " nF/km  |  " << fmtNum(s.c0_nF_km * 1.0e-3, 6) << " uF/km\n";
            out << "      * Y0 (uS/km): ........ " << fmtCpxRect(s.y0_uS_km, 4) << " uS/km\n";
            out << "      * Y0 (pu/km): ........ " << fmtCpxRect(s.y0_pu_km, 6) << "\n";
            out << "      * Totais (" << fmtNum(input.lineLengthKm, 2) << " km): Z0_tot = " << fmtCpxRect(s.z0_total_ohm, 4)
                << " Ohm (" << fmtCpxRect(s.z0_total_pu, 5) << " pu) | C0_tot = " << fmtNum(s.c0_total_uF, 4)
                << " uF | Y0_tot = " << fmtCpxRect(s.y0_total_pu, 5) << " pu\n\n";
        };

        printSeqBlock("3.1 Valores Primitivos de Fase (SEM Redução de Kron de Guardas/Mensageiros/Blindagens):", cir.withoutKron);
        printSeqBlock("3.2 Valores Reduzidos de Kron (COM Guardas/Mensageiros/Blindagens Aterrados, Vg = 0):", cir.withKron);

        // Quadripolo ABCD equivalente da linha
        const auto& q = cir.abcdKron;
        out << "  3.3 Parâmetros Distribuídos e Quadripolo Equivalente ABCD (Sequência Positiva - Kron):\n";
        out << "      * Impedância Característica (Zc): . " << fmtCpxRect(q.zc_characteristic_ohm, 3) << " Ohm ("
            << fmtCpxPolar(q.zc_characteristic_ohm, 3) << ") | SIL = " << fmtNum(q.sil_mva, 2) << " MW\n";
        out << "      * Constante de Propagação (gamma):  " << fmtCpxRect(q.gamma_per_km, 6) << " /km\n";
        out << "      * Modelo Pi-Nominal (Média): ...... A = D = " << fmtCpxRect(q.A_pi, 6)
            << " | B = " << fmtCpxRect(q.B_pi, 4) << " Ohm | C = " << fmtCpxRect(q.C_pi * 1.0e6, 4) << " uS\n";
        out << "      * Modelo Hiperbólico Exato (Longa): A = D = " << fmtCpxRect(q.A_long, 6)
            << " | B = " << fmtCpxRect(q.B_long, 4) << " Ohm | C = " << fmtCpxRect(q.C_long * 1.0e6, 4) << " uS\n\n";
    }

    // =========================================================================
    // SEÇÃO 4: ACOPLAMENTO MÚTUO ENTRE CIRCUITOS MÚLTIPLOS (Z0m, C0m, Y0m)
    // =========================================================================
    if (!result.mutualCouplings.empty()) {
        out << "4. ACOPLAMENTO MÚTUO HOMOPOLAR ENTRE CIRCUITOS NA MESMA ESTRUTURA / VALA\n";
        out << sepDash << "\n";
        for (const auto& mut : result.mutualCouplings) {
            out << "  Par [Circuito " << mut.circuitA << " <-> Circuito " << mut.circuitB << "]:\n";
            out << "    * Z0m (Sem Kron): ...... " << fmtCpxRect(mut.z0m_withoutKron_ohm_km, 5) << " Ohm/km\n";
            out << "    * Z0m (Com Kron): ...... " << fmtCpxRect(mut.z0m_withKron_ohm_km, 5) << " Ohm/km  ("
                << fmtCpxRect(mut.z0m_withKron_pu_km, 6) << " pu/km)\n";
            out << "    * Z0m Total (" << fmtNum(input.lineLengthKm, 2) << " km): . " << fmtCpxRect(mut.z0m_total_ohm, 4)
                << " Ohm  (" << fmtCpxRect(mut.z0m_total_pu, 5) << " pu)\n";
            out << "    * C0m / Y0m (Com Kron):  " << fmtNum(mut.c0m_withKron_nF_km, 4) << " nF/km  |  "
                << fmtCpxRect(mut.y0m_withKron_uS_km, 4) << " uS/km\n\n";
        }
    }

    // =========================================================================
    // SEÇÃO 5: MATRIZES COMPLETAS DE FASE [Z_abc], [C_abc] E [Y_abc] (COM KRON)
    // =========================================================================
    const size_t nPh = result.phaseLabels.size();
    out << "5. MATRIZES COMPLETAS DE FASE APÓS REDUÇÃO DE KRON (" << nPh << "x" << nPh << ")\n";
    out << sepDash << "\n";

    out << "  5.1 Matriz de Impedância Série de Fase [Z_abc] em [Ohm/km]:\n";
    for (size_t i = 0; i < nPh; ++i) {
        out << "    [" << std::setw(3) << result.phaseLabels[i] << "] ";
        for (size_t j = 0; j < nPh; ++j) {
            out << std::setw(24) << fmtCpxRect(result.zPhaseWithKron_ohm_km(i, j), 4) << "  ";
        }
        out << "\n";
    }
    out << "\n";

    out << "  5.2 Matriz de Capacitâncias Nodais de Fase [C_abc] em [nF/km]:\n";
    for (size_t i = 0; i < nPh; ++i) {
        out << "    [" << std::setw(3) << result.phaseLabels[i] << "] ";
        for (size_t j = 0; j < nPh; ++j) {
            out << std::setw(12) << fmtNum(result.cPhaseWithKron_nF_km(i, j), 4) << "  ";
        }
        out << "\n";
    }
    out << "\n";

    out << "  5.3 Matriz de Admitância Shunt de Fase [Y_abc] em [uS/km]:\n";
    for (size_t i = 0; i < nPh; ++i) {
        out << "    [" << std::setw(3) << result.phaseLabels[i] << "] ";
        for (size_t j = 0; j < nPh; ++j) {
            out << std::setw(22) << fmtCpxRect(result.yPhaseWithKron_uS_km(i, j), 4) << "  ";
        }
        out << "\n";
    }
    out << sepEq << "\n";

    return out.str();
}

} // namespace LineCalc
