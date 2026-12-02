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

#include "Types.hpp"
#include <string>
#include <vector>

namespace LineCalc {

// Família construtiva principal do condutor
enum class CableFamily {
    BareOverhead = 0,       // Condutor aéreo nu ou cabo guarda/para-raios (CA, CAA, CAL, CC, EHS, AW, OPGW)
    CoveredCompact = 1,     // Cabo coberto/protegido para rede aérea compacta (Spacer Cable - NBR 11873)
    InsulatedUnderground = 2 // Cabo isolado subterrâneo com blindagem metálica (NBR 7287 / 7286)
};

// Função elétrica do condutor na estrutura/vala
enum class ConductorRole {
    PhaseA = 0,     // Condutor de Fase A
    PhaseB = 1,     // Condutor de Fase B
    PhaseC = 2,     // Condutor de Fase C
    ShieldWire = 3, // Cabo Para-Raios / Guarda (linha aérea)
    Messenger = 4,  // Cabo Mensageiro de sustentação aterrado (rede compacta)
    Neutral = 5     // Condutor Neutro adicional aterrado (aéreo ou subterrâneo na vala)
};

// Meio de instalação para modelagem térmica e eletromagnética
enum class InstallationMethod {
    AutoByY = 0,           // Automático pela cota Y (Y >= 0: Aéreo; Y < 0: Diretamente Enterrado)
    Overhead = 1,          // Aéreo exposto ao tempo (vento e radiação solar)
    DirectBuried = 2,      // Diretamente enterrado no solo (fórmula de Kennelly)
    BuriedConduit = 3,     // Banco de eletrodutos não magnéticos enterrados no solo (NBR 11301)
    UndergroundGallery = 4 // Galeria subterrânea / canaleta ventilada com ar sem sol (NBR 11301 Tab. 6)
};

// Arranjo geométrico do feixe de subcondutores
enum class BundleArrangement {
    Single = 0,     // 1 condutor simples
    Horizontal = 1, // 2 subcondutores (horizontal ou inclinado por ângulo alfa)
    Triangular = 2, // 3 subcondutores em triângulo equilátero
    Square = 3,     // 4 subcondutores em quadrado regular
    Circular = 4    // N subcondutores em polígono circular regular
};

// Método de retorno pela terra para cálculo de impedância série
enum class EarthReturnMethod {
    DubantonDeri = 0,   // Profundidade complexa de Dubanton / Deri / Gary (EMTP - Dommel)
    ModifiedCarson = 1  // Equações Modificadas de Carson no SI (Kersting)
};

// Tipo construtivo de blindagem metálica em cabos isolados subterrâneos
enum class ShieldType {
    None = 0,              // Sem blindagem metálica (cabos nus ou protegidos de rede compacta)
    ConcentricNeutral = 1, // Coroa de k fios helicoidais (neutro concêntrico / fios de cobre)
    TapeShield = 2         // Blindagem em fita metálica contínua helicoidal de espessura T
};

// Condição longitudinal de aterramento (para-raios ou blindagem metálica)
enum class GroundingMode {
    SolidBothEnds = 0,          // Aterrado continuamente / nas duas pontas (sofre Redução de Kron em Z e P; gera lambda1')
    SinglePointOrSegmented = 1  // Seccionado/isolado (para-raios) ou Ponto Único / Cross-Bonding (sem corrente circulante longitudinal)
};

/**
 * @brief Registro unificado de condutor compatível com os três catálogos CSV:
 * condutores nus/para-raios, cabos protegidos (rede compacta) e cabos isolados subterrâneos.
 */
struct ConductorRecord {
    CableFamily family = CableFamily::BareOverhead;
    std::string typeCode = "CAA";            // Ex: CA, CAA, CAL, CC, EHS, AW, OPGW, CP-XLPE, XLPE-FIOS, EPR-FITA
    std::string seriesOrClass = "KCMIL";     // Série (AWG/KCMIL/Métrica) ou Classe de tensão (15, 25, 34.5, 8.7/15 kV...)
    std::string name = "";                   // Nome comercial / descrição única no catálogo
    std::string material = "ACSR_Al_Aco";    // Aluminio_1350, ACSR_Al_Aco, Liga_Al_6201, Cobre, Aco_Galvanizado, Alumoweld

