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

namespace LineCalc {

/**
 * @brief Transformação de Fortescue (Componentes Simétricas 0, 1, 2),
 * médias de transposição, acoplamento mútuo homopolar Z0m/C0m entre circuitos
 * e cálculo de parâmetros distribuídos / quadripolo ABCD.
 */
class SymmetricalComponents {
public:
    // Calcula SequenceSet (Z1, Z0, C1, C0, Y1, Y0 em SI, pu/km e totais) para um bloco 3x3 de fase
    static SequenceSet computeSequenceSet(const ComplexMatrix& z3x3_ohm_km,
                                          const RealMatrix& c3x3_nF_km,
                                          const ComplexMatrix& y3x3_uS_km,
                                          bool isTransposed,
                                          double lineLengthKm,
                                          double zBaseOhm,
                                          double yBaseS);

    // Calcula o quadripolo equivalente ABCD (Curta, Média Pi-Nominal e Longa Hiperbólica) para Z1 e Y1
    static QuadripoleABCD computeQuadripole(const SequenceSet& seqPos,
                                            double lineLengthKm,
                                            double vBaseKv);

    // Extrai o acoplamento mútuo homopolar (Z0m, C0m, Y0m) entre dois circuitos trifásicos
    static MutualCouplingResult computeMutualCoupling(int circuitA,
                                                      int circuitB,
                                                      const ComplexMatrix& zMutualWithoutKron_ohm_km,
                                                      const ComplexMatrix& zMutualWithKron_ohm_km,
                                                      const RealMatrix& cMutualWithKron_nF_km,
                                                      double freqHz,
                                                      double lineLengthKm,
                                                      double zBaseOhm);
};

} // namespace LineCalc
