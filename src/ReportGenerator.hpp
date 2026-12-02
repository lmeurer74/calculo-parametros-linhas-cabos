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

namespace LineCalc {

/**
 * @brief Gerador do relatório técnico detalhado em Português do Brasil:
 * Apresenta dados gerais e ambientais, ficha técnica completa de cada cabo informado,
 * parâmetros de Sequência Positiva e Sequência Zero (sem Kron e com Redução de Kron),
 * acoplamento mútuo entre circuitos, matrizes completas de fase, quadripolos ABCD,
 * dimensionamento de Ampacidade na temperatura de projeto e Suportabilidade de Curto-Circuito
 * do condutor e da blindagem (na temperatura ambiente e na temperatura de projeto).
 */
class ReportGenerator {
public:
    static std::string generateReport(const SystemInput& input,
                                      const SystemCalculationResult& result);
};

} // namespace LineCalc