    // Propriedades geométricas e construtivas do condutor metálico central
    double totalAreaMm2 = 0.0;       // Seção transversal total [mm²]
    double conductingAreaMm2 = 0.0;  // Seção efetiva condutora (ex: apenas alumínio no CAA p/ curto-circuito; 0 = igual total) [mm²]
    std::string stranding = "26/7";  // Formação (ex: 7, 19, 26/7, 54/7, 37 compactado)
    int numConductingStrands = 26;   // Número de fios condutores na coroa principal
    double strandDiameterMm = 0.0;   // Diâmetro individual dos fios condutores [mm] (0 = calculado automaticamente)
    double conductorDiameterMm = 0.0;// Diâmetro metálico externo do condutor (d_c) [mm]
    double weightKgPerM = 0.0;       // Massa linear total do cabo [kg/m]

    // Propriedades elétricas e térmicas primárias do condutor
    double rDc20OhmKm = 0.0;         // Resistência CC máxima a 20 °C [Ohm/km] (0 = calculada pela resistividade/seção)
    double gmrMm = 0.0;              // Raio Médio Geométrico individual do condutor [mm] (0 = calculado analiticamente)
    double alpha20PerC = 0.0;        // Coeficiente térmico de resistência a 20 °C [1/°C] (0 = padrão do material)
    double skinRatioTD = 0.5;        // Relação tubular T/D para efeito pelicular (0 = calculado automaticamente)
    double catalogAmpacityA = 0.0;   // Ampacidade nominal de referência de catálogo [A]
    double emissivity = 0.5;         // Coeficiente de emissividade térmica superficial (0.2 a 0.9)
    double solarAbsorptivity = 0.5;  // Coeficiente de absorção solar (sigma: 0.4 PE, 0.5 Al, 0.6 PVC)
    double maxOpTempC = 75.0;        // Temperatura máxima admissível contínua de catálogo [°C]
    double maxShortCircuitTempC = 200.0; // Temperatura limite de curto-circuito do condutor (theta_1) [°C]

    // Propriedades de cobertura (Rede Compacta) ou Isolação Principal (Subterrâneo)
    std::string insulationMaterial = "Nenhuma"; // Nenhuma, XLPE, EPR, PEAD, PVC
    double semiCondInnerMm = 0.0;    // Espessura da blindagem semicondutora interna [mm]
    double insulationThicknessMm = 0.0; // Espessura da cobertura (compacta) ou isolação plena (subterrâneo) [mm]
    double semiCondOuterMm = 0.0;    // Espessura da blindagem semicondutora externa [mm]
    double diameterOverInsulationMm = 0.0; // Diâmetro sobre a isolação/semicondutora (D_i) [mm] (0 = calculado)
    double relativePermittivity = 2.5;     // Permissividade dielétrica relativa (eps_r: XLPE=2.5, EPR=3.0)
    double tanDelta = 0.001;               // Fator de perdas dielétricas (tan delta)
    double thermalResInsulationKmW = 3.5;  // Resistividade térmica da isolação/cobertura (rho_1) [K·m/W]

    // Propriedades da blindagem metálica e capa externa (Cabos Isolados Subterrâneos)
    ShieldType shieldType = ShieldType::None;
    std::string shieldMaterial = "Cobre";  // Cobre, Aluminio, Chumbo
    int numShieldWires = 0;                // Número de fios k do neutro concêntrico
    double shieldWireDiameterMm = 0.0;     // Diâmetro individual d_s dos fios da blindagem [mm]
    double shieldTapeThicknessMm = 0.0;    // Espessura T da fita metálica [mm]
    double shieldTapeOverlapPct = 15.0;    // Taxa de sobreposição da fita metálica z_fita [%]
    std::string outerJacketMaterial = "PE";// Material da cobertura externa (PE, PVC, XLPE)
    double outerJacketThicknessMm = 0.0;   // Espessura da capa externa t_3 [mm]
    double thermalResJacketKmW = 3.5;      // Resistividade térmica da capa externa (rho_3) [K·m/W]
    double overallDiameterMm = 0.0;        // Diâmetro externo total do cabo (D_e) [mm] (0 = igual d_c ou calculado pelas camadas)
};

/**
 * @brief Linha individual configurada pelo usuário na Grid de Condutores da interface principal.
 */
struct ConductorRowInput {
    int circuitId = 1; // 1, 2, ... para fases; 0 para cabos guarda/mensageiros/neutros compartilhados
    ConductorRole role = ConductorRole::PhaseA;
    InstallationMethod installation = InstallationMethod::AutoByY;
    GroundingMode grounding = GroundingMode::SolidBothEnds;

