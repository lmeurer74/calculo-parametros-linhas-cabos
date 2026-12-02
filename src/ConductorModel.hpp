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
 * @brief Modelos físicos, elétricos, térmicos e termomecânicos de condutores e blindagens:
 * - Preenchimento analítico de dados ausentes de catálogo (GMR, Skin_TD, Rcc20, diâmetros e camadas);
 * - Correção de resistência CC/CA por temperatura, efeito pelicular (y_s) e proximidade (y_p);
 * - Parâmetros equivalentes de blindagens subterrâneas (Neutro Concêntrico e Fita Metálica no SI);
 * - Dimensionamento de Ampacidade na temperatura de projeto (IEEE 738 / NBR 5422 e ABNT NBR 11301);
 * - Suportabilidade de Curto-Circuito de condutores e blindagens (IEC 60724 e IEC 60949).
 */
class ConductorModel {
public:
    // Resolve valores deixados como zero/nulo no cadastro aplicando equações da literatura técnica
    static void resolveMissingParameters(ConductorRecord& rec,
                                         bool& outGmrCalculated,
                                         bool& outSkinCalculated,
                                         std::vector<std::string>& notes);

    // Calcula analiticamente o GMR [mm] pela geometria dos fios concêntricos ou compactados
    static double calculateAnalyticalGmrMm(const ConductorRecord& rec);

    // Calcula analiticamente a relação tubular T/D (Skin_TD)
    static double calculateAnalyticalSkinTD(const ConductorRecord& rec);

    // Retorna o coeficiente térmico padrão alpha20 [1/°C] a partir do material
    static double defaultAlpha20ForMaterial(const std::string& material);

    // Retorna a resistividade elétrica a 20 °C [Ohm·m] a partir do material
    static double resistivity20ForMaterial(const std::string& material);

    // Resistência em corrente contínua corrigida para a temperatura T [°C], em [Ohm/km]
    static double calculateRdcAtTemp(double rDc20OhmKm, double alpha20, double tempC);

    // Efeito pelicular y_s e efeito de proximidade y_p conforme NBR 11301 / IEC 60287
    static void calculateSkinAndProximity(const ConductorRecord& rec,
                                          double rDcTempOhmKm,
                                          double freqHz,
                                          double spacingM,
                                          double ksUser,
                                          double kpUser,
                                          bool includeProximity,
                                          double& outYs,
                                          double& outYp);

    // Resistência CA efetiva na temperatura de operação [Ohm/km]
    static double calculateRacAtTemp(const ConductorRecord& rec,
                                     double tempC,
                                     double freqHz,
                                     double spacingM,
                                     double ksUser,
                                     double kpUser,
                                     bool includeProximity,
                                     double* outYs = nullptr,
                                     double* outYp = nullptr);

    // Temperatura efetiva de operação da blindagem metálica [°C]
    static double resolveShieldTemperature(const SystemInput& sys);

    // Calcula resistência longitudinal [Ohm/km], GMR equivalente [mm] e raio de acoplamento R_b [mm] da blindagem
    static void calculateShieldParameters(const ConductorRecord& rec,
                                          double shieldTempC,
                                          double& outShieldResOhmKm,
                                          double& outShieldGmrMm,
                                          double& outCouplingRadiusMm);

    // Calcula a capacitância própria confinada C_0 [F/m] de cabo isolado subterrâneo blindado
    static double calculateInsulatedCableCapacitanceFm(const ConductorRecord& rec);

    // Dimensionamento completo da Ampacidade na temperatura de projeto para uma linha da Grid
    static AmpacityResult calculateAmpacity(size_t targetRowIdx,
                                            const std::vector<ConductorRowInput>& resolvedRows,
                                            const std::vector<InstallationMethod>& effectiveInstalls,
                                            const std::vector<double>& effectiveY_m,
                                            const SystemInput& sys);

    // Dimensionamento completo de Curto-Circuito (condutor e blindagem) em T_amb e em T_projeto
    static ShortCircuitResult calculateShortCircuit(const ConductorRecord& rec,
                                                    const SystemInput& sys);
};

} // namespace LineCalc
