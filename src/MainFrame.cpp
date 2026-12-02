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
#include "MainFrame.h"

#include "ConductorModel.hpp"
#include "ConductorPickerDialog.hpp"
#include "GeometryViewerDialog.hpp"
#include "GridClipboardHelper.hpp"
#include "LineGeometry.hpp"
#include "LineParameters.hpp"
#include "NumberFormat.hpp"
#include "ProjectSerializer.hpp"
#include "ReportGenerator.hpp"

#include <wx/aboutdlg.h>
#include <wx/clipbrd.h>
#include <wx/dialog.h>
#include <wx/display.h>
#include <wx/filedlg.h>
#include <wx/filename.h>
#include <wx/font.h>
#include <wx/hyperlink.h>
#include <wx/iconbndl.h>
#include <wx/image.h>
#include <wx/msgdlg.h>
#include <wx/sizer.h>
#include <wx/statbmp.h>
#include <wx/statline.h>
#include <wx/stdpaths.h>

#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace LineCalc {

namespace {

wxString u8(const std::string& s) {
    return wxString::FromUTF8(s.c_str());
}

std::string toStdUtf8(const wxString& ws) {
    auto buf = ws.utf8_str();
    return std::string(buf.data(), buf.length());
}

wxString fmtCell(double val, int prec = 3) {
    return u8(NumberFormat::formatDouble(val, prec, false));
}

wxString fmtField(double val, int prec = 2) {
    return u8(NumberFormat::formatDouble(val, prec, true));
}

// Índices das 19 colunas da Grade Principal de Condutores
enum GridCols {
    COL_CIRCUIT   = 0,
    COL_ROLE      = 1,
    COL_FAMILY    = 2,
    COL_NAME      = 3,
    COL_MATERIAL  = 4,
    COL_INSTALL   = 5,
    COL_X         = 6,
    COL_Y         = 7,
    COL_SAG       = 8,
    COL_TENSION   = 9,
    COL_NSUB      = 10,
    COL_BUND_S    = 11,
    COL_AREA      = 12,
    COL_DCOND     = 13,
    COL_DEXT      = 14,
    COL_RDC20     = 15,
    COL_ALPHA20   = 16,
    COL_GMR       = 17,
    COL_GROUNDING = 18,
    COL_COUNT     = 19
};

int materialCodeToGridChoiceIdx(const std::string& mat) {
    if (mat.find("ACSR") != std::string::npos || mat.find("CAA") != std::string::npos) return 1;
    if (mat.find("6201") != std::string::npos || mat == "CAL") return 2;
    if (mat.find("1120") != std::string::npos) return 3;
    if (mat.find("Cobre") != std::string::npos || mat == "CC") return 4;
    if (mat.find("Alumoweld") != std::string::npos || mat == "AW" || mat == "OPGW") return 6;
    if (mat.find("Aco") != std::string::npos || mat.find("Aço") != std::string::npos || mat == "EHS") return 5;
    return 0; // Aluminio_1350 (CA)
}

std::string gridChoiceLabelToMaterialCode(const wxString& label) {
    if (label.StartsWith(u8("CAA"))) return "ACSR_Al_Aco";
    if (label.StartsWith(u8("Liga Al 6201"))) return "Liga_Al_6201";
    if (label.StartsWith(u8("Liga Al 1120"))) return "Liga_Al_1120";
    if (label.StartsWith(u8("Cobre"))) return "Cobre";
    if (label.StartsWith(u8("Aço")) || label.StartsWith(u8("Aco"))) return "Aco_Galvanizado";
    if (label.StartsWith(u8("Alumoweld"))) return "Alumoweld";
    return "Aluminio_1350";
}

} // namespace

MainFrame::MainFrame(wxWindow* parent)
    : MainFrameBase(parent) {

    // 1. Aplica o ícone multi-resolução a partir do recurso Win32 embutido no executável
#ifdef __WINDOWS__
    wxIconBundle appIcons("AAAA_APP_ICON", static_cast<WXHINSTANCE>(nullptr));
#else
    wxIconBundle appIcons;
#endif
    if (appIcons.IsEmpty() && wxFileExists("src/app_icon.ico")) {
        appIcons = wxIconBundle("src/app_icon.ico", wxBITMAP_TYPE_ICO);
    }
    if (!appIcons.IsEmpty()) {
        SetIcons(appIcons);
    }

    // 2. Dimensionamento amigável para telas de 14" (ex: 1366x768 ou 1920x1080 com escala 125%/150%)
    int dispIdx = wxDisplay::GetFromWindow(this);
    wxRect clientArea = wxDisplay(dispIdx != wxNOT_FOUND ? dispIdx : 0).GetClientArea();
    int targetW = std::min(FromDIP(1160), static_cast<int>(clientArea.GetWidth() * 0.94));
    int targetH = std::min(FromDIP(660), static_cast<int>(clientArea.GetHeight() * 0.92));
    SetSize(wxSize(std::max(FromDIP(720), targetW), std::max(FromDIP(480), targetH)));
    Centre(wxBOTH);

    // Configura fonte monoespaçada nítida para o relatório técnico
    wxFont monoFont(10, wxFONTFAMILY_TELETYPE, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL, false, "Consolas");
    if (!monoFont.IsOk()) {
        monoFont = wxFont(10, wxFONTFAMILY_TELETYPE, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL);
    }
    m_txtReport->SetFont(monoFont);

    // Localiza a pasta data/ levando em conta o diretório do executável
    wxFileName exePath(wxStandardPaths::Get().GetExecutablePath());
    m_catalog.loadAll(toStdUtf8(exePath.GetPath()));

    setupConductorsGrid();
    setupSummaryGrid();
    GridClipboardHelper::attach(m_gridConductors, false);
    GridClipboardHelper::attach(m_gridSummaryResults, false);

    // Inicializa modo decimal padrão (Sistema Operacional -> vírgula no Brasil) e formata campos iniciais
    NumberFormat::setMode(DecimalSeparatorMode::SystemDefault);
    m_choiceDecimalSep->SetSelection(0);
    reformatAllUiTextControls();

    // Carrega inicialmente a topologia exemplo 0 (LT Aérea 230 kV Circuito Simples)
    loadSelectedPreset(0);

    // Vinculação dos eventos dos controles
    m_btnOpenProject->Bind(wxEVT_BUTTON, &MainFrame::onOpenProject, this);
    m_btnSaveProject->Bind(wxEVT_BUTTON, &MainFrame::onSaveProject, this);
    m_choiceDecimalSep->Bind(wxEVT_CHOICE, &MainFrame::onDecimalSepChanged, this);
    m_chkAutoSag->Bind(wxEVT_CHECKBOX, &MainFrame::onAutoSagToggled, this);
    Bind(wxEVT_CHAR_HOOK, &MainFrame::onKeyDownGlobal, this);

    m_btnLoadPreset->Bind(wxEVT_BUTTON, &MainFrame::onLoadPreset, this);
    m_btnAddRow->Bind(wxEVT_BUTTON, &MainFrame::onAddRow, this);
    m_btnDuplicateRow->Bind(wxEVT_BUTTON, &MainFrame::onDuplicateRow, this);
    m_btnRemoveRow->Bind(wxEVT_BUTTON, &MainFrame::onRemoveRow, this);
    m_btnPickCableForRow->Bind(wxEVT_BUTTON, &MainFrame::onPickCableForSelectedRow, this);
    m_btnViewGeometry->Bind(wxEVT_BUTTON, &MainFrame::onViewGeometry, this);

    m_gridConductors->Bind(wxEVT_GRID_CELL_LEFT_DCLICK, &MainFrame::onGridCellLeftDClick, this);
    m_gridConductors->Bind(wxEVT_GRID_CELL_CHANGED, &MainFrame::onGridCellChanged, this);
    if (m_gridConductors->GetGridColLabelWindow()) {
        m_gridConductors->GetGridColLabelWindow()->Bind(wxEVT_MOTION, &MainFrame::onGridHeaderMotion, this);
    }

    m_btnCalculate->Bind(wxEVT_BUTTON, &MainFrame::onCalculate, this);
    m_btnOpenCatalog->Bind(wxEVT_BUTTON, &MainFrame::onOpenCatalogManager, this);
    m_btnExportCatalog->Bind(wxEVT_BUTTON, &MainFrame::onExportUnifiedCatalog, this);
    m_btnCopyReport->Bind(wxEVT_BUTTON, &MainFrame::onCopyReport, this);
    m_btnSaveReport->Bind(wxEVT_BUTTON, &MainFrame::onSaveReport, this);
    m_btnAbout->Bind(wxEVT_BUTTON, &MainFrame::onAbout, this);
    m_btnExit->Bind(wxEVT_BUTTON, &MainFrame::onExit, this);

    const int widths[2] = {-2, -1};
    m_statusBar->SetStatusWidths(2, widths);
    m_statusBar->SetStatusText(
        u8("Pronto. Duplo clique em 'Nome do Condutor' na grade abre o Catálogo Mestre (" +
           std::to_string(m_catalog.getAllRecords().size()) + " condutores carregados)."), 0);
    m_statusBar->SetStatusText(u8("Base: " + m_catalog.getDataDirectory()), 1);
}