    // Coordenadas geométricas na estrutura ou vala/galeria
    double x_m = 0.0;          // Coordenada horizontal X em relação ao centro de referência [m]
    double y_m = 10.0;         // Cota vertical Y na torre/poste (se >= 0) ou profundidade no subsolo (se < 0, ex: -0.90) [m]
    double sagOrMidSpan_m = 0.0; // Flecha informada no vão [m] (para cabos aéreos; se 0 e cálculo mecânico ativo, calcula catenária)
    double tensileLoadKgf = 1200.0; // Tração horizontal de esticamento T [kgf] usada quando o cálculo automático de flecha está ativo

    // Configuração de feixe (Bundle) para linhas aéreas de transmissão
    int numSubconductors = 1;
    double bundleSpacing_m = 0.45;
    double bundleAngle_deg = 0.0;
    BundleArrangement bundleArrangement = BundleArrangement::Single;

    // Registro completo do condutor (preenchido pelo catálogo e/ou ajustado na Grid)
    ConductorRecord cable;
};

/**
 * @brief Parâmetros globais, elétricos, ambientais, térmicos e de curto-circuito do projeto.
 */
struct SystemInput {
    std::string projectTitle = "Estudo de Parâmetros Elétricos e Ampacidade";

    // Parâmetros elétricos e bases do sistema
    double frequencyHz = 60.0;          // Frequência nominal f [Hz]
    double earthResistivityOhmM = 100.0;// Resistividade elétrica do solo rho_terra [Ohm·m]
    double lineLengthKm = 50.0;         // Comprimento total da linha/alimentador L [km]
    double spanLengthM = 300.0;         // Vão médio horizontal entre estruturas L_vão [m]
    double vBaseKv = 138.0;             // Tensão base fase-fase nominal V_base [kV]
    double sBaseMva = 100.0;            // Potência base trifásica S_base [MVA]
    bool isTransposed = true;           // Linha idealmente transposta (true) ou não transposta (false)
    EarthReturnMethod earthMethod = EarthReturnMethod::DubantonDeri;

    // Critério de flecha aérea
    bool autoCalculateSag = false;      // Se true e flecha=0 na linha aérea, calcula mecanicamente via tração/vento/gelo
    double windPressureKgM2 = 45.0;     // Pressão aerodinâmica do vento p/ cálculo mecânico de flecha [kgf/m²]
    double iceThicknessMm = 0.0;        // Espessura radial de gelo [mm]

    // Condições ambientais e térmicas para Ampacidade na Temperatura de Projeto
    double ambientTempC = 30.0;         // Temperatura ambiente do ar/solo na condição de projeto T_amb [°C]
    double galleryAmbientTempC = 35.0;  // Temperatura ambiente interna em galeria subterrânea [°C]
    double operatingTempC = 75.0;       // Temperatura de operação/projeto do condutor T_op [°C]
    bool useCustomShieldTemp = false;   // Se true, usa shieldOperatingTempC fixo; se false, calcula T_blind = T_amb + 0.75*(T_op - T_amb)
    double shieldOperatingTempC = 70.0; // Temperatura de operação da blindagem metálica [°C]
    double windSpeedMs = 1.0;           // Velocidade do vento p/ resfriamento convectivo aéreo (IEEE 738) [m/s]
    double windAngleDeg = 90.0;         // Ângulo de incidência do vento sobre o cabo (90° = transversal) [graus]
    double altitudeM = 500.0;           // Altitude média da instalação sobre o nível do mar [m]
    double solarRadiationWm2 = 1000.0;  // Intensidade da radiação solar direta H [W/m²]

