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
 * @brief Persistência completa de projetos em arquivo XML estruturado (.seproj):
 * Salva apenas os parâmetros de entrada do estudo e a lista detalhada de condutores da grade
 * (sem salvar o relatório de saída), permitindo reabrir, editar e recalcular posteriormente.
 */
class ProjectSerializer {
public:
    static bool saveProject(const SystemInput& input,
                            const std::string& filePath,
                            std::string& outErrorMsg);

    static bool loadProject(const std::string& filePath,
                            SystemInput& outInput,
                            std::string& outErrorMsg);
};

} // namespace LineCalc