void MainFrame::setupConductorsGrid() {
    if (m_gridConductors->GetNumberCols() != COL_COUNT) {
        if (m_gridConductors->GetNumberCols() > 0) {
            m_gridConductors->DeleteCols(0, m_gridConductors->GetNumberCols());
        }
        m_gridConductors->AppendCols(COL_COUNT);
    }

    m_gridConductors->SetColLabelValue(COL_CIRCUIT,   u8("Circuito"));
    m_gridConductors->SetColLabelValue(COL_ROLE,      u8("Função / Fase"));
    m_gridConductors->SetColLabelValue(COL_FAMILY,    u8("Família do Cabo"));
    m_gridConductors->SetColLabelValue(COL_NAME,      u8("Nome do Condutor (Duplo Clique)"));
    m_gridConductors->SetColLabelValue(COL_MATERIAL,  u8("Material"));
    m_gridConductors->SetColLabelValue(COL_INSTALL,   u8("Instalação"));
    m_gridConductors->SetColLabelValue(COL_X,         u8("X [m]"));
    m_gridConductors->SetColLabelValue(COL_Y,         u8("Y / Prof. [m]"));
    m_gridConductors->SetColLabelValue(COL_SAG,       u8("Flecha [m]"));
    m_gridConductors->SetColLabelValue(COL_TENSION,   u8("Tração [kgf]"));
    m_gridConductors->SetColLabelValue(COL_NSUB,      u8("N Subcond."));
    m_gridConductors->SetColLabelValue(COL_BUND_S,    u8("Esp. Feixe [m]"));
    m_gridConductors->SetColLabelValue(COL_AREA,      u8("Seção [mm²] (0=Auto)"));
    m_gridConductors->SetColLabelValue(COL_DCOND,     u8("D_cond [mm]"));
    m_gridConductors->SetColLabelValue(COL_DEXT,      u8("D_ext [mm]"));
    m_gridConductors->SetColLabelValue(COL_RDC20,     u8("Rcc20 [Ω/km]"));
    m_gridConductors->SetColLabelValue(COL_ALPHA20,   u8("Alpha20 [1/°C] (0=Auto)"));
    m_gridConductors->SetColLabelValue(COL_GMR,       u8("GMR [mm] (0=Auto)"));
    m_gridConductors->SetColLabelValue(COL_GROUNDING, u8("Aterramento"));

    const int colWidths[COL_COUNT] = {58, 125, 155, 240, 145, 138, 66, 86, 74, 82, 76, 88, 125, 86, 82, 96, 138, 115, 155};
    for (int c = 0; c < COL_COUNT; ++c) {
        m_gridConductors->SetColSize(c, colWidths[c]);
    }
    m_gridConductors->SetRowLabelSize(38);
    m_gridConductors->EnableDragColSize(true);
}

void MainFrame::setupSummaryGrid() {
    const int nCols = 11;
    if (m_gridSummaryResults->GetNumberCols() > 0) {
        m_gridSummaryResults->DeleteCols(0, m_gridSummaryResults->GetNumberCols());
    }
    m_gridSummaryResults->AppendCols(nCols);
    if (m_gridSummaryResults->GetNumberRows() > 0) {
        m_gridSummaryResults->DeleteRows(0, m_gridSummaryResults->GetNumberRows());
    }

    m_gridSummaryResults->SetColLabelValue(0,  u8("Item / Circuito"));
    m_gridSummaryResults->SetColLabelValue(1,  u8("Condutor Base"));
    m_gridSummaryResults->SetColLabelValue(2,  u8("Z1 Sem Kron [Ω/km]"));
    m_gridSummaryResults->SetColLabelValue(3,  u8("Z1 Com Kron [Ω/km]"));
    m_gridSummaryResults->SetColLabelValue(4,  u8("Z0 Sem Kron [Ω/km]"));
    m_gridSummaryResults->SetColLabelValue(5,  u8("Z0 Com Kron [Ω/km]"));
    m_gridSummaryResults->SetColLabelValue(6,  u8("C1 Kron [nF/km]"));
    m_gridSummaryResults->SetColLabelValue(7,  u8("C0 Kron [nF/km]"));
    m_gridSummaryResults->SetColLabelValue(8,  u8("Ampac. a T_proj (Amb T_amb) [A]"));
    m_gridSummaryResults->SetColLabelValue(9,  u8("Icc Cond. (Tamb / Tproj) [kA]"));
    m_gridSummaryResults->SetColLabelValue(10, u8("Icc Blind. IEC60949 (Tamb / Tblind) [kA]"));

    const int w[nCols] = {115, 205, 145, 145, 145, 145, 102, 102, 215, 210, 255};
    for (int c = 0; c < nCols; ++c) {
        m_gridSummaryResults->SetColSize(c, w[c]);
    }
    m_gridSummaryResults->SetRowLabelSize(32);
    m_gridSummaryResults->EnableEditing(false);
}

void MainFrame::populateGridFromRows() {
    m_gridConductors->Freeze();
    if (m_gridConductors->GetNumberRows() > 0) {
        m_gridConductors->DeleteRows(0, m_gridConductors->GetNumberRows());
    }
    if (!m_rowsData.empty()) {
        m_gridConductors->AppendRows(static_cast<int>(m_rowsData.size()));
    }

    for (size_t r = 0; r < m_rowsData.size(); ++r) {
        writeSingleRowToGrid(static_cast<int>(r), m_rowsData[r]);
    }
    m_gridConductors->Thaw();
}