    // Parâmetros térmicos NBR 11301 / IEC 60287 (solo, eletrodutos e fatores ks/kp)
    double soilThermalResistivityKmW = 1.2; // Resistividade térmica do solo rho_solo [K·m/W]
    double conduitInnerDiamMm = 125.0;      // Diâmetro interno do eletroduto enterrado D_d [mm]
    double conduitOuterDiamMm = 140.0;      // Diâmetro externo do eletroduto enterrado D_o [mm]
    double conduitThermalResKmW = 6.0;      // Resistividade térmica da parede do eletroduto (PEAD/PVC) [K·m/W]
    double skinFactorKs = 1.0;              // Coeficiente ks da NBR 11301 (1.0 padrão; 0.435 Milliken)
    double proximityFactorKp = 1.0;         // Coeficiente kp da NBR 11301 (1.0 seco; 0.8 impregnado)
    bool forceDielectricLosses = false;     // Se true, inclui W_d mesmo quando U_0 < 127 kV
    bool overrideThermalResistances = false;// Sobreposição manual (Opção A) de T1, T3, T4 e lambda1
    double manualT1KmW = 0.5;
    double manualT3KmW = 0.2;
    double manualT4KmW = 1.0;
    double manualLambda1 = 0.0;

    // Parâmetros de Curto-Circuito (IEC 60724 / IEC 60949)
    double faultDurationS = 0.5;            // Tempo de eliminação do defeito t_cc [s]

    // Lista de condutores da estrutura/vala na Grid
    std::vector<ConductorRowInput> rows;
};

// Conjunto de parâmetros de sequência positiva e zero (por km, pu/km e totais para o comprimento L)
struct SequenceSet {
    Complex z1_ohm_km{0.0, 0.0};
    Complex z0_ohm_km{0.0, 0.0};
    Complex z1_pu_km{0.0, 0.0};
    Complex z0_pu_km{0.0, 0.0};

    double c1_nF_km = 0.0;
    double c0_nF_km = 0.0;
    Complex y1_uS_km{0.0, 0.0};
    Complex y0_uS_km{0.0, 0.0};
    Complex y1_pu_km{0.0, 0.0};
    Complex y0_pu_km{0.0, 0.0};

    // Totais integrados para o comprimento L da linha
    Complex z1_total_ohm{0.0, 0.0};
    Complex z0_total_ohm{0.0, 0.0};
    Complex z1_total_pu{0.0, 0.0};
    Complex z0_total_pu{0.0, 0.0};
    double c1_total_uF = 0.0;
    double c0_total_uF = 0.0;
    Complex y1_total_uS{0.0, 0.0};
    Complex y0_total_uS{0.0, 0.0};
    Complex y1_total_pu{0.0, 0.0};
    Complex y0_total_pu{0.0, 0.0};

    // Matrizes 3x3 de componentes simétricas completas (úteis para linhas não transpostas)
    ComplexMatrix z012_ohm_km;
    ComplexMatrix y012_S_km;
};

// Quadripolo equivalente ABCD (Sequência Positiva)
struct QuadripoleABCD {
    // Linha curta, média (Pi-Nominal) e longa (Parâmetros Distribuídos Hiperbólicos)
    Complex A_short{1.0, 0.0}, B_short{0.0, 0.0}, C_short{0.0, 0.0}, D_short{1.0, 0.0};
    Complex A_pi{1.0, 0.0}, B_pi{0.0, 0.0}, C_pi{0.0, 0.0}, D_pi{1.0, 0.0};
    Complex A_long{1.0, 0.0}, B_long{0.0, 0.0}, C_long{0.0, 0.0}, D_long{1.0, 0.0};
    Complex zc_characteristic_ohm{0.0, 0.0}; // Impedância característica (Surge Impedance) Z_c
    Complex gamma_per_km{0.0, 0.0};          // Constante de propagação gama [1/km]
    double sil_mva = 0.0;                    // Potência Natural (SIL = V_base^2 / |Z_c|) [MW]
};

// Resultado elétrico por circuito trifásico (antes e depois da Redução de Kron)
struct CircuitElectricalResult {
    int circuitId = 1;
    SequenceSet withoutKron; // Parâmetros considerando apenas a submatriz das fases (sem guardas/mensageiro/blindagens)
    SequenceSet withKron;    // Parâmetros após Redução de Kron dos condutores aterrados/blindagens
    QuadripoleABCD abcdKron; // Quadripolo calculado com os parâmetros reduzidos de Kron
};

// Acoplamento mútuo homopolar entre pares de circuitos na mesma estrutura/vala
struct MutualCouplingResult {
    int circuitA = 1;
    int circuitB = 2;
    Complex z0m_withoutKron_ohm_km{0.0, 0.0};
    Complex z0m_withKron_ohm_km{0.0, 0.0};
    Complex z0m_withKron_pu_km{0.0, 0.0};
    Complex z0m_total_ohm{0.0, 0.0};
    Complex z0m_total_pu{0.0, 0.0};
    double c0m_withKron_nF_km = 0.0;
    Complex y0m_withKron_uS_km{0.0, 0.0};
};

// Resultado detalhado de Ampacidade por linha da Grid
struct AmpacityResult {
    std::string methodUsed;         // "IEEE 738 / NBR 5422 (Aéreo Nu)" ou "ABNT NBR 11301 / IEC 60287"
    double rDcOpOhmKm = 0.0;        // R_cc(T_op) [Ohm/km]
    double skinEffectYs = 0.0;      // Fator de efeito pelicular y_s
    double proximityEffectYp = 0.0; // Fator de efeito de proximidade y_p
    double rAcOpOhmKm = 0.0;        // R_ca(T_op) = R_cc(T_op)*(1 + y_s + y_p) [Ohm/km]

