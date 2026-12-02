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
 * @brief Motor eletromagnético principal do sistema:
 * - Linhas aéreas convencionais (circuito simples, duplo/múltiplo, feixes de N subcondutores, cabos guarda contínuos ou seccionados);
 * - Redes aéreas compactas com cabos protegidos/semi-isolados (espaçador losangular + mensageiro aterrado);
 * - Redes subterrâneas / eletrodutos / galerias com cabos isolados blindados (Neutro Concêntrico e Fita Metálica, matriz 6x6 / 7x7 / 12x12);
 * - Extração simultânea dos parâmetros ANTES e DEPOIS da Redução de Kron, componentes simétricas, mútua Z0m e quadripolos ABCD.
 */
class LineParameters {
public:
    static SystemCalculationResult calculate(const SystemInput& input);
};

} // namespace LineCalc