void MainFrame::writeSingleRowToGrid(int r, const ConductorRowInput& item) {
    wxArrayString roleChoices;
    roleChoices.Add(u8("Fase A"));
    roleChoices.Add(u8("Fase B"));
    roleChoices.Add(u8("Fase C"));
    roleChoices.Add(u8("Guarda / Para-Raios"));
    roleChoices.Add(u8("Mensageiro (Compacta)"));
    roleChoices.Add(u8("Neutro Aterrado"));

    wxArrayString famChoices;
    famChoices.Add(u8("Aéreo Nu / Guarda"));
    famChoices.Add(u8("Protegido (Rede Compacta)"));
    famChoices.Add(u8("Isolado Subterrâneo"));

    wxArrayString matChoices;
    matChoices.Add(u8("Alumínio 1350 (CA)"));
    matChoices.Add(u8("CAA (Alumínio/Aço)"));
    matChoices.Add(u8("Liga Al 6201 (CAL)"));
    matChoices.Add(u8("Liga Al 1120 (CAL)"));
    matChoices.Add(u8("Cobre"));
    matChoices.Add(u8("Aço Galvanizado"));
    matChoices.Add(u8("Alumoweld / OPGW"));

    wxArrayString instChoices;
    instChoices.Add(u8("Auto (pelo Y)"));
    instChoices.Add(u8("Aéreo"));
    instChoices.Add(u8("Diretamente Enterrado"));
    instChoices.Add(u8("Eletroduto Enterrado"));
    instChoices.Add(u8("Galeria Subterrânea"));

    wxArrayString gndChoices;
    gndChoices.Add(u8("Contínuo / 2 Pontas (Kron)"));
    gndChoices.Add(u8("Seccionado / Ponto Único"));

    m_gridConductors->SetCellEditor(r, COL_ROLE, new wxGridCellChoiceEditor(roleChoices, false));
    m_gridConductors->SetCellEditor(r, COL_FAMILY, new wxGridCellChoiceEditor(famChoices, false));
    m_gridConductors->SetCellEditor(r, COL_MATERIAL, new wxGridCellChoiceEditor(matChoices, false));
    m_gridConductors->SetCellEditor(r, COL_INSTALL, new wxGridCellChoiceEditor(instChoices, false));
    m_gridConductors->SetCellEditor(r, COL_GROUNDING, new wxGridCellChoiceEditor(gndChoices, false));

    // Destaca a coluna Nome do Condutor (editável manualmente e com duplo clique abrindo o Catálogo)
    m_gridConductors->SetReadOnly(r, COL_NAME, false);
    m_gridConductors->SetCellBackgroundColour(r, COL_NAME, wxColour(240, 247, 255));

    // Indica visualmente se a Flecha está em modo automático calculado pela catenária ou editável manualmente
    const bool autoSag = m_chkAutoSag && m_chkAutoSag->GetValue();
    m_gridConductors->SetReadOnly(r, COL_SAG, autoSag);
    m_gridConductors->SetCellBackgroundColour(r, COL_SAG, autoSag ? wxColour(242, 250, 242) : *wxWHITE);

    const double effArea = (item.cable.conductingAreaMm2 > 0.0) ? item.cable.conductingAreaMm2 : item.cable.totalAreaMm2;

    m_gridConductors->SetCellValue(r, COL_CIRCUIT, wxString::Format("%d", item.circuitId));
    m_gridConductors->SetCellValue(r, COL_ROLE, roleChoices[static_cast<int>(item.role)]);
    m_gridConductors->SetCellValue(r, COL_FAMILY, famChoices[static_cast<int>(item.cable.family)]);
    m_gridConductors->SetCellValue(r, COL_NAME, u8(item.cable.name));
    m_gridConductors->SetCellValue(r, COL_MATERIAL, matChoices[materialCodeToGridChoiceIdx(item.cable.material)]);
    m_gridConductors->SetCellValue(r, COL_INSTALL, instChoices[static_cast<int>(item.installation)]);
    m_gridConductors->SetCellValue(r, COL_X, fmtCell(item.x_m, 3));
    m_gridConductors->SetCellValue(r, COL_Y, fmtCell(item.y_m, 3));
    m_gridConductors->SetCellValue(r, COL_SAG, fmtCell(item.sagOrMidSpan_m, 3));
    m_gridConductors->SetCellValue(r, COL_TENSION, fmtCell(item.tensileLoadKgf, 1));
    m_gridConductors->SetCellValue(r, COL_NSUB, wxString::Format("%d", item.numSubconductors));
    m_gridConductors->SetCellValue(r, COL_BUND_S, fmtCell(item.bundleSpacing_m, 2));
    m_gridConductors->SetCellValue(r, COL_AREA, fmtCell(effArea, 2));
    m_gridConductors->SetCellValue(r, COL_DCOND, fmtCell(item.cable.conductorDiameterMm, 2));
    m_gridConductors->SetCellValue(r, COL_DEXT, fmtCell(item.cable.overallDiameterMm, 2));
    m_gridConductors->SetCellValue(r, COL_RDC20, fmtCell(item.cable.rDc20OhmKm, 5));
    m_gridConductors->SetCellValue(r, COL_ALPHA20, fmtCell(item.cable.alpha20PerC, 5));
    m_gridConductors->SetCellValue(r, COL_GMR, fmtCell(item.cable.gmrMm, 3));
    m_gridConductors->SetCellValue(r, COL_GROUNDING, gndChoices[static_cast<int>(item.grounding)]);

    // Alinhamento numérico à direita para grandezas contínuas
    m_gridConductors->SetCellAlignment(r, COL_CIRCUIT, wxALIGN_CENTER, wxALIGN_CENTER);
    m_gridConductors->SetCellAlignment(r, COL_NSUB, wxALIGN_CENTER, wxALIGN_CENTER);
    for (int c : {COL_X, COL_Y, COL_SAG, COL_TENSION, COL_BUND_S, COL_AREA, COL_DCOND, COL_DEXT, COL_RDC20, COL_ALPHA20, COL_GMR}) {
        m_gridConductors->SetCellAlignment(r, c, wxALIGN_RIGHT, wxALIGN_CENTER);
    }
}

void MainFrame::syncGridEditsToRows() {
    m_gridConductors->SaveEditControlValue();
    const int nRows = m_gridConductors->GetNumberRows();
    if (static_cast<size_t>(nRows) != m_rowsData.size()) {
        m_rowsData.resize(static_cast<size_t>(nRows));
    }

    for (int r = 0; r < nRows; ++r) {
        auto& row = m_rowsData[static_cast<size_t>(r)];
        row.circuitId = ConductorCatalogManager::parseIntSafe(toStdUtf8(m_gridConductors->GetCellValue(r, COL_CIRCUIT)), 1);

        wxString roleStr = m_gridConductors->GetCellValue(r, COL_ROLE);
        if (roleStr == u8("Fase A")) row.role = ConductorRole::PhaseA;
        else if (roleStr == u8("Fase B")) row.role = ConductorRole::PhaseB;
        else if (roleStr == u8("Fase C")) row.role = ConductorRole::PhaseC;
        else if (roleStr.StartsWith(u8("Guarda"))) row.role = ConductorRole::ShieldWire;
        else if (roleStr.StartsWith(u8("Mensageiro"))) row.role = ConductorRole::Messenger;
        else row.role = ConductorRole::Neutral;

        if (!isPhaseRole(row.role)) row.circuitId = 0;

        wxString famStr = m_gridConductors->GetCellValue(r, COL_FAMILY);
        if (famStr.StartsWith(u8("Protegido"))) row.cable.family = CableFamily::CoveredCompact;
        else if (famStr.StartsWith(u8("Isolado"))) row.cable.family = CableFamily::InsulatedUnderground;
        else row.cable.family = CableFamily::BareOverhead;

        wxString instStr = m_gridConductors->GetCellValue(r, COL_INSTALL);
        if (instStr == u8("Aéreo")) row.installation = InstallationMethod::Overhead;
        else if (instStr.StartsWith(u8("Diretamente"))) row.installation = InstallationMethod::DirectBuried;
        else if (instStr.StartsWith(u8("Eletroduto"))) row.installation = InstallationMethod::BuriedConduit;
        else if (instStr.StartsWith(u8("Galeria"))) row.installation = InstallationMethod::UndergroundGallery;
        else row.installation = InstallationMethod::AutoByY;

        row.x_m = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_gridConductors->GetCellValue(r, COL_X)), 0.0);
        row.y_m = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_gridConductors->GetCellValue(r, COL_Y)), 10.0);
        row.sagOrMidSpan_m = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_gridConductors->GetCellValue(r, COL_SAG)), 0.0);
        row.tensileLoadKgf = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_gridConductors->GetCellValue(r, COL_TENSION)), 1200.0);
        row.numSubconductors = std::max(1, ConductorCatalogManager::parseIntSafe(toStdUtf8(m_gridConductors->GetCellValue(r, COL_NSUB)), 1));
        row.bundleSpacing_m = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_gridConductors->GetCellValue(r, COL_BUND_S)), 0.45);
        if (row.numSubconductors == 1) row.bundleArrangement = BundleArrangement::Single;
        else if (row.numSubconductors == 2) row.bundleArrangement = BundleArrangement::Horizontal;
        else if (row.numSubconductors == 3) row.bundleArrangement = BundleArrangement::Triangular;
        else if (row.numSubconductors == 4) row.bundleArrangement = BundleArrangement::Square;
        else row.bundleArrangement = BundleArrangement::Circular;

        row.cable.name = toStdUtf8(m_gridConductors->GetCellValue(r, COL_NAME));
        if (row.cable.name.empty()) {
            row.cable.name = "Cabo Manual #" + std::to_string(r + 1);
        }
        row.cable.material = gridChoiceLabelToMaterialCode(m_gridConductors->GetCellValue(r, COL_MATERIAL));

        const double prevCondArea = row.cable.conductingAreaMm2;
        const double gridArea = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_gridConductors->GetCellValue(r, COL_AREA)), 0.0);
        row.cable.conductingAreaMm2 = gridArea;
        if (gridArea <= 0.0 || std::abs(gridArea - prevCondArea) > 0.05) {
            row.cable.totalAreaMm2 = gridArea;
        }

        row.cable.conductorDiameterMm = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_gridConductors->GetCellValue(r, COL_DCOND)), row.cable.conductorDiameterMm);
        row.cable.overallDiameterMm = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_gridConductors->GetCellValue(r, COL_DEXT)), row.cable.overallDiameterMm);
        row.cable.rDc20OhmKm = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_gridConductors->GetCellValue(r, COL_RDC20)), row.cable.rDc20OhmKm);
        row.cable.alpha20PerC = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_gridConductors->GetCellValue(r, COL_ALPHA20)), 0.0);
        row.cable.gmrMm = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_gridConductors->GetCellValue(r, COL_GMR)), 0.0);

        wxString gndStr = m_gridConductors->GetCellValue(r, COL_GROUNDING);
        row.grounding = gndStr.StartsWith(u8("Seccionado"))
                      ? GroundingMode::SinglePointOrSegmented
                      : GroundingMode::SolidBothEnds;
    }
}

