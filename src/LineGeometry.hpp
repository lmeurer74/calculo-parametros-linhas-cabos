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

#include "ConductorCatalogManager.hpp"
#include "InputData.hpp"
#include <utility>
#include <vector>

namespace LineCalc {

/**
 * @brief Módulo geométrico e mecânico:
 * - Resolução do meio de instalação (Auto por Y vs explícito);
 * - Cálculo condicional da flecha mecânica sob vento/gelo e altura média equivalente (h_média);
 * - Expansão de subcondutores de feixes (Simples, Duplo, Triangular, Quadrado, Circular);
 * - Geradores de topologias padrão para preenchimento rápido na Grid.
 */
class LineGeometry {
public:
    // Resolve InstallationMethod quando configurado como AutoByY
    static InstallationMethod resolveInstallation(InstallationMethod method, double y_m);

    // Calcula a flecha vertical [m] e a cota média equivalente [m] para uma linha da Grid
    static void computeSagAndEffectiveY(const ConductorRowInput& row,
                                        InstallationMethod effectiveInst,
                                        const SystemInput& sys,
                                        double& outSagM,
                                        double& outEffectiveY_m);

    // Expande o baricentro (centerX, centerY) nos N subcondutores individuais do feixe
    static std::vector<std::pair<double, double>> expandBundleSubconductors(double centerX_m,
                                                                            double centerY_m,
                                                                            const ConductorRowInput& row);

    // Geradores de predefinições (templates) de topologias típicas de SEP usando cabos reais do catálogo
    static std::vector<ConductorRowInput> createConventionalSingleCircuit(const ConductorCatalogManager& cat);
    static std::vector<ConductorRowInput> createConventionalDoubleCircuit(const ConductorCatalogManager& cat);
    static std::vector<ConductorRowInput> createCompactSpacer15kV(const ConductorCatalogManager& cat);
    static std::vector<ConductorRowInput> createUndergroundTrefoil15kV(const ConductorCatalogManager& cat);
    static std::vector<ConductorRowInput> createUndergroundFlatGallery(const ConductorCatalogManager& cat);
};

} // namespace LineCalc
