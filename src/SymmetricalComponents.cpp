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
#include "SymmetricalComponents.hpp"

#include <cmath>

namespace LineCalc {

static void buildFortescueMatrices(ComplexMatrix& outAs, ComplexMatrix& outAsInv) {
    const Complex a(-0.5, 0.5 * std::sqrt(3.0));
    const Complex a2(-0.5, -0.5 * std::sqrt(3.0));
    const Complex one(1.0, 0.0);
    const Complex inv3(1.0 / 3.0, 0.0);

    outAs = ComplexMatrix(3, 3);
    outAs(0, 0) = one; outAs(0, 1) = one; outAs(0, 2) = one;
    outAs(1, 0) = one; outAs(1, 1) = a2;  outAs(1, 2) = a;
    outAs(2, 0) = one; outAs(2, 1) = a;   outAs(2, 2) = a2;

    outAsInv = ComplexMatrix(3, 3);
    outAsInv(0, 0) = one * inv3; outAsInv(0, 1) = one * inv3; outAsInv(0, 2) = one * inv3;
    outAsInv(1, 0) = one * inv3; outAsInv(1, 1) = a * inv3;   outAsInv(1, 2) = a2 * inv3;
    outAsInv(2, 0) = one * inv3; outAsInv(2, 1) = a2 * inv3;  outAsInv(2, 2) = a * inv3;
}

SequenceSet SymmetricalComponents::computeSequenceSet(const ComplexMatrix& z3x3_ohm_km,
                                                      const RealMatrix& c3x3_nF_km,
                                                      const ComplexMatrix& y3x3_uS_km,
                                                      bool isTransposed,
                                                      double lineLengthKm,
                                                      double zBaseOhm,
                                                      double yBaseS) {
    SequenceSet seq;
    if (z3x3_ohm_km.rows() != 3 || z3x3_ohm_km.cols() != 3) {
        return seq;
    }

    ComplexMatrix zWork = z3x3_ohm_km;
    RealMatrix cWork = c3x3_nF_km;
    ComplexMatrix yWork = y3x3_uS_km;

    if (isTransposed) {
        // Linha idealmente transposta: média aritmética dos termos próprios e mútuos
        const Complex zs = (zWork(0, 0) + zWork(1, 1) + zWork(2, 2)) / 3.0;
        const Complex zm = (zWork(0, 1) + zWork(1, 2) + zWork(2, 0)) / 3.0;
        const double cs = (cWork(0, 0) + cWork(1, 1) + cWork(2, 2)) / 3.0;
        const double cm = (cWork(0, 1) + cWork(1, 2) + cWork(2, 0)) / 3.0;
        const Complex ys = (yWork(0, 0) + yWork(1, 1) + yWork(2, 2)) / 3.0;
        const Complex ym = (yWork(0, 1) + yWork(1, 2) + yWork(2, 0)) / 3.0;

        for (size_t i = 0; i < 3; ++i) {
            for (size_t j = 0; j < 3; ++j) {
                zWork(i, j) = (i == j) ? zs : zm;
                cWork(i, j) = (i == j) ? cs : cm;
                yWork(i, j) = (i == j) ? ys : ym;
            }
        }
    }

    ComplexMatrix As, AsInv;
    buildFortescueMatrices(As, AsInv);

    seq.z012_ohm_km = AsInv * zWork * As;

    ComplexMatrix yInS_km(3, 3);
    for (size_t i = 0; i < 3; ++i) {
        for (size_t j = 0; j < 3; ++j) {
            yInS_km(i, j) = yWork(i, j) * 1.0e-6; // Converte uS/km para S/km
        }
    }
    seq.y012_S_km = AsInv * yInS_km * As;

    // Extrai diagonais principais (0 = Sequência Zero, 1 = Sequência Positiva)
    seq.z0_ohm_km = seq.z012_ohm_km(0, 0);
    seq.z1_ohm_km = seq.z012_ohm_km(1, 1);

    const double csAvg = (cWork(0, 0) + cWork(1, 1) + cWork(2, 2)) / 3.0;
    const double cmAvg = (cWork(0, 1) + cWork(1, 2) + cWork(2, 0)) / 3.0;
    seq.c1_nF_km = csAvg - cmAvg; // Como cmAvg é negativo na matriz nodal de Maxwell, C1 = Cs - Cm = Cs + |Cm|
    seq.c0_nF_km = csAvg + 2.0 * cmAvg;

    seq.y0_uS_km = seq.y012_S_km(0, 0) * 1.0e6;
    seq.y1_uS_km = seq.y012_S_km(1, 1) * 1.0e6;

    const double safeZBase = (zBaseOhm > 1.0e-9) ? zBaseOhm : 1.0;
    const double safeYBase = (yBaseS > 1.0e-12) ? yBaseS : 1.0;

    seq.z1_pu_km = seq.z1_ohm_km / safeZBase;
    seq.z0_pu_km = seq.z0_ohm_km / safeZBase;
    seq.y1_pu_km = (seq.y1_uS_km * 1.0e-6) / safeYBase;
    seq.y0_pu_km = (seq.y0_uS_km * 1.0e-6) / safeYBase;

    // Valores totais integrados ao longo do comprimento L [km]
    seq.z1_total_ohm = seq.z1_ohm_km * lineLengthKm;
    seq.z0_total_ohm = seq.z0_ohm_km * lineLengthKm;
    seq.z1_total_pu = seq.z1_total_ohm / safeZBase;
    seq.z0_total_pu = seq.z0_total_ohm / safeZBase;

    seq.c1_total_uF = (seq.c1_nF_km * lineLengthKm) * 1.0e-3;
    seq.c0_total_uF = (seq.c0_nF_km * lineLengthKm) * 1.0e-3;
    seq.y1_total_uS = seq.y1_uS_km * lineLengthKm;
    seq.y0_total_uS = seq.y0_uS_km * lineLengthKm;
    seq.y1_total_pu = (seq.y1_total_uS * 1.0e-6) / safeYBase;
    seq.y0_total_pu = (seq.y0_total_uS * 1.0e-6) / safeYBase;

    return seq;
}

QuadripoleABCD SymmetricalComponents::computeQuadripole(const SequenceSet& seqPos,
                                                        double lineLengthKm,
                                                        double vBaseKv) {
    QuadripoleABCD q;
    const Complex zPerKm = seqPos.z1_ohm_km;
    const Complex yPerKm = seqPos.y1_uS_km * 1.0e-6; // [S/km]

    const Complex Z_tot = zPerKm * lineLengthKm;
    const Complex Y_tot = yPerKm * lineLengthKm;

    // 1. Linha Curta
    q.A_short = Complex(1.0, 0.0);
    q.B_short = Z_tot;
    q.C_short = Complex(0.0, 0.0);
    q.D_short = Complex(1.0, 0.0);

    // 2. Linha Média (Modelo Pi-Nominal)
    const Complex yzHalf = (Y_tot * Z_tot) * 0.5;
    q.A_pi = Complex(1.0, 0.0) + yzHalf;
    q.D_pi = q.A_pi;
    q.B_pi = Z_tot;
    q.C_pi = Y_tot * (Complex(1.0, 0.0) + (Y_tot * Z_tot) * 0.25);

    // 3. Linha Longa (Parâmetros Distribuídos Hiperbólicos Exatos)
    if (std::abs(yPerKm) > 1.0e-15 && std::abs(zPerKm) > 1.0e-15) {
        q.gamma_per_km = std::sqrt(zPerKm * yPerKm);
        q.zc_characteristic_ohm = std::sqrt(zPerKm / yPerKm);
        const Complex gammaL = q.gamma_per_km * lineLengthKm;
        q.A_long = std::cosh(gammaL);
        q.D_long = q.A_long;
        q.B_long = q.zc_characteristic_ohm * std::sinh(gammaL);
        q.C_long = std::sinh(gammaL) / q.zc_characteristic_ohm;
        if (std::abs(q.zc_characteristic_ohm) > 1.0e-6) {
            q.sil_mva = (vBaseKv * vBaseKv) / std::abs(q.zc_characteristic_ohm);
        }
    } else {
        q.A_long = q.A_pi;
        q.B_long = q.B_pi;
        q.C_long = q.C_pi;
        q.D_long = q.D_pi;
    }
    return q;
}

MutualCouplingResult SymmetricalComponents::computeMutualCoupling(int circuitA,
                                                                  int circuitB,
                                                                  const ComplexMatrix& zMutualWithoutKron_ohm_km,
                                                                  const ComplexMatrix& zMutualWithKron_ohm_km,
                                                                  const RealMatrix& cMutualWithKron_nF_km,
                                                                  double freqHz,
                                                                  double lineLengthKm,
                                                                  double zBaseOhm) {
    MutualCouplingResult mut;
    mut.circuitA = circuitA;
    mut.circuitB = circuitB;

    ComplexMatrix As, AsInv;
    buildFortescueMatrices(As, AsInv);

    if (zMutualWithoutKron_ohm_km.rows() == 3 && zMutualWithoutKron_ohm_km.cols() == 3) {
        ComplexMatrix z012NoKron = AsInv * zMutualWithoutKron_ohm_km * As;
        mut.z0m_withoutKron_ohm_km = z012NoKron(0, 0);
    }

    if (zMutualWithKron_ohm_km.rows() == 3 && zMutualWithKron_ohm_km.cols() == 3) {
        ComplexMatrix z012Kron = AsInv * zMutualWithKron_ohm_km * As;
        mut.z0m_withKron_ohm_km = z012Kron(0, 0);
        const double safeZBase = (zBaseOhm > 1.0e-9) ? zBaseOhm : 1.0;
        mut.z0m_withKron_pu_km = mut.z0m_withKron_ohm_km / safeZBase;
        mut.z0m_total_ohm = mut.z0m_withKron_ohm_km * lineLengthKm;
        mut.z0m_total_pu = mut.z0m_total_ohm / safeZBase;
    }

    if (cMutualWithKron_nF_km.rows() == 3 && cMutualWithKron_nF_km.cols() == 3) {
        double sumAbsC = 0.0;
        for (size_t i = 0; i < 3; ++i) {
            for (size_t j = 0; j < 3; ++j) {
                sumAbsC += std::abs(cMutualWithKron_nF_km(i, j));
            }
        }
        mut.c0m_withKron_nF_km = sumAbsC / 3.0;
        const double omega = 2.0 * Constants::PI * freqHz;
        mut.y0m_withKron_uS_km = Complex(0.0, omega * mut.c0m_withKron_nF_km * 1.0e-3);
    }

    return mut;
}

} // namespace LineCalc