SystemInput MainFrame::buildSystemInputFromUi() {
    syncGridEditsToRows();

    SystemInput sys;
    sys.projectTitle = toStdUtf8(m_txtProjectTitle->GetValue());
    sys.frequencyHz = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtFreq->GetValue()), 60.0);
    sys.vBaseKv = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtVbase->GetValue()), 138.0);
    sys.sBaseMva = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtSbase->GetValue()), 100.0);
    sys.lineLengthKm = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtLengthKm->GetValue()), 50.0);
    sys.spanLengthM = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtSpanM->GetValue()), 300.0);
    sys.earthResistivityOhmM = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtEarthRho->GetValue()), 100.0);
    sys.earthMethod = (m_choiceEarthMethod->GetSelection() == 1)
                    ? EarthReturnMethod::ModifiedCarson
                    : EarthReturnMethod::DubantonDeri;
    sys.isTransposed = m_chkTransposed->GetValue();
    sys.autoCalculateSag = m_chkAutoSag->GetValue();

    sys.ambientTempC = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtAmbientTemp->GetValue()), 30.0);
    sys.operatingTempC = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtOperatingTemp->GetValue()), 75.0);
    sys.galleryAmbientTempC = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtGalleryTemp->GetValue()), 35.0);
    sys.windSpeedMs = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtWindSpeed->GetValue()), 1.0);
    sys.windAngleDeg = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtWindAngle->GetValue()), 90.0);
    sys.solarRadiationWm2 = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtSolarRad->GetValue()), 1000.0);
    sys.altitudeM = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtAltitude->GetValue()), 500.0);
    sys.windPressureKgM2 = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtWindPressure->GetValue()), 45.0);
    sys.iceThicknessMm = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtIceThickness->GetValue()), 0.0);

    sys.soilThermalResistivityKmW = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtSoilThermalRho->GetValue()), 1.2);
    sys.conduitInnerDiamMm = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtConduitInnerMm->GetValue()), 125.0);
    sys.conduitOuterDiamMm = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtConduitOuterMm->GetValue()), 140.0);
    sys.conduitThermalResKmW = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtConduitThermalRho->GetValue()), 6.0);
    sys.skinFactorKs = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtKs->GetValue()), 1.0);
    sys.proximityFactorKp = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtKp->GetValue()), 1.0);
    sys.useCustomShieldTemp = m_chkCustomShieldTemp->GetValue();
    sys.shieldOperatingTempC = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtShieldTemp->GetValue()), 70.0);
    sys.forceDielectricLosses = m_chkForceWd->GetValue();
    sys.overrideThermalResistances = m_chkOverrideThermal->GetValue();
    sys.manualT1KmW = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtManualT1->GetValue()), 0.5);
    sys.manualT3KmW = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtManualT3->GetValue()), 0.15);
    sys.manualT4KmW = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtManualT4->GetValue()), 1.1);
    sys.manualLambda1 = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtManualLambda1->GetValue()), 0.05);

    sys.faultDurationS = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtFaultTime->GetValue()), 0.5);
    sys.rows = m_rowsData;
    return sys;
}

void MainFrame::applySystemInputToUi(const SystemInput& sys) {
    m_txtProjectTitle->SetValue(u8(sys.projectTitle));
    m_txtFreq->SetValue(fmtField(sys.frequencyHz, 2));
    m_txtVbase->SetValue(fmtField(sys.vBaseKv, 3));
    m_txtSbase->SetValue(fmtField(sys.sBaseMva, 2));
    m_txtLengthKm->SetValue(fmtField(sys.lineLengthKm, 3));
    m_txtSpanM->SetValue(fmtField(sys.spanLengthM, 2));
    m_txtEarthRho->SetValue(fmtField(sys.earthResistivityOhmM, 2));
    m_choiceEarthMethod->SetSelection(sys.earthMethod == EarthReturnMethod::ModifiedCarson ? 1 : 0);
    m_chkTransposed->SetValue(sys.isTransposed);
    m_chkAutoSag->SetValue(sys.autoCalculateSag);

    m_txtAmbientTemp->SetValue(fmtField(sys.ambientTempC, 1));
    m_txtOperatingTemp->SetValue(fmtField(sys.operatingTempC, 1));
    m_txtGalleryTemp->SetValue(fmtField(sys.galleryAmbientTempC, 1));
    m_txtWindSpeed->SetValue(fmtField(sys.windSpeedMs, 2));
    m_txtWindAngle->SetValue(fmtField(sys.windAngleDeg, 1));
    m_txtSolarRad->SetValue(fmtField(sys.solarRadiationWm2, 1));
    m_txtAltitude->SetValue(fmtField(sys.altitudeM, 1));
    m_txtWindPressure->SetValue(fmtField(sys.windPressureKgM2, 1));
    m_txtIceThickness->SetValue(fmtField(sys.iceThicknessMm, 2));

    m_txtSoilThermalRho->SetValue(fmtField(sys.soilThermalResistivityKmW, 2));
    m_txtConduitInnerMm->SetValue(fmtField(sys.conduitInnerDiamMm, 1));
    m_txtConduitOuterMm->SetValue(fmtField(sys.conduitOuterDiamMm, 1));
    m_txtConduitThermalRho->SetValue(fmtField(sys.conduitThermalResKmW, 2));
    m_txtKs->SetValue(fmtField(sys.skinFactorKs, 3));
    m_txtKp->SetValue(fmtField(sys.proximityFactorKp, 3));
    m_chkCustomShieldTemp->SetValue(sys.useCustomShieldTemp);
    m_txtShieldTemp->SetValue(fmtField(sys.shieldOperatingTempC, 1));
    m_chkForceWd->SetValue(sys.forceDielectricLosses);
    m_chkOverrideThermal->SetValue(sys.overrideThermalResistances);
    m_txtManualT1->SetValue(fmtField(sys.manualT1KmW, 3));
    m_txtManualT3->SetValue(fmtField(sys.manualT3KmW, 3));
    m_txtManualT4->SetValue(fmtField(sys.manualT4KmW, 3));
    m_txtManualLambda1->SetValue(fmtField(sys.manualLambda1, 4));
    m_txtFaultTime->SetValue(fmtField(sys.faultDurationS, 2));

    m_rowsData = sys.rows;
    populateGridFromRows();
}

void MainFrame::reformatAllUiTextControls() {
    wxTextCtrl* numCtrls[] = {
        m_txtFreq, m_txtVbase, m_txtSbase, m_txtLengthKm, m_txtSpanM, m_txtEarthRho,
        m_txtAmbientTemp, m_txtOperatingTemp, m_txtGalleryTemp, m_txtWindSpeed, m_txtWindAngle,
        m_txtSolarRad, m_txtAltitude, m_txtWindPressure, m_txtIceThickness,
        m_txtSoilThermalRho, m_txtConduitInnerMm, m_txtConduitOuterMm, m_txtConduitThermalRho,
        m_txtKs, m_txtKp, m_txtShieldTemp, m_txtManualT1, m_txtManualT3, m_txtManualT4,
        m_txtManualLambda1, m_txtFaultTime
    };
    for (wxTextCtrl* ctrl : numCtrls) {
        if (!ctrl) continue;
        std::string cur = toStdUtf8(ctrl->GetValue());
        ctrl->SetValue(u8(NumberFormat::reformatExistingNumericText(cur)));
    }
}

static wxString fmtComplexShort(const Complex& c) {
    return u8(NumberFormat::formatDouble(c.real(), 4, false)
              + (c.imag() >= 0.0 ? " + j" : " - j")
              + NumberFormat::formatDouble(std::abs(c.imag()), 4, false));
}

