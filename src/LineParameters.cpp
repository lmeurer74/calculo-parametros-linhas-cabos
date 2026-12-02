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
#include "LineParameters.hpp"

#include "ConductorModel.hpp"
#include "LineGeometry.hpp"
#include "SymmetricalComponents.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>

namespace LineCalc {

namespace {

// Representa um condutor elementar físico na matriz primitiva (subcondutor, guarda, mensageiro ou blindagem)
struct PrimitiveConductor {
    int groupIndex = 0;         // Índice do grupo lógico (fase ou condutor aterrado)
    size_t sourceRowIdx = 0;    // Linha original na Grid
    bool isShieldOfPhase = false;
    double x_m = 0.0;
    double y_m = 10.0;          // > 0 aéreo (altura média); < 0 subsolo
    double rAcOhmKm = 0.1;      // Resistência longitudinal efetiva [Ohm/km]
    double gmrM = 0.005;        // Raio Médio Geométrico [m]
    double outerRadiusM = 0.01; // Raio externo para potencial eletrostático de Maxwell [m]
    double shieldCouplingDistM = 0.0; // Distância coaxial Rb entre veia central e sua própria blindagem [m]
};

struct LogicalGroup {
    bool isPhase = true;
    int circuitId = 1;
    ConductorRole role = ConductorRole::PhaseA;
    size_t sourceRowIdx = 0;
    bool eliminateInZ = false;
    bool eliminateInP = false;
    bool isUndergroundShieldedPhase = false;
    double confinedCapFm = 0.0; // Capacitância confinada C_0 [F/m] quando isUndergroundShieldedPhase == true
    std::string label;
    std::vector<size_t> primIndices;
};

} // namespace

SystemCalculationResult LineParameters::calculate(const SystemInput& input) {
    if (input.rows.empty()) {
        throw std::invalid_argument("A grade de condutores está vazia. Adicione ao menos as fases do circuito.");
    }

    SystemCalculationResult out;
    out.zBaseOhm = (input.sBaseMva > 1.0e-9) ? ((input.vBaseKv * input.vBaseKv) / input.sBaseMva) : 1.0;
    out.yBaseS = (out.zBaseOhm > 1.0e-12) ? (1.0 / out.zBaseOhm) : 1.0;

    const size_t nRows = input.rows.size();
    std::vector<ConductorRowInput> resolvedRows = input.rows;
    std::vector<InstallationMethod> effInstalls(nRows);
    std::vector<double> sagsM(nRows, 0.0);
    std::vector<double> effYm(nRows, 0.0);
    std::vector<bool> gmrAuto(nRows, false);
    std::vector<bool> skinAuto(nRows, false);

    // 1. Resolução geométrica e construtiva de todas as linhas da Grid
    for (size_t i = 0; i < nRows; ++i) {
        bool gAuto = false, sAuto = false;
        ConductorModel::resolveMissingParameters(resolvedRows[i].cable, gAuto, sAuto, out.technicalNotes);
        gmrAuto[i] = gAuto;
        skinAuto[i] = sAuto;

        effInstalls[i] = LineGeometry::resolveInstallation(resolvedRows[i].installation, resolvedRows[i].y_m);
        LineGeometry::computeSagAndEffectiveY(resolvedRows[i], effInstalls[i], input, sagsM[i], effYm[i]);
    }

    const double shieldTempC = ConductorModel::resolveShieldTemperature(input);

    if (input.operatingTempC <= input.ambientTempC) {
        out.technicalNotes.push_back(
            "ATENÇÃO: A Temperatura de Projeto do Condutor (T_op) está menor ou igual à Temperatura Ambiente (T_amb). "
            "Como não há elevação térmica permissível (Delta_T = T_op - T_amb <= 0 °C), a ampacidade em regime permanente resulta em 0,0 A.");
    }

    // 2. Cálculo de Ampacidade, Curto-Circuito e Resumo Individual para cada linha da Grid
    out.conductorSummaries.resize(nRows);
    for (size_t i = 0; i < nRows; ++i) {
        ConductorCalculatedSummary sum;
        sum.rowIndex = i;
        sum.resolvedInput = resolvedRows[i];
        sum.effectiveInstall = effInstalls[i];
        sum.calculatedSagM = sagsM[i];
        sum.averageHeightOrDepthM = effYm[i];
        sum.gmrWasAutoCalculated = gmrAuto[i];
        sum.skinWasAutoCalculated = skinAuto[i];

        if (resolvedRows[i].cable.family == CableFamily::InsulatedUnderground &&
            resolvedRows[i].cable.shieldType != ShieldType::None) {
            double rbMm = 0.0;
            ConductorModel::calculateShieldParameters(resolvedRows[i].cable, shieldTempC,
                                                      sum.shieldResistanceOhmKm, sum.shieldGmrMm, rbMm);
        }

        sum.ampacity = ConductorModel::calculateAmpacity(i, resolvedRows, effInstalls, effYm, input);
        sum.shortCircuit = ConductorModel::calculateShortCircuit(resolvedRows[i].cable, input);

        if (isPhaseRole(resolvedRows[i].role) && input.operatingTempC > input.ambientTempC &&
            sum.ampacity.admissiblePhaseCurrentA <= 0.0) {
            out.technicalNotes.push_back(
                "ATENÇÃO: No condutor '" + resolvedRows[i].cable.name +
                "', o ganho de calor externo (radiação solar / perdas dielétricas) já atinge ou supera T_op mesmo sem corrente; "
                "verifique T_op, T_amb e a radiação solar na Aba 2.");
        }

        // Calcula também X_int e Z_ii de laço com o solo para exibição transparente no relatório técnico
        const double omega = 2.0 * Constants::PI * input.frequencyHz;
        const double factorIndKm = (omega * Constants::MU_0 / (2.0 * Constants::PI)) * 1000.0;
        const double rCondMm = std::max(0.1, 0.5 * resolvedRows[i].cable.conductorDiameterMm);
        const double gmrMm = std::max(0.05, resolvedRows[i].cable.gmrMm);
        if (rCondMm > gmrMm) {
            sum.internalReactanceOhmKm = factorIndKm * std::log(rCondMm / gmrMm);
        }
        const double gmrM = gmrMm * 1.0e-3;
        const double rSelfKm = isPhaseRole(resolvedRows[i].role)
                             ? sum.ampacity.rAcOpOhmKm
                             : ConductorModel::calculateRacAtTemp(resolvedRows[i].cable, input.ambientTempC + 5.0,
                                                                  input.frequencyHz, 10.0, input.skinFactorKs,
                                                                  input.proximityFactorKp, false);
        if (input.earthMethod == EarthReturnMethod::DubantonDeri) {
            const Complex jUnit(0.0, 1.0);
            const Complex pCpx = std::sqrt(Complex(input.earthResistivityOhmM, 0.0) / (jUnit * omega * Constants::MU_0));
            const Complex num = 2.0 * (Complex(std::abs(effYm[i]), 0.0) + pCpx);
            sum.selfLoopImpedanceOhmKm = Complex(rSelfKm, 0.0) + jUnit * factorIndKm * std::log(num / gmrM);
        } else {
            const double dR = Constants::PI * Constants::PI * input.frequencyHz * 1.0e-4;
            const double De = 658.87 * std::sqrt(input.earthResistivityOhmM / std::max(1.0, input.frequencyHz));
            sum.selfLoopImpedanceOhmKm = Complex(rSelfKm + dR, factorIndKm * std::log(De / gmrM));
        }

        out.conductorSummaries[i] = std::move(sum);
    }

    // 3. Construção dos Grupos Lógicos (Fases primeiro, seguidas por Guardas/Mensageiros/Blindagens)
    std::vector<LogicalGroup> groups;
    std::vector<PrimitiveConductor> prims;

    // 3a. Grupos de Fases (ordenados por circuitId e depois PhaseA, PhaseB, PhaseC)
    std::vector<size_t> phaseRowIndices;
    for (size_t i = 0; i < nRows; ++i) {
        if (isPhaseRole(resolvedRows[i].role)) {
            phaseRowIndices.push_back(i);
        }
    }
    std::stable_sort(phaseRowIndices.begin(), phaseRowIndices.end(), [&](size_t a, size_t b) {
        if (resolvedRows[a].circuitId != resolvedRows[b].circuitId) {
            return resolvedRows[a].circuitId < resolvedRows[b].circuitId;
        }
        return static_cast<int>(resolvedRows[a].role) < static_cast<int>(resolvedRows[b].role);
    });

    if (phaseRowIndices.empty()) {
        throw std::invalid_argument("Nenhum condutor de Fase (A, B ou C) foi configurado na grade.");
    }

    // Armazena temporariamente blindagens geradas pelas fases subterrâneas para adicionar após as fases
    struct PendingShield {
        size_t sourceRowIdx;
        double x_m;
        double y_m;
        double rShieldOhmKm;
        double gmrShieldM;
        double couplingDistM;
        bool eliminateInZ;
        std::string label;
    };
    std::vector<PendingShield> pendingShields;

    for (size_t idx : phaseRowIndices) {
        const auto& row = resolvedRows[idx];
        const auto& sum = out.conductorSummaries[idx];
        LogicalGroup grp;
        grp.isPhase = true;
        grp.circuitId = std::max(1, row.circuitId);
        grp.role = row.role;
        grp.sourceRowIdx = idx;

        std::string roleLetter = (row.role == ConductorRole::PhaseA) ? "A"
                               : ((row.role == ConductorRole::PhaseB) ? "B" : "C");
        grp.label = roleLetter + std::to_string(grp.circuitId);

        const int grpId = static_cast<int>(groups.size());

        if (row.cable.family == CableFamily::InsulatedUnderground && row.cable.shieldType != ShieldType::None) {
            grp.isUndergroundShieldedPhase = true;
            grp.confinedCapFm = ConductorModel::calculateInsulatedCableCapacitanceFm(row.cable);

            double rShield = 0.0, gmrShieldMm = 1.0, rbMm = 1.0;
            ConductorModel::calculateShieldParameters(row.cable, shieldTempC, rShield, gmrShieldMm, rbMm);

            PrimitiveConductor pc;
            pc.groupIndex = grpId;
            pc.sourceRowIdx = idx;
            pc.isShieldOfPhase = false;
            pc.x_m = row.x_m;
            pc.y_m = effYm[idx];
            pc.rAcOhmKm = sum.ampacity.rAcOpOhmKm;
            pc.gmrM = std::max(1.0e-5, row.cable.gmrMm * 1.0e-3);
            pc.outerRadiusM = std::max(1.0e-4, 0.5 * row.cable.overallDiameterMm * 1.0e-3);
            pc.shieldCouplingDistM = std::max(1.0e-4, rbMm * 1.0e-3);

            grp.primIndices.push_back(prims.size());
            prims.push_back(pc);

            PendingShield ps;
            ps.sourceRowIdx = idx;
            ps.x_m = row.x_m;
            ps.y_m = effYm[idx];
            ps.rShieldOhmKm = rShield;
            ps.gmrShieldM = std::max(1.0e-5, gmrShieldMm * 1.0e-3);
            ps.couplingDistM = pc.shieldCouplingDistM;
            ps.eliminateInZ = (row.grounding == GroundingMode::SolidBothEnds);
            ps.label = "Blind_" + grp.label;
            pendingShields.push_back(ps);
        } else {
            // Condutor aéreo nu ou protegido de rede compacta (expande feixe se N > 1)
            auto subCoords = LineGeometry::expandBundleSubconductors(row.x_m, effYm[idx], row);
            for (const auto& xy : subCoords) {
                PrimitiveConductor pc;
                pc.groupIndex = grpId;
                pc.sourceRowIdx = idx;
                pc.isShieldOfPhase = false;
                pc.x_m = xy.first;
                pc.y_m = xy.second;
                pc.rAcOhmKm = sum.ampacity.rAcOpOhmKm;
                pc.gmrM = std::max(1.0e-5, row.cable.gmrMm * 1.0e-3);
                // Para rede compacta, overallDiameterMm já contém o diâmetro sobre a cobertura polimérica!
                pc.outerRadiusM = std::max(1.0e-4, 0.5 * row.cable.overallDiameterMm * 1.0e-3);
                grp.primIndices.push_back(prims.size());
                prims.push_back(pc);
            }
        }
        groups.push_back(std::move(grp));
    }

    // 3b. Adiciona as blindagens metálicas das fases subterrâneas como grupos aterrados
    for (const auto& ps : pendingShields) {
        LogicalGroup sGrp;
        sGrp.isPhase = false;
        sGrp.circuitId = 0;
        sGrp.role = ConductorRole::Neutral;
        sGrp.sourceRowIdx = ps.sourceRowIdx;
        sGrp.eliminateInZ = ps.eliminateInZ;
        sGrp.eliminateInP = false; // O campo elétrico já está confinado analiticamente em confinedCapFm
        sGrp.label = ps.label;

        const int grpId = static_cast<int>(groups.size());
        PrimitiveConductor pc;
        pc.groupIndex = grpId;
        pc.sourceRowIdx = ps.sourceRowIdx;
        pc.isShieldOfPhase = true;
        pc.x_m = ps.x_m;
        pc.y_m = ps.y_m;
        pc.rAcOhmKm = ps.rShieldOhmKm;
        pc.gmrM = ps.gmrShieldM;
        pc.outerRadiusM = ps.couplingDistM;
        pc.shieldCouplingDistM = ps.couplingDistM;

        sGrp.primIndices.push_back(prims.size());
        prims.push_back(pc);
        groups.push_back(std::move(sGrp));
    }

    // 3c. Adiciona Cabos Guarda, Mensageiros e Neutros explícitos da Grid
    for (size_t i = 0; i < nRows; ++i) {
        if (isPhaseRole(resolvedRows[i].role)) continue;
        const auto& row = resolvedRows[i];

        LogicalGroup gGrp;
        gGrp.isPhase = false;
        gGrp.circuitId = 0;
        gGrp.role = row.role;
        gGrp.sourceRowIdx = i;
        // Se aterrado continuamente: sofre Kron em Z e em P; se seccionado: ignora em Z e reduz em P (Parte 1.docx Seção 1.2)
        gGrp.eliminateInZ = (row.grounding == GroundingMode::SolidBothEnds);
        gGrp.eliminateInP = (effInstalls[i] == InstallationMethod::Overhead);
        gGrp.label = roleToLabelPtBr(row.role) + "_" + std::to_string(i + 1);

        const int grpId = static_cast<int>(groups.size());
        auto subCoords = LineGeometry::expandBundleSubconductors(row.x_m, effYm[i], row);
        for (const auto& xy : subCoords) {
            PrimitiveConductor pc;
            pc.groupIndex = grpId;
            pc.sourceRowIdx = i;
            pc.isShieldOfPhase = false;
            pc.x_m = xy.first;
            pc.y_m = xy.second;
            // Cabos guarda/mensageiro operam próximos da temperatura ambiente
            pc.rAcOhmKm = ConductorModel::calculateRacAtTemp(row.cable, input.ambientTempC + 5.0,
                                                             input.frequencyHz, 10.0, input.skinFactorKs,
                                                             input.proximityFactorKp, false);
            pc.gmrM = std::max(1.0e-5, row.cable.gmrMm * 1.0e-3);
            pc.outerRadiusM = std::max(1.0e-4, 0.5 * row.cable.overallDiameterMm * 1.0e-3);
            gGrp.primIndices.push_back(prims.size());
            prims.push_back(pc);
        }
        groups.push_back(std::move(gGrp));
    }

    // 4. Construção da Matriz Primitiva de Impedância Série [Z_prim] em [Ohm/km]
    const size_t M = prims.size();
    ComplexMatrix zPrim(M, M, Complex(0.0, 0.0));

    const double omega = 2.0 * Constants::PI * input.frequencyHz;
    const double factorIndKm = (omega * Constants::MU_0 / (2.0 * Constants::PI)) * 1000.0; // omega * 2e-4 [Ohm/km]
    const Complex jUnit(0.0, 1.0);
    const Complex pComplex = std::sqrt(Complex(input.earthResistivityOhmM, 0.0) /
                                       (jUnit * omega * Constants::MU_0)); // Profundidade complexa de Dubanton/Deri [m]
    const double deltaRCarson = Constants::PI * Constants::PI * input.frequencyHz * 1.0e-4; // [Ohm/km]
    const double DeCarson = 658.87 * std::sqrt(input.earthResistivityOhmM / std::max(1.0, input.frequencyHz)); // [m]

    for (size_t i = 0; i < M; ++i) {
        for (size_t k = i; k < M; ++k) {
            Complex zVal(0.0, 0.0);
            if (i == k) {
                const double gmr = prims[i].gmrM;
                if (input.earthMethod == EarthReturnMethod::DubantonDeri) {
                    const double hAbs = std::abs(prims[i].y_m);
                    const Complex num = 2.0 * (Complex(hAbs, 0.0) + pComplex);
                    zVal = Complex(prims[i].rAcOhmKm, 0.0) + jUnit * factorIndKm * std::log(num / gmr);
                } else {
                    zVal = Complex(prims[i].rAcOhmKm + deltaRCarson, factorIndKm * std::log(DeCarson / gmr));
                }
            } else {
                // Determina a distância geométrica direta d_ik entre os condutores i e k
                double dik = 0.0;
                if (prims[i].sourceRowIdx == prims[k].sourceRowIdx &&
                    prims[i].isShieldOfPhase != prims[k].isShieldOfPhase) {
                    // Par condutor de fase e sua própria blindagem concêntrica/fita no mesmo cabo!
                    dik = std::max(prims[i].shieldCouplingDistM, prims[k].shieldCouplingDistM);
                } else {
                    dik = std::hypot(prims[i].x_m - prims[k].x_m, prims[i].y_m - prims[k].y_m);
                    double minAllowed = std::max(prims[i].outerRadiusM, prims[k].outerRadiusM);
                    if (dik < minAllowed) dik = minAllowed;
                }

                if (input.earthMethod == EarthReturnMethod::DubantonDeri) {
                    const double dx = prims[i].x_m - prims[k].x_m;
                    const double sumH = std::abs(prims[i].y_m) + std::abs(prims[k].y_m);
                    const Complex vert = Complex(sumH, 0.0) + 2.0 * pComplex;
                    const Complex distImg = std::sqrt(vert * vert + Complex(dx * dx, 0.0));
                    zVal = jUnit * factorIndKm * std::log(distImg / dik);
                } else {
                    zVal = Complex(deltaRCarson, factorIndKm * std::log(DeCarson / dik));
                }
            }
            zPrim(i, k) = zVal;
            zPrim(k, i) = zVal;
        }
    }

    // 5. Redução Matricial dos Feixes de Subcondutores para a ordem dos Grupos Lógicos
    const size_t G = groups.size();
    ComplexMatrix zGroup(G, G, Complex(0.0, 0.0));
    for (size_t p = 0; p < G; ++p) {
        for (size_t q = p; q < G; ++q) {
            Complex sumZ(0.0, 0.0);
            for (size_t iSub : groups[p].primIndices) {
                for (size_t jSub : groups[q].primIndices) {
                    sumZ += zPrim(iSub, jSub);
                }
            }
            const double denom = static_cast<double>(groups[p].primIndices.size() * groups[q].primIndices.size());
            zGroup(p, q) = sumZ / denom;
            zGroup(q, p) = zGroup(p, q);
        }
    }

    // 6. Partição e Redução de Kron em [Z] (obtendo simultaneamente Sem Kron e Com Kron)
    std::vector<size_t> phaseGroupIndices;
    std::vector<size_t> elimZGroupIndices;
    for (size_t g = 0; g < G; ++g) {
        if (groups[g].isPhase) {
            phaseGroupIndices.push_back(g);
            out.phaseLabels.push_back(groups[g].label);
        } else if (groups[g].eliminateInZ) {
            elimZGroupIndices.push_back(g);
        }
    }

    out.hasGroundOrShieldElimination = !elimZGroupIndices.empty();
    out.zPhaseWithoutKron_ohm_km = zGroup.submatrix(phaseGroupIndices, phaseGroupIndices);
    out.zPhaseWithKron_ohm_km = zGroup.kronReduce(phaseGroupIndices, elimZGroupIndices);

    // 7. Construção da Matriz de Capacitância [C_abc] e Admitância [Y_abc] (Sem Kron e Com Kron)
    const size_t nPh = phaseGroupIndices.size();
    out.cPhaseWithoutKron_nF_km = RealMatrix(nPh, nPh, 0.0);
    out.cPhaseWithKron_nF_km = RealMatrix(nPh, nPh, 0.0);

    // Coleta os grupos aéreos que participam do acoplamento eletrostático externo de Maxwell no ar
    std::vector<size_t> aerialPhaseGroups;
    std::vector<size_t> aerialGroundGroups;
    for (size_t g = 0; g < G; ++g) {
        const auto& grp = groups[g];
        if (grp.isPhase) {
            if (!grp.isUndergroundShieldedPhase && effInstalls[grp.sourceRowIdx] == InstallationMethod::Overhead) {
                aerialPhaseGroups.push_back(g);
            }
        } else if (grp.eliminateInP) {
            aerialGroundGroups.push_back(g);
        }
    }

    // 7a. Subsistema aéreo via Coeficientes de Potencial de Maxwell [P]
    if (!aerialPhaseGroups.empty()) {
        std::vector<size_t> allAerialGroups = aerialPhaseGroups;
        allAerialGroups.insert(allAerialGroups.end(), aerialGroundGroups.begin(), aerialGroundGroups.end());

        // Coleta todos os subcondutores aéreos
        std::vector<size_t> aerialPrims;
        std::vector<std::vector<size_t>> localPrimMap(allAerialGroups.size());
        for (size_t ag = 0; ag < allAerialGroups.size(); ++ag) {
            for (size_t pIdx : groups[allAerialGroups[ag]].primIndices) {
                localPrimMap[ag].push_back(aerialPrims.size());
                aerialPrims.push_back(pIdx);
            }
        }

        const size_t Ma = aerialPrims.size();
        RealMatrix pPrim(Ma, Ma, 0.0);
        const double kMaxwell = 1.0 / (2.0 * Constants::PI * Constants::EPS_0); // [m/F]

        for (size_t i = 0; i < Ma; ++i) {
            const auto& ci = prims[aerialPrims[i]];
            const double hi = std::max(0.5, std::abs(ci.y_m));
            for (size_t k = i; k < Ma; ++k) {
                double pVal = 0.0;
                if (i == k) {
                    pVal = kMaxwell * std::log((2.0 * hi) / ci.outerRadiusM);
                } else {
                    const auto& ck = prims[aerialPrims[k]];
                    const double hk = std::max(0.5, std::abs(ck.y_m));
                    const double dx = ci.x_m - ck.x_m;
                    const double dik = std::max(ci.outerRadiusM + ck.outerRadiusM, std::hypot(dx, hi - hk));
                    const double Dik = std::hypot(dx, hi + hk);
                    pVal = kMaxwell * std::log(Dik / dik);
                }
                pPrim(i, k) = pVal;
                pPrim(k, i) = pVal;
            }
        }

        // Redução de feixes em [P]
        const size_t Ga = allAerialGroups.size();
        RealMatrix pGroup(Ga, Ga, 0.0);
        for (size_t p = 0; p < Ga; ++p) {
            for (size_t q = p; q < Ga; ++q) {
                double sumP = 0.0;
                for (size_t iSub : localPrimMap[p]) {
                    for (size_t jSub : localPrimMap[q]) {
                        sumP += pPrim(iSub, jSub);
                    }
                }
                double denom = static_cast<double>(localPrimMap[p].size() * localPrimMap[q].size());
                pGroup(p, q) = sumP / denom;
                pGroup(q, p) = pGroup(p, q);
            }
        }

        std::vector<size_t> keepP(aerialPhaseGroups.size());
        for (size_t i = 0; i < aerialPhaseGroups.size(); ++i) keepP[i] = i;
        std::vector<size_t> elimP;
        for (size_t i = aerialPhaseGroups.size(); i < Ga; ++i) elimP.push_back(i);

        if (!elimP.empty()) out.hasGroundOrShieldElimination = true;

        RealMatrix pWithoutKron = pGroup.submatrix(keepP, keepP);
        RealMatrix pWithKron = pGroup.kronReduce(keepP, elimP);

        RealMatrix cAerNoKron = pWithoutKron.inverse(); // [F/m]
        RealMatrix cAerKron = pWithKron.inverse();      // [F/m]

        // Copia para as posições globais das fases em [nF/km] (1 F/m = 1e12 nF/km)
        for (size_t ia = 0; ia < aerialPhaseGroups.size(); ++ia) {
            size_t globalI = aerialPhaseGroups[ia]; // como grupos de fase são 0..nPh-1, coincide com o índice de fase
            for (size_t ja = 0; ja < aerialPhaseGroups.size(); ++ja) {
                size_t globalJ = aerialPhaseGroups[ja];
                out.cPhaseWithoutKron_nF_km(globalI, globalJ) = cAerNoKron(ia, ja) * 1.0e12;
                out.cPhaseWithKron_nF_km(globalI, globalJ) = cAerKron(ia, ja) * 1.0e12;
            }
        }
    }

    // 7b. Fases subterrâneas com blindagem metálica (campo 100% confinado: matriz diagonal C_0, mútuas nulas)
    for (size_t ph = 0; ph < nPh; ++ph) {
        const auto& grp = groups[phaseGroupIndices[ph]];
        if (grp.isUndergroundShieldedPhase) {
            const double c0_nF_km = grp.confinedCapFm * 1.0e12;
            out.cPhaseWithoutKron_nF_km(ph, ph) = c0_nF_km;
            out.cPhaseWithKron_nF_km(ph, ph) = c0_nF_km;
        }
    }

    // 7c. Admitância Shunt [Y_abc] = j * omega * [C_abc] em [uS/km] (1 nF/km * rad/s -> 1e-3 uS/km)
    out.yPhaseWithoutKron_uS_km = ComplexMatrix(nPh, nPh, Complex(0.0, 0.0));
    out.yPhaseWithKron_uS_km = ComplexMatrix(nPh, nPh, Complex(0.0, 0.0));
    for (size_t i = 0; i < nPh; ++i) {
        for (size_t j = 0; j < nPh; ++j) {
            out.yPhaseWithoutKron_uS_km(i, j) = Complex(0.0, omega * out.cPhaseWithoutKron_nF_km(i, j) * 1.0e-3);
            out.yPhaseWithKron_uS_km(i, j) = Complex(0.0, omega * out.cPhaseWithKron_nF_km(i, j) * 1.0e-3);
        }
    }

    // 8. Agrupamento por Circuito Trifásico (Fortescue Sem Kron, Com Kron e Quadripolo ABCD)
    std::map<int, std::vector<size_t>> circuitToPhasePos;
    for (size_t ph = 0; ph < nPh; ++ph) {
        circuitToPhasePos[groups[phaseGroupIndices[ph]].circuitId].push_back(ph);
    }

    std::vector<int> validThreePhaseCircuits;
    for (const auto& kv : circuitToPhasePos) {
        const int cid = kv.first;
        const auto& pos = kv.second;
        if (pos.size() != 3) {
            std::ostringstream oss;
            oss << "Circuito " << cid << " possui " << pos.size()
                << " fase(s) configurada(s). A decomposição simétrica trifásica requer exatamente 3 fases (A, B, C).";
            out.technicalNotes.push_back(oss.str());
            continue;
        }

        validThreePhaseCircuits.push_back(cid);
        CircuitElectricalResult cRes;
        cRes.circuitId = cid;

        ComplexMatrix z3NoKron = out.zPhaseWithoutKron_ohm_km.submatrix(pos, pos);
        RealMatrix c3NoKron = out.cPhaseWithoutKron_nF_km.submatrix(pos, pos);
        ComplexMatrix y3NoKron = out.yPhaseWithoutKron_uS_km.submatrix(pos, pos);

        ComplexMatrix z3Kron = out.zPhaseWithKron_ohm_km.submatrix(pos, pos);
        RealMatrix c3Kron = out.cPhaseWithKron_nF_km.submatrix(pos, pos);
        ComplexMatrix y3Kron = out.yPhaseWithKron_uS_km.submatrix(pos, pos);

        cRes.withoutKron = SymmetricalComponents::computeSequenceSet(
            z3NoKron, c3NoKron, y3NoKron, input.isTransposed, input.lineLengthKm, out.zBaseOhm, out.yBaseS);
        cRes.withKron = SymmetricalComponents::computeSequenceSet(
            z3Kron, c3Kron, y3Kron, input.isTransposed, input.lineLengthKm, out.zBaseOhm, out.yBaseS);
        cRes.abcdKron = SymmetricalComponents::computeQuadripole(
            cRes.withKron, input.lineLengthKm, input.vBaseKv);

        out.circuits.push_back(std::move(cRes));
    }

    // 9. Acoplamento Mútuo Homopolar (Z0m, C0m, Y0m) entre todos os pares de circuitos trifásicos
    for (size_t ia = 0; ia < validThreePhaseCircuits.size(); ++ia) {
        for (size_t ib = ia + 1; ib < validThreePhaseCircuits.size(); ++ib) {
            int cA = validThreePhaseCircuits[ia];
            int cB = validThreePhaseCircuits[ib];
            const auto& posA = circuitToPhasePos[cA];
            const auto& posB = circuitToPhasePos[cB];

            ComplexMatrix zMutNoKron = out.zPhaseWithoutKron_ohm_km.submatrix(posA, posB);
            ComplexMatrix zMutKron = out.zPhaseWithKron_ohm_km.submatrix(posA, posB);
            RealMatrix cMutKron = out.cPhaseWithKron_nF_km.submatrix(posA, posB);

            out.mutualCouplings.push_back(SymmetricalComponents::computeMutualCoupling(
                cA, cB, zMutNoKron, zMutKron, cMutKron, input.frequencyHz, input.lineLengthKm, out.zBaseOhm));
        }
    }

    return out;
}

} // namespace LineCalc
