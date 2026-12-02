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

#include <wx/checkbox.h>
#include <wx/dialog.h>
#include <wx/grid.h>
#include <wx/notebook.h>
#include <wx/panel.h>
#include <wx/spinctrl.h>
#include <wx/stattext.h>
#include <utility>
#include <vector>

namespace LineCalc {

/**
 * @brief Dados físicos individuais expandidos (para a tabela de coordenadas e matriz d_ij).
 */
struct ExpandedVisualConductor {
    std::string id;
    int circuitId = 1;
    ConductorRole role = ConductorRole::PhaseA;
    CableFamily family = CableFamily::BareOverhead;
    InstallationMethod install = InstallationMethod::Overhead;
    ShieldType shieldType = ShieldType::None;

    double x_m = 0.0;
    double yRef_m = 0.0;      // Altura na torre/poste (>= 0) ou profundidade em vala/duto/galeria (< 0) [m]
    double yMidSpan_m = 0.0;  // Altura no meio do vão (Y_torre - Flecha) para cabos aéreos [m]
    double yAvg_m = 0.0;      // Altura média equivalente h_média = (2*Y_meio + Y_torre)/3 [m]
    double sag_m = 0.0;       // Flecha vertical [m]

    double condDiamMm = 0.0;
    double outerDiamMm = 0.0;
    double gmrMm = 0.0;
};

/**
 * @brief Grupo visual único por linha da Grade (evita rótulos duplicados em feixes de subcondutores,
 * mantendo nomenclatura fixa C1-A, C1-B, C1-C, Guarda, Mensageiro).
 */
struct VisualConductorGroup {
    std::string fixedLabel;   // Ex: "C1-A", "C1-B", "C1-C", "GW1", "Mensageiro", "Neutro"
    int circuitId = 1;
    ConductorRole role = ConductorRole::PhaseA;
    CableFamily family = CableFamily::BareOverhead;
    InstallationMethod install = InstallationMethod::Overhead;

    double xCenter_m = 0.0;
    double yRef_m = 0.0;      // Altura na estrutura/torre ou profundidade subterrânea (bolinhas cheias)
    double yMidSpan_m = 0.0;  // Altura no meio do vão com flecha (bolinhas vazadas sem preenchimento)
    double yAvg_m = 0.0;
    double sag_m = 0.0;
    double outerDiamMm = 0.0;

    std::vector<std::pair<double, double>> subCoordsTower;   // Coordenadas (x, y_ref) dos subcondutores
    std::vector<std::pair<double, double>> subCoordsMidSpan; // Coordenadas (x, y_meio) dos subcondutores
};

class GeometryCanvasPanel;

/**
 * @brief Janela interativa de visualização da geometria transversal dos condutores,
 * com bolinhas cheias na torre/galeria/vala, bolinhas sem preenchimento no meio do vão,
 * rótulos fixos sem sobreposição, escala de altura de fonte ajustável e exportação PNG.
 */
class GeometryViewerDialog : public wxDialog {
public:
    GeometryViewerDialog(wxWindow* parent, const SystemInput& sysInput);

private:
    SystemInput m_sysInput;
    std::vector<ExpandedVisualConductor> m_visualConds;
    std::vector<VisualConductorGroup> m_visualGroups;

    GeometryCanvasPanel* m_canvas = nullptr;
    wxCheckBox* m_chkShowMidSpanSag = nullptr;
    wxCheckBox* m_chkExpandBundles = nullptr;
    wxCheckBox* m_chkShowCoords = nullptr;
    wxSpinCtrl* m_spinFontSize = nullptr;
    wxStaticText* m_lblCursorCoords = nullptr;
    wxGrid* m_gridCoords = nullptr;
    wxGrid* m_gridDistances = nullptr;

    void rebuildVisualData();
    void populateTables();

    void onOptionToggled(wxCommandEvent& event);
    void onFontSizeChanged(wxSpinEvent& event);
    void onZoomIn(wxCommandEvent& event);
    void onZoomOut(wxCommandEvent& event);
    void onZoomFit(wxCommandEvent& event);
    void onSavePng(wxCommandEvent& event);
};

} // namespace LineCalc