void MainFrame::populateSummaryGrid(const SystemInput& input, const SystemCalculationResult& res) {
    m_gridSummaryResults->Freeze();
    if (m_gridSummaryResults->GetNumberRows() > 0) {
        m_gridSummaryResults->DeleteRows(0, m_gridSummaryResults->GetNumberRows());
    }

    const wxString tAmbStr = fmtField(input.ambientTempC, 1);
    const wxString tProjStr = fmtField(input.operatingTempC, 1);
    const wxString tShieldStr = fmtField(ConductorModel::resolveShieldTemperature(input), 1);

    m_gridSummaryResults->SetColLabelValue(8,
        wxString::Format(u8("Ampac. a %s°C (Amb %s°C) [A]"), tProjStr, tAmbStr));
    m_gridSummaryResults->SetColLabelValue(9,
        wxString::Format(u8("Icc Cond. (%s / %s °C) [kA]"), tAmbStr, tProjStr));
    m_gridSummaryResults->SetColLabelValue(10,
        wxString::Format(u8("Icc Blind. IEC60949 (%s / %s °C) [kA]"), tAmbStr, tShieldStr));

    for (const auto& cir : res.circuits) {
        int r = m_gridSummaryResults->GetNumberRows();
        m_gridSummaryResults->AppendRows(1);

        // Encontra a primeira fase deste circuito para exibir ampacidade e curto-circuito representativos
        const ConductorCalculatedSummary* repSum = nullptr;
        for (const auto& cs : res.conductorSummaries) {
            if (isPhaseRole(cs.resolvedInput.role) && cs.resolvedInput.circuitId == cir.circuitId) {
                repSum = &cs;
                break;
            }
        }

        m_gridSummaryResults->SetCellValue(r, 0, wxString::Format("Circuito %d", cir.circuitId));
        m_gridSummaryResults->SetCellValue(r, 1, repSum ? u8(repSum->resolvedInput.cable.name) : u8("-"));
        m_gridSummaryResults->SetCellValue(r, 2, fmtComplexShort(cir.withoutKron.z1_ohm_km));
        m_gridSummaryResults->SetCellValue(r, 3, fmtComplexShort(cir.withKron.z1_ohm_km));
        m_gridSummaryResults->SetCellValue(r, 4, fmtComplexShort(cir.withoutKron.z0_ohm_km));
        m_gridSummaryResults->SetCellValue(r, 5, fmtComplexShort(cir.withKron.z0_ohm_km));
        m_gridSummaryResults->SetCellValue(r, 6, fmtCell(cir.withKron.c1_nF_km, 3));
        m_gridSummaryResults->SetCellValue(r, 7, fmtCell(cir.withKron.c0_nF_km, 3));

        if (repSum) {
            m_gridSummaryResults->SetCellValue(r, 8, fmtCell(repSum->ampacity.admissiblePhaseCurrentA, 1));
            m_gridSummaryResults->SetCellValue(r, 9,
                fmtCell(repSum->shortCircuit.iccCondFromAmb_kA, 2) + " / " +
                fmtCell(repSum->shortCircuit.iccCondFromOp_kA, 2));
            if (repSum->shortCircuit.hasMetallicShield) {
                m_gridSummaryResults->SetCellValue(r, 10,
                    fmtCell(repSum->shortCircuit.iccShieldNonAdiabAmb_kA, 2) + " / " +
                    fmtCell(repSum->shortCircuit.iccShieldNonAdiabOp_kA, 2));
            } else {
                m_gridSummaryResults->SetCellValue(r, 10, u8("Sem Blindagem"));
            }
        }
    }

    // Adiciona linhas de Impedância e Capacitância Mútua Homopolar (Z0m / C0m) entre cada par de circuitos
    for (const auto& mut : res.mutualCouplings) {
        int r = m_gridSummaryResults->GetNumberRows();
        m_gridSummaryResults->AppendRows(1);

        m_gridSummaryResults->SetCellValue(r, 0, wxString::Format(u8("Mútua C%d ↔ C%d"), mut.circuitA, mut.circuitB));
        m_gridSummaryResults->SetCellValue(r, 1, u8("Acoplamento Mútuo (Z0m / C0m)"));
        m_gridSummaryResults->SetCellValue(r, 2, u8("~ 0 (Desprezível)"));
        m_gridSummaryResults->SetCellValue(r, 3, u8("~ 0 (Desprezível)"));
        m_gridSummaryResults->SetCellValue(r, 4, fmtComplexShort(mut.z0m_withoutKron_ohm_km));
        m_gridSummaryResults->SetCellValue(r, 5, fmtComplexShort(mut.z0m_withKron_ohm_km));
        m_gridSummaryResults->SetCellValue(r, 6, u8("-"));
        m_gridSummaryResults->SetCellValue(r, 7, fmtCell(mut.c0m_withKron_nF_km, 3));
        m_gridSummaryResults->SetCellValue(r, 8, u8("-"));
        m_gridSummaryResults->SetCellValue(r, 9, u8("-"));
        m_gridSummaryResults->SetCellValue(r, 10, u8("-"));

        for (int c = 0; c <= 10; ++c) {
            m_gridSummaryResults->SetCellBackgroundColour(r, c, wxColour(242, 248, 255));
        }
    }

    // Cabos guarda / mensageiros ficam ocultos deste Quadro Resumo (seus dados constam completos no Relatório Geral abaixo)
    m_gridSummaryResults->Thaw();
}

void MainFrame::openConductorPickerForRow(int rowIdx) {
    syncGridEditsToRows();
    if (rowIdx < 0 || static_cast<size_t>(rowIdx) >= m_rowsData.size()) return;

    auto& currentRow = m_rowsData[static_cast<size_t>(rowIdx)];
    int famHint = static_cast<int>(currentRow.cable.family);

    ConductorPickerDialog dlg(this, m_catalog, famHint, &currentRow.cable, true);
    if (dlg.ShowModal() != wxID_OK) {
        return;
    }

    const ConductorRecord chosen = dlg.getSelectedRecord();
    currentRow.cable = chosen;
    writeSingleRowToGrid(rowIdx, currentRow);

    // Se a linha editada for uma Fase (A, B ou C), verifica se existem outras fases no mesmo Circuito
    if (isPhaseRole(currentRow.role)) {
        std::vector<int> siblingRows;
        for (size_t i = 0; i < m_rowsData.size(); ++i) {
            if (static_cast<int>(i) == rowIdx) continue;
            if (isPhaseRole(m_rowsData[i].role) && m_rowsData[i].circuitId == currentRow.circuitId) {
                siblingRows.push_back(static_cast<int>(i));
            }
        }

        if (!siblingRows.empty()) {
            int ans = wxMessageBox(
                u8("Deseja replicar o condutor selecionado:\n'" + chosen.name + "'\n"
                   "também para as demais fases do Circuito " + std::to_string(currentRow.circuitId) + "?"),
                u8("Replicar Condutor para o Circuito"),
                wxYES_NO | wxICON_QUESTION, this);

            if (ans == wxYES) {
                for (int sib : siblingRows) {
                    m_rowsData[static_cast<size_t>(sib)].cable = chosen;
                    writeSingleRowToGrid(sib, m_rowsData[static_cast<size_t>(sib)]);
                }
            }
        }
    }

    m_statusBar->SetStatusText(u8("Condutor '" + chosen.name + "' aplicado à grade."), 0);
}

void MainFrame::loadSelectedPreset(int presetIndex) {
    if (presetIndex == 0) {
        m_txtProjectTitle->SetValue(u8("LT Aérea 230 kV Circuito Simples — Feixe Duplo 2x Drake + Guarda EHS"));
        m_txtVbase->SetValue(fmtField(230.0, 1));
        m_txtLengthKm->SetValue(fmtField(80.0, 1));
        m_txtSpanM->SetValue(fmtField(350.0, 1));
        m_txtOperatingTemp->SetValue(fmtField(75.0, 1));
        m_choiceEarthMethod->SetSelection(0);
        m_rowsData = LineGeometry::createConventionalSingleCircuit(m_catalog);
    } else if (presetIndex == 1) {
        m_txtProjectTitle->SetValue(u8("LT Aérea Circuito Duplo Heterogêneo — C1 (2x Rail) + C2 (1x Hawk) + 2 OPGW"));
        m_txtVbase->SetValue(fmtField(230.0, 1));
        m_txtLengthKm->SetValue(fmtField(60.0, 1));
        m_txtSpanM->SetValue(fmtField(320.0, 1));
        m_txtOperatingTemp->SetValue(fmtField(75.0, 1));
        m_choiceEarthMethod->SetSelection(0);
        m_rowsData = LineGeometry::createConventionalDoubleCircuit(m_catalog);
    } else if (presetIndex == 2) {
        m_txtProjectTitle->SetValue(u8("Rede Aérea Compacta Protegida 13,8 kV (Spacer Losangular 1x185 mm² XLPE + Mensageiro)"));
        m_txtVbase->SetValue(fmtField(13.8, 1));
        m_txtLengthKm->SetValue(fmtField(12.0, 1));
        m_txtSpanM->SetValue(fmtField(40.0, 1));
        m_txtOperatingTemp->SetValue(fmtField(90.0, 1));
        m_choiceEarthMethod->SetSelection(0);
        m_rowsData = LineGeometry::createCompactSpacer15kV(m_catalog);
    } else if (presetIndex == 3) {
        m_txtProjectTitle->SetValue(u8("Alimentador Subterrâneo 13,8 kV em Trifólio Diretamente Enterrado (XLPE 240 mm² Al + Fios Cu)"));
        m_txtVbase->SetValue(fmtField(13.8, 1));
        m_txtLengthKm->SetValue(fmtField(5.0, 1));
        m_txtSpanM->SetValue(fmtField(1.0, 1));
        m_txtOperatingTemp->SetValue(fmtField(90.0, 1));
        m_choiceEarthMethod->SetSelection(1); // Carson Modificado SI
        m_rowsData = LineGeometry::createUndergroundTrefoil15kV(m_catalog);
    } else {
        m_txtProjectTitle->SetValue(u8("Galeria Subterrânea 13,8 kV Formação Plana (EPR 240 mm² Cu + Blindagem em Fita Cu)"));
        m_txtVbase->SetValue(fmtField(13.8, 1));
        m_txtLengthKm->SetValue(fmtField(3.5, 1));
        m_txtSpanM->SetValue(fmtField(1.0, 1));
        m_txtOperatingTemp->SetValue(fmtField(90.0, 1));
        m_choiceEarthMethod->SetSelection(1);
        m_rowsData = LineGeometry::createUndergroundFlatGallery(m_catalog);
    }

    m_currentProjectPath.clear();
    populateGridFromRows();
    runCalculation(false);
}