    // Parcelas térmicas aéreas (IEEE 738) ou resistências térmicas (NBR 11301)
    double qcConvectiveWm = 0.0;    // Perda convectiva [W/m]
    double qrRadiativeWm = 0.0;     // Perda por radiação térmica [W/m]
    double qsSolarWm = 0.0;         // Ganho solar absorvido [W/m]
    double T1_KmW = 0.0;
    double T2_KmW = 0.0;
    double T3_KmW = 0.0;
    double T4_KmW = 0.0;
    double wdDielectricWm = 0.0;    // Perdas dielétricas W_d [W/m]
    double lambda1 = 0.0;           // Fator de perdas na blindagem metálica

    double catalogAmpacityA = 0.0;  // Ampacidade nominal original do catálogo [A]
    double admissibleCurrentPerSubA = 0.0; // Ampacidade admissível por subcondutor na T_op [A]
    double admissiblePhaseCurrentA = 0.0;  // Ampacidade total da fase (N * I_sub) na T_op [A]
};

// Resultado detalhado de Curto-Circuito por linha da Grid (em T_amb e em T_projeto)
struct ShortCircuitResult {
    double faultDurationS = 0.5;

    // Veia condutora principal
    double condEffectiveAreaMm2 = 0.0;
    double condLimitTempC = 200.0;
    double kFactorCondAmb = 0.0;      // Fator k partindo de T_amb [A·s^(1/2)/mm²]
    double kFactorCondOp = 0.0;       // Fator k partindo de T_op [A·s^(1/2)/mm²]
    double iccCondFromAmb_kA = 0.0;   // I_cc do condutor (theta_0 = T_amb) no tempo t_cc [kA]
    double iccCondFromOp_kA = 0.0;    // I_cc do condutor (theta_0 = T_op) no tempo t_cc [kA]
    double iccCond1sFromOp_kA = 0.0;  // I_cc de 1,0 s do condutor (theta_0 = T_op) [kA]

