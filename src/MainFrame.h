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
#include "MainFrameBase.h"

#include <vector>

namespace LineCalc {

/**
 * @brief Janela principal da aplicação desktop wxWidgets:
 * Conecta a Grade interativa de condutores, o diálogo de Catálogo Mestre,
 * os parâmetros elétricos/ambientais/térmicos e o motor completo de cálculo.
 */
class MainFrame : public MainFrameBase {
public:
    explicit MainFrame(wxWindow* parent = nullptr);

    // Permite abrir diretamente um projeto .seproj passado pela linha de comando (associação no Windows)
    bool loadProjectFromFile(const std::string& filePath);

private:
    ConductorCatalogManager m_catalog;
    std::vector<ConductorRowInput> m_rowsData; // Sincronizado com m_gridConductors
    std::string m_currentProjectPath;
    int m_lastHoveredHeaderCol = -1;

    void setupConductorsGrid();
    void setupSummaryGrid();
    void populateGridFromRows();
    void writeSingleRowToGrid(int r, const ConductorRowInput& item);
    void syncGridEditsToRows();
    SystemInput buildSystemInputFromUi();
    void applySystemInputToUi(const SystemInput& sys);
    void reformatAllUiTextControls();
    void populateSummaryGrid(const SystemInput& input, const SystemCalculationResult& res);

    void openConductorPickerForRow(int rowIdx);
    void loadSelectedPreset(int presetIndex);
    void runCalculation(bool switchToResultsTab);

    // Eventos de interface
    void onOpenProject(wxCommandEvent& event);
    void onSaveProject(wxCommandEvent& event);
    void onDecimalSepChanged(wxCommandEvent& event);
    void onAutoSagToggled(wxCommandEvent& event);
    void onKeyDownGlobal(wxKeyEvent& event);
    void onLoadPreset(wxCommandEvent& event);
    void onAddRow(wxCommandEvent& event);
    void onDuplicateRow(wxCommandEvent& event);
    void onRemoveRow(wxCommandEvent& event);
    void onPickCableForSelectedRow(wxCommandEvent& event);
    void onViewGeometry(wxCommandEvent& event);
    void onGridCellLeftDClick(wxGridEvent& event);
    void onGridCellChanged(wxGridEvent& event);
    void onGridHeaderMotion(wxMouseEvent& event);

    void onCalculate(wxCommandEvent& event);
    void onOpenCatalogManager(wxCommandEvent& event);
    void onExportUnifiedCatalog(wxCommandEvent& event);
    void onCopyReport(wxCommandEvent& event);
    void onSaveReport(wxCommandEvent& event);
    void onAbout(wxCommandEvent& event);
    void onExit(wxCommandEvent& event);
};

} // namespace LineCalc