bool MainFrame::loadProjectFromFile(const std::string& filePath) {
    SystemInput loaded;
    std::string errMsg;
    if (!ProjectSerializer::loadProject(filePath, loaded, errMsg)) {
        wxMessageBox(u8(errMsg), u8("Erro ao Abrir Projeto"), wxOK | wxICON_ERROR, this);
        return false;
    }

    m_currentProjectPath = filePath;
    applySystemInputToUi(loaded);
    runCalculation(false);

    wxFileName fn(u8(filePath));
    m_statusBar->SetStatusText(u8("Projeto carregado: " + toStdUtf8(fn.GetFullName())), 0);
    return true;
}

void MainFrame::onOpenProject(wxCommandEvent& /*event*/) {
    wxFileDialog openDlg(this, u8("Abrir Projeto de Linhas e Cabos (.seproj)"),
                         "", "",
                         u8("Projeto SEP (*.seproj)|*.seproj|Arquivos XML (*.xml)|*.xml|Todos os Arquivos (*.*)|*.*"),
                         wxFD_OPEN | wxFD_FILE_MUST_EXIST);
    if (openDlg.ShowModal() != wxID_OK) return;

    loadProjectFromFile(toStdUtf8(openDlg.GetPath()));
}

void MainFrame::onSaveProject(wxCommandEvent& /*event*/) {
    // Recalcula silenciosamente para manter a Aba 3 sempre sincronizada com os dados salvos no .seproj
    runCalculation(false);
    SystemInput sys = buildSystemInputFromUi();

    wxString defaultDir;
    wxString defaultFile = u8("Projeto_SEP.seproj");
    if (!m_currentProjectPath.empty()) {
        wxFileName fn(u8(m_currentProjectPath));
        defaultDir = fn.GetPath();
        defaultFile = fn.GetFullName();
    }

    wxFileDialog saveDlg(this, u8("Salvar Projeto de Linhas e Cabos (.seproj — Sem Relatório)"),
                         defaultDir, defaultFile,
                         u8("Projeto SEP (*.seproj)|*.seproj|Arquivos XML (*.xml)|*.xml"),
                         wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
    if (saveDlg.ShowModal() != wxID_OK) return;

    std::string targetPath = toStdUtf8(saveDlg.GetPath());
    std::string errMsg;
    if (!ProjectSerializer::saveProject(sys, targetPath, errMsg)) {
        wxMessageBox(u8(errMsg), u8("Erro ao Salvar Projeto"), wxOK | wxICON_ERROR, this);
        return;
    }

    m_currentProjectPath = targetPath;
    wxFileName fn(u8(targetPath));
    m_statusBar->SetStatusText(u8("Projeto salvo com sucesso em: " + toStdUtf8(fn.GetFullName())), 0);
}

void MainFrame::onDecimalSepChanged(wxCommandEvent& /*event*/) {
    syncGridEditsToRows();
    int sel = m_choiceDecimalSep->GetSelection();
    if (sel == 1) NumberFormat::setMode(DecimalSeparatorMode::CommaPtBr);
    else if (sel == 2) NumberFormat::setMode(DecimalSeparatorMode::DotIntl);
    else NumberFormat::setMode(DecimalSeparatorMode::SystemDefault);

    reformatAllUiTextControls();
    populateGridFromRows();
    runCalculation(false);
}

void MainFrame::onAutoSagToggled(wxCommandEvent& /*event*/) {
    syncGridEditsToRows();
    const bool autoSag = m_chkAutoSag->GetValue();
    for (int r = 0; r < m_gridConductors->GetNumberRows(); ++r) {
        m_gridConductors->SetReadOnly(r, COL_SAG, autoSag);
        m_gridConductors->SetCellBackgroundColour(r, COL_SAG, autoSag ? wxColour(242, 250, 242) : *wxWHITE);
    }
    m_gridConductors->ForceRefresh();
    runCalculation(false);
}

void MainFrame::onKeyDownGlobal(wxKeyEvent& event) {
    if (event.ControlDown() && !event.AltDown() && !event.ShiftDown()) {
        const int key = event.GetKeyCode();
        if (key == 'S' || key == 's') {
            wxCommandEvent dummy;
            onSaveProject(dummy);
            return;
        }
        if (key == 'O' || key == 'o') {
            wxCommandEvent dummy;
            onOpenProject(dummy);
            return;
        }
    }
    event.Skip();
}

void MainFrame::runCalculation(bool switchToResultsTab) {
    try {
        SystemInput sys = buildSystemInputFromUi();
        SystemCalculationResult res = LineParameters::calculate(sys);

        // Atualiza na própria grade valores que tenham sido resolvidos automaticamente (Flecha mecânica, Seção, Alpha20 e GMR)
        for (size_t i = 0; i < res.conductorSummaries.size() && i < m_rowsData.size(); ++i) {
            const auto& cs = res.conductorSummaries[i];
            const auto& resolvedCable = cs.resolvedInput.cable;
            if (sys.autoCalculateSag && cs.effectiveInstall == InstallationMethod::Overhead) {
                m_rowsData[i].sagOrMidSpan_m = cs.calculatedSagM;
                m_gridConductors->SetCellValue(static_cast<int>(i), COL_SAG, fmtCell(cs.calculatedSagM, 3));
            }
            if (m_rowsData[i].cable.weightKgPerM <= 0.0 && resolvedCable.weightKgPerM > 0.0) {
                m_rowsData[i].cable.weightKgPerM = resolvedCable.weightKgPerM;
            }
            if (m_rowsData[i].cable.conductingAreaMm2 <= 0.0 && resolvedCable.conductingAreaMm2 > 0.0) {
                m_rowsData[i].cable.conductingAreaMm2 = resolvedCable.conductingAreaMm2;
                m_rowsData[i].cable.totalAreaMm2 = resolvedCable.totalAreaMm2;
                m_gridConductors->SetCellValue(static_cast<int>(i), COL_AREA, fmtCell(resolvedCable.conductingAreaMm2, 2));
            }
            if (m_rowsData[i].cable.alpha20PerC <= 0.0 && resolvedCable.alpha20PerC > 0.0) {
                m_rowsData[i].cable.alpha20PerC = resolvedCable.alpha20PerC;
                m_gridConductors->SetCellValue(static_cast<int>(i), COL_ALPHA20, fmtCell(resolvedCable.alpha20PerC, 5));
            }
            if (cs.gmrWasAutoCalculated) {
                m_rowsData[i].cable.gmrMm = resolvedCable.gmrMm;
                m_gridConductors->SetCellValue(static_cast<int>(i), COL_GMR, fmtCell(m_rowsData[i].cable.gmrMm, 3));
            }
        }

        populateSummaryGrid(sys, res);
        std::string reportStr = ReportGenerator::generateReport(sys, res);
        m_txtReport->SetValue(u8(reportStr));

        if (switchToResultsTab) {
            m_notebookMain->SetSelection(2);
        }

        m_statusBar->SetStatusText(
            u8("Cálculo concluído com sucesso (" + std::to_string(res.circuits.size()) +
               " circuito(s) trifásico(s), " + std::to_string(res.conductorSummaries.size()) + " condutores processados)."), 0);
    } catch (const std::exception& ex) {
        wxMessageBox(u8(ex.what()), u8("Erro na Execução do Cálculo"), wxOK | wxICON_ERROR, this);
    }
}

void MainFrame::onLoadPreset(wxCommandEvent& /*event*/) {
    loadSelectedPreset(m_choicePreset->GetSelection());
}

void MainFrame::onAddRow(wxCommandEvent& /*event*/) {
    syncGridEditsToRows();
    ConductorRowInput newRow;
    if (!m_rowsData.empty()) {
        newRow = m_rowsData.back();
        newRow.x_m += 1.0;
    } else {
        auto defs = LineGeometry::createConventionalSingleCircuit(m_catalog);
        if (!defs.empty()) newRow = defs.front();
    }
    m_rowsData.push_back(newRow);
    populateGridFromRows();
}

void MainFrame::onDuplicateRow(wxCommandEvent& /*event*/) {
    syncGridEditsToRows();
    int sel = m_gridConductors->GetGridCursorRow();
    if (sel < 0 || static_cast<size_t>(sel) >= m_rowsData.size()) {
        wxMessageBox(u8("Selecione uma linha na grade para duplicar."), u8("Aviso"), wxOK | wxICON_INFORMATION, this);
        return;
    }
    ConductorRowInput copy = m_rowsData[static_cast<size_t>(sel)];
    m_rowsData.insert(m_rowsData.begin() + sel + 1, copy);
    populateGridFromRows();
}

void MainFrame::onRemoveRow(wxCommandEvent& /*event*/) {
    syncGridEditsToRows();
    int sel = m_gridConductors->GetGridCursorRow();
    if (sel < 0 || static_cast<size_t>(sel) >= m_rowsData.size()) return;
    if (m_rowsData.size() <= 1) {
        wxMessageBox(u8("A grade deve manter ao menos uma linha."), u8("Operação Inválida"), wxOK | wxICON_WARNING, this);
        return;
    }
    m_rowsData.erase(m_rowsData.begin() + sel);
    populateGridFromRows();
}

void MainFrame::onPickCableForSelectedRow(wxCommandEvent& /*event*/) {
    int sel = m_gridConductors->GetGridCursorRow();
    if (sel < 0 && !m_rowsData.empty()) sel = 0;
    openConductorPickerForRow(sel);
}

void MainFrame::onViewGeometry(wxCommandEvent& /*event*/) {
    SystemInput sys = buildSystemInputFromUi();
    GeometryViewerDialog dlg(this, sys);
    dlg.ShowModal();
}

void MainFrame::onGridCellLeftDClick(wxGridEvent& event) {
    if (event.GetCol() == COL_NAME) {
        openConductorPickerForRow(event.GetRow());
    } else {
        event.Skip();
    }
}

void MainFrame::onGridCellChanged(wxGridEvent& event) {
    int r = event.GetRow();
    int c = event.GetCol();
    syncGridEditsToRows();

    if (r >= 0 && static_cast<size_t>(r) < m_rowsData.size()) {
        auto& row = m_rowsData[static_cast<size_t>(r)];
        if (c == COL_NAME) {
            // Se o nome digitado existir no catálogo CSV, carrega todos os seus dados;
            // caso contrário (condutor manual), limpa campos internos de catálogo para que sejam calculados fisicamente!
            int foundIdx = m_catalog.findIndexByName(row.cable.name, static_cast<int>(row.cable.family));
            if (foundIdx < 0) {
                foundIdx = m_catalog.findIndexByName(row.cable.name, -1);
            }
            if (foundIdx >= 0) {
                row.cable = m_catalog.getAllRecords()[static_cast<size_t>(foundIdx)];
                writeSingleRowToGrid(r, row);
            } else {
                row.cable.catalogAmpacityA = 0.0;
                row.cable.stranding = "Manual";
                row.cable.numConductingStrands = 19;
                row.cable.strandDiameterMm = 0.0;
                row.cable.weightKgPerM = 0.0; // Será estimado pela seção e densidade do material
                row.cable.skinRatioTD = 0.0;  // Será calculado analiticamente
                if (row.cable.family == CableFamily::BareOverhead) {
                    row.cable.emissivity = 0.5;
                    row.cable.solarAbsorptivity = 0.5;
                    row.cable.maxOpTempC = 75.0;
                    row.cable.maxShortCircuitTempC = (row.cable.material.find("Aco") != std::string::npos) ? 300.0
                                                   : ((row.cable.material.find("Cobre") != std::string::npos) ? 250.0 : 200.0);
                } else {
                    row.cable.maxOpTempC = 90.0;
                    row.cable.maxShortCircuitTempC = 250.0;
                }
            }
        } else if (c == COL_MATERIAL) {
            // Se o usuário trocou o Material manualmente na grade, atualiza automaticamente o Alpha20 e T_lim CC padrão
            const double defAlpha = ConductorModel::defaultAlpha20ForMaterial(row.cable.material);
            row.cable.alpha20PerC = defAlpha;
            m_gridConductors->SetCellValue(r, COL_ALPHA20, fmtCell(defAlpha, 5));
            if (row.cable.stranding == "Manual") {
                row.cable.weightKgPerM = 0.0;
                row.cable.skinRatioTD = 0.0;
                if (row.cable.family == CableFamily::BareOverhead) {
                    row.cable.maxShortCircuitTempC = (row.cable.material.find("Aco") != std::string::npos) ? 300.0
                                                   : ((row.cable.material.find("Cobre") != std::string::npos) ? 250.0 : 200.0);
                }
            }
        } else if (c == COL_FAMILY) {
            // Se o usuário mudou a Família do Cabo manualmente na célula, abre o seletor para escolha conveniente
            openConductorPickerForRow(r);
        }
    }
    event.Skip();
}

void MainFrame::onGridHeaderMotion(wxMouseEvent& event) {
    wxWindow* hdrWin = m_gridConductors->GetGridColLabelWindow();
    if (!hdrWin) {
        event.Skip();
        return;
    }
    int col = m_gridConductors->XToCol(m_gridConductors->CalcUnscrolledPosition(event.GetPosition()).x);
    if (col != m_lastHoveredHeaderCol) {
        m_lastHoveredHeaderCol = col;
        wxString tip;
        switch (col) {
            case COL_CIRCUIT:   tip = u8("Número do Circuito (1, 2, ... para Fases; 0 para Cabos Guarda/Mensageiros/Neutros)."); break;
            case COL_ROLE:      tip = u8("Função elétrica: Fase A, Fase B, Fase C, Guarda/Para-Raios, Mensageiro ou Neutro Aterrado."); break;
            case COL_FAMILY:    tip = u8("Família construtiva: Aéreo Nu/Guarda, Protegido (Rede Compacta NBR 11873) ou Isolado Subterrâneo (NBR 7287/7286)."); break;
            case COL_NAME:      tip = u8("DUPLO CLIQUE AQUI para abrir o Catálogo Mestre de Condutores, ou digite um nome manualmente."); break;
            case COL_MATERIAL:  tip = u8("Material metálico do condutor: define automaticamente o coeficiente térmico Alpha20, a resistividade e as constantes K/beta de curto-circuito."); break;
            case COL_INSTALL:   tip = u8("Meio de Instalação: 'Auto (pelo Y)' adota Aéreo para Y >= 0 e Diretamente Enterrado para Y < 0. Para Eletroduto ou Galeria Subterrânea, selecione explicitamente."); break;
            case COL_X:         tip = u8("Coordenada horizontal X em metros [m] a partir do centro da estrutura/vala (esquerda negativo, direita positivo)."); break;
            case COL_Y:         tip = u8("Cota vertical Y em metros [m]: informe Y >= 0 para altura na torre/poste, ou Y < 0 para profundidade subterrânea (ex: -0,90 m)."); break;
            case COL_SAG:       tip = u8("Flecha máxima no meio do vão [m] para cabos aéreos. Pode deixar 0 para altura uniforme ou cálculo mecânico automático."); break;
            case COL_TENSION:   tip = u8("Tração mecânica horizontal de esticamento [kgf]. Usada apenas quando o cálculo automático de flecha estiver ativado."); break;
            case COL_NSUB:      tip = u8("Quantidade N de subcondutores por fase no feixe (1 = condutor simples; 2, 3, 4... = feixe expandido)."); break;
            case COL_BUND_S:    tip = u8("Espaçamento entre subcondutores adjacentes do feixe em metros [m] (ex: 0,45 m). Ignorado quando N = 1."); break;
            case COL_AREA:      tip = u8("Seção condutora efetiva em [mm²] (usada no cálculo de curto-circuito). PODE DEIXAR 0: o sistema estima automaticamente a partir de Rcc20 e do Material!"); break;
            case COL_DCOND:     tip = u8("Diâmetro externo metálico do condutor d_c em [mm]. Se 0, estimado pela seção transversal."); break;
            case COL_DEXT:      tip = u8("Diâmetro externo total do cabo D_e em [mm] (inclui cobertura na rede compacta ou isolação/capa no subterrâneo). Se 0, calculado automaticamente."); break;
            case COL_RDC20:     tip = u8("Resistência elétrica em CC a 20 °C em [Ohm/km]. Se 0, calculada pela resistividade e seção."); break;
            case COL_ALPHA20:   tip = u8("Coeficiente térmico de variação da resistência a 20 °C em [1/°C]. Ao trocar o Material ele é atualizado; se deixar 0, adota o valor normativo do Material."); break;
            case COL_GMR:       tip = u8("Raio Médio Geométrico individual do condutor em [mm]. PODE DEIXAR 0: o sistema calculará analiticamente pela formação dos fios!"); break;
            case COL_GROUNDING: tip = u8("Condição de aterramento: 'Contínuo / 2 Pontas' aplica Redução de Kron em Z; 'Seccionado / Ponto Único' elimina correntes circulantes longitudinais."); break;
            default: break;
        }
        hdrWin->SetToolTip(tip);
    }
    event.Skip();
}

void MainFrame::onCalculate(wxCommandEvent& /*event*/) {
    runCalculation(true);
}

void MainFrame::onOpenCatalogManager(wxCommandEvent& /*event*/) {
    ConductorPickerDialog dlg(this, m_catalog, -1, nullptr, false);
    dlg.ShowModal();
    m_statusBar->SetStatusText(
        u8("Catálogo atualizado (" + std::to_string(m_catalog.getAllRecords().size()) + " condutores disponíveis)."), 0);
}

void MainFrame::onExportUnifiedCatalog(wxCommandEvent& /*event*/) {
    wxFileDialog saveDlg(this, u8("Exportar Catálogo Mestre Unificado (CSV)"),
                         u8(m_catalog.getDataDirectory()), u8("catalogo_unificado_condutores.csv"),
                         u8("Arquivos CSV (*.csv)|*.csv"), wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
    if (saveDlg.ShowModal() != wxID_OK) return;

    std::string target = toStdUtf8(saveDlg.GetPath());
    if (m_catalog.exportUnifiedCsv(target)) {
        wxMessageBox(u8("Catálogo unificado exportado com sucesso para:\n" + target),
                     u8("Exportação Concluída"), wxOK | wxICON_INFORMATION, this);
    } else {
        wxMessageBox(u8("Falha ao gravar o arquivo CSV em:\n" + target),
                     u8("Erro de Gravação"), wxOK | wxICON_ERROR, this);
    }
}

void MainFrame::onCopyReport(wxCommandEvent& /*event*/) {
    wxString txt = m_txtReport->GetValue();
    if (txt.IsEmpty()) return;
    if (wxTheClipboard->Open()) {
        wxTheClipboard->SetData(new wxTextDataObject(txt));
        wxTheClipboard->Close();
        m_statusBar->SetStatusText(u8("Relatório técnico copiado para a área de transferência!"), 0);
    }
}

void MainFrame::onSaveReport(wxCommandEvent& /*event*/) {
    wxFileDialog saveDlg(this, u8("Salvar Relatório Técnico de Engenharia"),
                         "", u8("Relatorio_Parametros_Ampacidade.txt"),
                         u8("Arquivos de Texto (*.txt)|*.txt"), wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
    if (saveDlg.ShowModal() != wxID_OK) return;

    std::string path = toStdUtf8(saveDlg.GetPath());
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif
    std::ofstream ofs(std::filesystem::u8path(path), std::ios::binary | std::ios::trunc);
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
    if (!ofs.is_open()) {
        wxMessageBox(u8("Não foi possível salvar o arquivo em:\n" + path),
                     u8("Erro ao Salvar"), wxOK | wxICON_ERROR, this);
        return;
    }
    const unsigned char bom[3] = {0xEF, 0xBB, 0xBF};
    ofs.write(reinterpret_cast<const char*>(bom), 3);
    std::string content = toStdUtf8(m_txtReport->GetValue());
    ofs.write(content.data(), static_cast<std::streamsize>(content.size()));
    m_statusBar->SetStatusText(u8("Relatório salvo em: " + path), 0);
}

void MainFrame::onAbout(wxCommandEvent& /*event*/) {
    wxDialog dlg(this, wxID_ANY, u8("Sobre o Aplicativo"),
                 wxDefaultPosition, wxDefaultSize, wxDEFAULT_DIALOG_STYLE);

#ifdef __WINDOWS__
    wxIconBundle appIcons("AAAA_APP_ICON", static_cast<WXHINSTANCE>(nullptr));
#else
    wxIconBundle appIcons;
#endif
    if (appIcons.IsEmpty() && wxFileExists("src/app_icon.ico")) {
        appIcons = wxIconBundle("src/app_icon.ico", wxBITMAP_TYPE_ICO);
    }
    if (!appIcons.IsEmpty()) {
        dlg.SetIcons(appIcons);
    }

    auto* rootSizer = new wxBoxSizer(wxVERTICAL);
    auto* topRow = new wxBoxSizer(wxHORIZONTAL);

    if (!appIcons.IsEmpty()) {
        wxIcon ic = appIcons.GetIcon(wxSize(48, 48));
        if (ic.IsOk()) {
            wxBitmap bmp;
            bmp.CopyFromIcon(ic);
            auto* sbmp = new wxStaticBitmap(&dlg, wxID_ANY, bmp);
            topRow->Add(sbmp, 0, wxALIGN_TOP | wxRIGHT, 14);
        }
    }

    auto* infoCol = new wxBoxSizer(wxVERTICAL);

    auto* lblTitle = new wxStaticText(&dlg, wxID_ANY,
        u8("Calculadora de Parâmetros Elétricos de Linhas e Cabos (SEP)"));
    wxFont titleFont = lblTitle->GetFont();
    titleFont.SetWeight(wxFONTWEIGHT_BOLD);
    titleFont.SetPointSize(titleFont.GetPointSize() + 1);
    lblTitle->SetFont(titleFont);
    lblTitle->Wrap(430);
    infoCol->Add(lblTitle, 0, wxBOTTOM, 4);

    auto* lblVer = new wxStaticText(&dlg, wxID_ANY,
        u8("Versão 1.0.0  |  Desenvolvido em C++17 (Compilação Estática x64)"));
    infoCol->Add(lblVer, 0, wxBOTTOM, 8);

    auto* lblDesc = new wxStaticText(&dlg, wxID_ANY,
        u8("Ferramenta técnica para cálculo de matrizes de impedância longitudinal "
           "(Carson e Dubanton/Deri), capacitância e admitância transversal, redução de Kron, "
           "componentes simétricas, acoplamento mútuo, ampacidade térmica (IEEE 738 / ABNT NBR 11301) "
           "e curto-circuito (IEC 60724 / IEC 60949) em linhas aéreas, redes compactas e cabos subterrâneos."));
    lblDesc->Wrap(430);
    infoCol->Add(lblDesc, 0, wxBOTTOM, 10);

    auto* lblAuthor = new wxStaticText(&dlg, wxID_ANY,
        u8("Autor: Luciano Meurer (Engenheiro Eletricista) — lmeurer74@gmail.com\n"
           "Data de Desenvolvimento: Novembro/Dezembro de 2026"));
    infoCol->Add(lblAuthor, 0, wxBOTTOM, 8);

    auto* lblLic = new wxStaticText(&dlg, wxID_ANY,
        u8("Licença: Software Livre sob GNU General Public License v3.0 (GPLv3)."));
    wxFont boldFont = lblLic->GetFont();
    boldFont.SetWeight(wxFONTWEIGHT_BOLD);
    lblLic->SetFont(boldFont);
    infoCol->Add(lblLic, 0, wxBOTTOM, 4);

    auto* lnkGpl = new wxHyperlinkCtrl(&dlg, wxID_ANY,
        u8("Licença GNU GPLv3: https://www.gnu.org/licenses/gpl-3.0.html"),
        "https://www.gnu.org/licenses/gpl-3.0.html");
    infoCol->Add(lnkGpl, 0, wxBOTTOM, 10);

    infoCol->Add(new wxStaticLine(&dlg), 0, wxEXPAND | wxBOTTOM, 8);

    auto* lblProjects = new wxStaticText(&dlg, wxID_ANY, u8("Repositório e Ferramentas Utilizadas:"));
    lblProjects->SetFont(boldFont);
    infoCol->Add(lblProjects, 0, wxBOTTOM, 4);

    auto* lnkRepo = new wxHyperlinkCtrl(&dlg, wxID_ANY,
        u8("Repositório Oficial (GitHub): https://github.com/lmeurer74/calculo-parametros-linhas-cabos"),
        "https://github.com/lmeurer74/calculo-parametros-linhas-cabos");
    infoCol->Add(lnkRepo, 0, wxBOTTOM, 3);

    auto* lnkWx = new wxHyperlinkCtrl(&dlg, wxID_ANY,
        u8("wxWidgets (Framework GUI C++): https://wxwidgets.org/"),
        "https://wxwidgets.org/");
    infoCol->Add(lnkWx, 0, wxBOTTOM, 3);

    auto* lnkWxUi = new wxHyperlinkCtrl(&dlg, wxID_ANY,
        u8("wxUiEditor (Modelagem Visual de Interface): https://github.com/KeyWorksRW/wxUiEditor"),
        "https://github.com/KeyWorksRW/wxUiEditor");
    infoCol->Add(lnkWxUi, 0, wxBOTTOM, 4);

    topRow->Add(infoCol, 1, wxEXPAND);
    rootSizer->Add(topRow, 1, wxEXPAND | wxALL, 16);

    rootSizer->Add(new wxStaticLine(&dlg), 0, wxEXPAND | wxLEFT | wxRIGHT, 16);

    auto* btnSizer = new wxBoxSizer(wxHORIZONTAL);
    btnSizer->AddStretchSpacer(1);
    auto* btnOk = new wxButton(&dlg, wxID_OK, u8("Fechar"));
    btnOk->SetDefault();
    btnSizer->Add(btnOk, 0);
    rootSizer->Add(btnSizer, 0, wxEXPAND | wxALL, 12);

    dlg.SetSizerAndFit(rootSizer);
    dlg.CentreOnParent();
    dlg.ShowModal();
}

void MainFrame::onExit(wxCommandEvent& /*event*/) {
    Close(true);
}

} // namespace LineCalc