    // Blindagem metálica (aplicável a cabos isolados subterrâneos)
    bool hasMetallicShield = false;
    double shieldEffectiveAreaMm2 = 0.0;
    double shieldInitialOpTempC = 70.0;
    double shieldLimitTempC = 150.0;
    double nonAdiabaticEpsilon = 1.0; // Fator não-adiabático IEC 60949 (epsilon >= 1.0)
    double iccShieldAdiabAmb_kA = 0.0;   // Adiabático (IEC 60724) partindo de T_amb [kA]
    double iccShieldNonAdiabAmb_kA = 0.0;// Não-adiabático (IEC 60949) partindo de T_amb [kA]
    double iccShieldAdiabOp_kA = 0.0;    // Adiabático (IEC 60724) partindo de T_blind_op [kA]
    double iccShieldNonAdiabOp_kA = 0.0; // Não-adiabático (IEC 60949) partindo de T_blind_op [kA]
};

// Resumo individual calculado para cada linha da Grid (fases, guardas, mensageiros)
struct ConductorCalculatedSummary {
    size_t rowIndex = 0;
    ConductorRowInput resolvedInput;     // Entrada já com GMR, Skin_TD, diâmetros e flecha resolvidos
    InstallationMethod effectiveInstall = InstallationMethod::Overhead;
    double calculatedSagM = 0.0;         // Flecha efetivamente usada [m]
    double averageHeightOrDepthM = 0.0;  // Altura média h_média (>0) ou cota subterrânea (<0) [m]
    bool gmrWasAutoCalculated = false;
    bool skinWasAutoCalculated = false;
    double internalReactanceOhmKm = 0.0; // Reatância indutiva interna individual X_int [Ohm/km]
    Complex selfLoopImpedanceOhmKm{0.0, 0.0}; // Impedância própria de laço condutor-solo Z_ii [Ohm/km]
    double shieldResistanceOhmKm = 0.0;  // Se blindado: resistência da blindagem R_s [Ohm/km]
    double shieldGmrMm = 0.0;            // Se blindado: GMR da blindagem [mm]
    AmpacityResult ampacity;
    ShortCircuitResult shortCircuit;
};

/**
 * @brief Estrutura consolidada de todos os resultados do estudo elétrico, térmico e de curto-circuito.
 */
struct SystemCalculationResult {
    double zBaseOhm = 1.0;
    double yBaseS = 1.0;
    bool hasGroundOrShieldElimination = false; // Indica se houve cabos guarda/mensageiro/blindagens reduzidos por Kron

    std::vector<ConductorCalculatedSummary> conductorSummaries;

    // Matrizes de fase (dimensão N_fases x N_fases)
    std::vector<std::string> phaseLabels;
    ComplexMatrix zPhaseWithoutKron_ohm_km;
    ComplexMatrix zPhaseWithKron_ohm_km;
    RealMatrix cPhaseWithoutKron_nF_km;
    RealMatrix cPhaseWithKron_nF_km;
    ComplexMatrix yPhaseWithoutKron_uS_km;
    ComplexMatrix yPhaseWithKron_uS_km;

    // Resultados por circuito e acoplamentos mútuos entre circuitos
    std::vector<CircuitElectricalResult> circuits;
    std::vector<MutualCouplingResult> mutualCouplings;

    // Avisos técnicos gerados durante o cálculo (ex: parâmetros calculados automaticamente)
    std::vector<std::string> technicalNotes;
};

// Funções auxiliares de formatação de rótulos em Português do Brasil
inline std::string familyToLabelPtBr(CableFamily fam) {
    switch (fam) {
        case CableFamily::BareOverhead: return "Aéreo Nu / Guarda";
        case CableFamily::CoveredCompact: return "Protegido (Rede Compacta)";
        case CableFamily::InsulatedUnderground: return "Isolado Subterrâneo";
    }
    return "Aéreo Nu / Guarda";
}

inline std::string roleToLabelPtBr(ConductorRole role) {
    switch (role) {
        case ConductorRole::PhaseA: return "Fase A";
        case ConductorRole::PhaseB: return "Fase B";
        case ConductorRole::PhaseC: return "Fase C";
        case ConductorRole::ShieldWire: return "Guarda / Para-Raios";
        case ConductorRole::Messenger: return "Mensageiro (Compacta)";
        case ConductorRole::Neutral: return "Neutro Aterrado";
    }
    return "Fase A";
}

inline std::string installationToLabelPtBr(InstallationMethod inst) {
    switch (inst) {
        case InstallationMethod::AutoByY: return "Auto (pelo Y)";
        case InstallationMethod::Overhead: return "Aéreo";
        case InstallationMethod::DirectBuried: return "Diretamente Enterrado";
        case InstallationMethod::BuriedConduit: return "Eletroduto Enterrado";
        case InstallationMethod::UndergroundGallery: return "Galeria Subterrânea";
    }
    return "Auto (pelo Y)";
}

inline bool isPhaseRole(ConductorRole r) {
    return r == ConductorRole::PhaseA || r == ConductorRole::PhaseB || r == ConductorRole::PhaseC;
}

} // namespace LineCalc
