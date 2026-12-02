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
#include "ConductorPickerDialog.hpp"
#include "NumberFormat.hpp"

#include <wx/display.h>
#include <wx/iconbndl.h>
#include <wx/msgdlg.h>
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

wxString fmtWxDouble(double val, int prec = 4) {
    return u8(NumberFormat::formatDouble(val, prec, true));
}

void selectChoiceStringOrDefault(wxChoice* choice, const std::string& target, int fallbackIdx = 0) {
    int idx = choice->FindString(u8(target), false);
    if (idx != wxNOT_FOUND) {
        choice->SetSelection(idx);
    } else if (choice->GetCount() > 0) {
        choice->SetSelection(fallbackIdx);
    }
}

} // namespace

ConductorPickerDialog::ConductorPickerDialog(wxWindow* parent,
                                             ConductorCatalogManager& catalog,
                                             int initialFamilyFilter,
                                             const ConductorRecord* initialRecord,
                                             bool selectionMode)
    : ConductorPickerDialogBase(parent),
      m_catalog(catalog),
      m_selectionMode(selectionMode) {

    // Aplica ícone do programa (via recurso Win32) e ajusta tamanho para caber em telas de 14"
#ifdef __WINDOWS__
    wxIconBundle appIcons("AAAA_APP_ICON", static_cast<WXHINSTANCE>(nullptr));
    if (!appIcons.IsEmpty()) {
        SetIcons(appIcons);
    }
#endif
    int dispIdx = wxDisplay::GetFromWindow(parent ? parent : this);
    wxRect clientArea = wxDisplay(dispIdx != wxNOT_FOUND ? dispIdx : 0).GetClientArea();
    int targetW = std::min(1020, static_cast<int>(clientArea.GetWidth() * 0.92));
    int targetH = std::min(630, static_cast<int>(clientArea.GetHeight() * 0.90));
    SetSize(wxSize(std::max(840, targetW), std::max(520, targetH)));
    Centre(wxBOTH);

    if (!m_selectionMode) {
        m_btnOk->SetLabel(u8("Fechar Gerenciador"));
    }

    setupListColumns();

    if (initialFamilyFilter >= 0 && initialFamilyFilter <= 2) {
        m_choiceFilterFamily->SetSelection(initialFamilyFilter + 1);
    } else {
        m_choiceFilterFamily->SetSelection(0);
    }

    refreshTypeChoices();
    refreshList();

    if (initialRecord != nullptr && !initialRecord->name.empty()) {
        populateFieldsFromRecord(*initialRecord);
        // Tenta selecionar o item correspondente na lista filtrada
        for (size_t i = 0; i < m_filteredRecords.size(); ++i) {
            if (m_filteredRecords[i].name == initialRecord->name) {
                m_listConductors->Select(static_cast<long>(i));
                m_listConductors->EnsureVisible(static_cast<long>(i));
                break;
            }
        }
    } else if (!m_filteredRecords.empty()) {
        m_listConductors->Select(0);
        populateFieldsFromRecord(m_filteredRecords[0]);
    } else {
        updateInsulationControlsState();
    }

    // Vinculação dos eventos
    m_choiceFilterFamily->Bind(wxEVT_CHOICE, &ConductorPickerDialog::onFilterFamilyChanged, this);
    m_choiceFilterType->Bind(wxEVT_CHOICE, &ConductorPickerDialog::onFilterChanged, this);
    m_txtSearchName->Bind(wxEVT_TEXT, &ConductorPickerDialog::onFilterChanged, this);
    m_btnClearFilters->Bind(wxEVT_BUTTON, &ConductorPickerDialog::onClearFilters, this);

    m_listConductors->Bind(wxEVT_LIST_ITEM_SELECTED, &ConductorPickerDialog::onListItemSelected, this);
    m_listConductors->Bind(wxEVT_LIST_ITEM_ACTIVATED, &ConductorPickerDialog::onListItemActivated, this);

    m_choiceEditFamily->Bind(wxEVT_CHOICE, &ConductorPickerDialog::onEditFamilyChanged, this);
    m_btnSaveToDb->Bind(wxEVT_BUTTON, &ConductorPickerDialog::onSaveToDatabase, this);
    m_btnClearFields->Bind(wxEVT_BUTTON, &ConductorPickerDialog::onClearFields, this);
    m_btnOk->Bind(wxEVT_BUTTON, &ConductorPickerDialog::onConfirmOk, this);
}

void ConductorPickerDialog::setupListColumns() {
    m_listConductors->ClearAll();
    m_listConductors->AppendColumn(u8("Família"), wxLIST_FORMAT_LEFT, 145);
    m_listConductors->AppendColumn(u8("Tipo"), wxLIST_FORMAT_LEFT, 85);
    m_listConductors->AppendColumn(u8("Série/kV"), wxLIST_FORMAT_LEFT, 75);
    m_listConductors->AppendColumn(u8("Nome Comercial / Especificação"), wxLIST_FORMAT_LEFT, 310);
    m_listConductors->AppendColumn(u8("Material"), wxLIST_FORMAT_LEFT, 110);
    m_listConductors->AppendColumn(u8("Seção [mm²]"), wxLIST_FORMAT_RIGHT, 85);
    m_listConductors->AppendColumn(u8("D_cond [mm]"), wxLIST_FORMAT_RIGHT, 85);
    m_listConductors->AppendColumn(u8("D_ext [mm]"), wxLIST_FORMAT_RIGHT, 80);
    m_listConductors->AppendColumn(u8("Rcc20 [Ω/km]"), wxLIST_FORMAT_RIGHT, 95);
    m_listConductors->AppendColumn(u8("GMR [mm]"), wxLIST_FORMAT_RIGHT, 75);
    m_listConductors->AppendColumn(u8("Ampac. [A]"), wxLIST_FORMAT_RIGHT, 80);
}

void ConductorPickerDialog::refreshTypeChoices() {
    int famSel = m_choiceFilterFamily->GetSelection();
    int famFilter = (famSel <= 0) ? -1 : (famSel - 1);

    wxString previousType = m_choiceFilterType->GetStringSelection();
    m_choiceFilterType->Clear();
    m_choiceFilterType->Append(u8("Todos"));

    auto types = m_catalog.getAvailableTypes(famFilter);
    for (const auto& t : types) {
        m_choiceFilterType->Append(u8(t));
    }

    int prevIdx = m_choiceFilterType->FindString(previousType);
    m_choiceFilterType->SetSelection(prevIdx != wxNOT_FOUND ? prevIdx : 0);
}

void ConductorPickerDialog::refreshList() {
    int famSel = m_choiceFilterFamily->GetSelection();
    int famFilter = (famSel <= 0) ? -1 : (famSel - 1);
    std::string typeFilter = toStdUtf8(m_choiceFilterType->GetStringSelection());
    std::string nameFilter = toStdUtf8(m_txtSearchName->GetValue());

    m_filteredRecords = m_catalog.filterRecords(famFilter, typeFilter, nameFilter);

    m_listConductors->Freeze();
    m_listConductors->DeleteAllItems();
    for (size_t i = 0; i < m_filteredRecords.size(); ++i) {
        const auto& r = m_filteredRecords[i];
        long itemIdx = m_listConductors->InsertItem(static_cast<long>(i), u8(familyToLabelPtBr(r.family)));
        m_listConductors->SetItem(itemIdx, 1, u8(r.typeCode));
        m_listConductors->SetItem(itemIdx, 2, u8(r.seriesOrClass));
        m_listConductors->SetItem(itemIdx, 3, u8(r.name));
        m_listConductors->SetItem(itemIdx, 4, u8(r.material));
        m_listConductors->SetItem(itemIdx, 5, fmtWxDouble(r.totalAreaMm2, 2));
        m_listConductors->SetItem(itemIdx, 6, fmtWxDouble(r.conductorDiameterMm, 2));
        m_listConductors->SetItem(itemIdx, 7, fmtWxDouble(r.overallDiameterMm, 2));
        m_listConductors->SetItem(itemIdx, 8, fmtWxDouble(r.rDc20OhmKm, 5));
        m_listConductors->SetItem(itemIdx, 9, fmtWxDouble(r.gmrMm, 2));
        m_listConductors->SetItem(itemIdx, 10, fmtWxDouble(r.catalogAmpacityA, 0));
    }
    m_listConductors->Thaw();
}

void ConductorPickerDialog::populateFieldsFromRecord(const ConductorRecord& rec) {
    m_selectedRecord = rec;
    m_choiceEditFamily->SetSelection(static_cast<int>(rec.family));
    m_txtEditType->SetValue(u8(rec.typeCode));
    m_txtEditSeries->SetValue(u8(rec.seriesOrClass));
    selectChoiceStringOrDefault(m_choiceEditMaterial, rec.material, 0);
    m_txtEditName->SetValue(u8(rec.name));
    m_txtEditStranding->SetValue(u8(rec.stranding));
    m_txtEditNumStrands->SetValue(wxString::Format("%d", rec.numConductingStrands));
    m_txtEditStrandDiam->SetValue(fmtWxDouble(rec.strandDiameterMm, 3));
    m_txtEditTotalArea->SetValue(fmtWxDouble(rec.totalAreaMm2, 2));
    m_txtEditCondArea->SetValue(fmtWxDouble(rec.conductingAreaMm2, 2));
    m_txtEditCondDiam->SetValue(fmtWxDouble(rec.conductorDiameterMm, 3));
    m_txtEditWeight->SetValue(fmtWxDouble(rec.weightKgPerM, 4));
    m_txtEditRdc20->SetValue(fmtWxDouble(rec.rDc20OhmKm, 5));
    m_txtEditGmr->SetValue(fmtWxDouble(rec.gmrMm, 3));
    m_txtEditAlpha20->SetValue(fmtWxDouble(rec.alpha20PerC, 5));
    m_txtEditSkinTD->SetValue(fmtWxDouble(rec.skinRatioTD, 3));
    m_txtEditAmpacity->SetValue(fmtWxDouble(rec.catalogAmpacityA, 1));
    m_txtEditMaxOpTemp->SetValue(fmtWxDouble(rec.maxOpTempC, 1));
    m_txtEditMaxCCTemp->SetValue(fmtWxDouble(rec.maxShortCircuitTempC, 1));
    m_txtEditEmissivity->SetValue(fmtWxDouble(rec.emissivity, 2));
    m_txtEditSolarAbs->SetValue(fmtWxDouble(rec.solarAbsorptivity, 2));

    selectChoiceStringOrDefault(m_choiceEditInsulMat, rec.insulationMaterial, 0);
    m_txtEditInsulThick->SetValue(fmtWxDouble(rec.insulationThicknessMm, 2));
    m_txtEditSemiIn->SetValue(fmtWxDouble(rec.semiCondInnerMm, 2));
    m_txtEditSemiOut->SetValue(fmtWxDouble(rec.semiCondOuterMm, 2));
    m_txtEditDiamOverInsul->SetValue(fmtWxDouble(rec.diameterOverInsulationMm, 2));
    m_txtEditEpsR->SetValue(fmtWxDouble(rec.relativePermittivity, 2));
    m_txtEditTanDelta->SetValue(fmtWxDouble(rec.tanDelta, 4));
    m_txtEditRhoInsul->SetValue(fmtWxDouble(rec.thermalResInsulationKmW, 2));

    m_choiceEditShieldType->SetSelection(static_cast<int>(rec.shieldType));
    selectChoiceStringOrDefault(m_choiceEditShieldMat, rec.shieldMaterial, 0);
    m_txtEditNumShieldWires->SetValue(wxString::Format("%d", rec.numShieldWires));
    m_txtEditShieldWireDiam->SetValue(fmtWxDouble(rec.shieldWireDiameterMm, 3));
    m_txtEditTapeThick->SetValue(fmtWxDouble(rec.shieldTapeThicknessMm, 3));
    m_txtEditTapeOverlap->SetValue(fmtWxDouble(rec.shieldTapeOverlapPct, 1));
    selectChoiceStringOrDefault(m_choiceEditJacketMat, rec.outerJacketMaterial, 0);
    m_txtEditJacketThick->SetValue(fmtWxDouble(rec.outerJacketThicknessMm, 2));
    m_txtEditRhoJacket->SetValue(fmtWxDouble(rec.thermalResJacketKmW, 2));
    m_txtEditOverallDiam->SetValue(fmtWxDouble(rec.overallDiameterMm, 2));

    updateInsulationControlsState();
}

ConductorRecord ConductorPickerDialog::readRecordFromFields() const {
    ConductorRecord rec;
    int famSel = m_choiceEditFamily->GetSelection();
    rec.family = (famSel == 1) ? CableFamily::CoveredCompact
               : ((famSel == 2) ? CableFamily::InsulatedUnderground : CableFamily::BareOverhead);

    rec.typeCode = toStdUtf8(m_txtEditType->GetValue());
    rec.seriesOrClass = toStdUtf8(m_txtEditSeries->GetValue());
    rec.material = toStdUtf8(m_choiceEditMaterial->GetStringSelection());
    rec.name = toStdUtf8(m_txtEditName->GetValue());
    rec.stranding = toStdUtf8(m_txtEditStranding->GetValue());
    rec.numConductingStrands = ConductorCatalogManager::parseIntSafe(toStdUtf8(m_txtEditNumStrands->GetValue()), 7);
    rec.strandDiameterMm = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtEditStrandDiam->GetValue()), 0.0);
    rec.totalAreaMm2 = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtEditTotalArea->GetValue()), 0.0);
    rec.conductingAreaMm2 = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtEditCondArea->GetValue()), 0.0);
    if (rec.conductingAreaMm2 <= 0.0) rec.conductingAreaMm2 = rec.totalAreaMm2;

    rec.conductorDiameterMm = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtEditCondDiam->GetValue()), 0.0);
    rec.weightKgPerM = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtEditWeight->GetValue()), 0.0);
    rec.rDc20OhmKm = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtEditRdc20->GetValue()), 0.0);
    rec.gmrMm = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtEditGmr->GetValue()), 0.0);
    rec.alpha20PerC = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtEditAlpha20->GetValue()), 0.0);
    rec.skinRatioTD = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtEditSkinTD->GetValue()), 0.0);
    rec.catalogAmpacityA = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtEditAmpacity->GetValue()), 0.0);
    rec.maxOpTempC = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtEditMaxOpTemp->GetValue()), 75.0);
    rec.maxShortCircuitTempC = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtEditMaxCCTemp->GetValue()), 200.0);
    rec.emissivity = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtEditEmissivity->GetValue()), 0.5);
    rec.solarAbsorptivity = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtEditSolarAbs->GetValue()), 0.5);

    rec.insulationMaterial = toStdUtf8(m_choiceEditInsulMat->GetStringSelection());
    rec.insulationThicknessMm = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtEditInsulThick->GetValue()), 0.0);
    rec.semiCondInnerMm = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtEditSemiIn->GetValue()), 0.0);
    rec.semiCondOuterMm = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtEditSemiOut->GetValue()), 0.0);
    rec.diameterOverInsulationMm = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtEditDiamOverInsul->GetValue()), 0.0);
    rec.relativePermittivity = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtEditEpsR->GetValue()), 2.5);
    rec.tanDelta = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtEditTanDelta->GetValue()), 0.001);
    rec.thermalResInsulationKmW = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtEditRhoInsul->GetValue()), 3.5);

    int shSel = m_choiceEditShieldType->GetSelection();
    rec.shieldType = (shSel == 1) ? ShieldType::ConcentricNeutral
                   : ((shSel == 2) ? ShieldType::TapeShield : ShieldType::None);
    rec.shieldMaterial = toStdUtf8(m_choiceEditShieldMat->GetStringSelection());
    rec.numShieldWires = ConductorCatalogManager::parseIntSafe(toStdUtf8(m_txtEditNumShieldWires->GetValue()), 0);
    rec.shieldWireDiameterMm = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtEditShieldWireDiam->GetValue()), 0.0);
    rec.shieldTapeThicknessMm = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtEditTapeThick->GetValue()), 0.0);
    rec.shieldTapeOverlapPct = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtEditTapeOverlap->GetValue()), 15.0);
    rec.outerJacketMaterial = toStdUtf8(m_choiceEditJacketMat->GetStringSelection());
    rec.outerJacketThicknessMm = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtEditJacketThick->GetValue()), 0.0);
    rec.thermalResJacketKmW = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtEditRhoJacket->GetValue()), 3.5);
    rec.overallDiameterMm = ConductorCatalogManager::parseDoubleSafe(toStdUtf8(m_txtEditOverallDiam->GetValue()), 0.0);

    if (rec.family == CableFamily::BareOverhead) {
        rec.insulationMaterial = "Nenhuma";
        rec.shieldType = ShieldType::None;
        if (rec.overallDiameterMm <= 0.0) rec.overallDiameterMm = rec.conductorDiameterMm;
    }
    return rec;
}

void ConductorPickerDialog::updateInsulationControlsState() {
    int fam = m_choiceEditFamily->GetSelection();
    const bool hasPoly = (fam == 1 || fam == 2);
    const bool isUnderground = (fam == 2);

    m_choiceEditInsulMat->Enable(hasPoly);
    m_txtEditInsulThick->Enable(hasPoly);
    m_txtEditEpsR->Enable(hasPoly);
    m_txtEditRhoInsul->Enable(hasPoly);
    m_txtEditOverallDiam->Enable(true);

    m_txtEditSemiIn->Enable(isUnderground);
    m_txtEditSemiOut->Enable(isUnderground);
    m_txtEditDiamOverInsul->Enable(isUnderground);
    m_txtEditTanDelta->Enable(isUnderground);
    m_choiceEditShieldType->Enable(isUnderground);
    m_choiceEditShieldMat->Enable(isUnderground);
    m_txtEditNumShieldWires->Enable(isUnderground);
    m_txtEditShieldWireDiam->Enable(isUnderground);
    m_txtEditTapeThick->Enable(isUnderground);
    m_txtEditTapeOverlap->Enable(isUnderground);
    m_choiceEditJacketMat->Enable(isUnderground);
    m_txtEditJacketThick->Enable(isUnderground);
    m_txtEditRhoJacket->Enable(isUnderground);
}

void ConductorPickerDialog::onFilterFamilyChanged(wxCommandEvent& /*event*/) {
    refreshTypeChoices();
    refreshList();
}

void ConductorPickerDialog::onFilterChanged(wxCommandEvent& /*event*/) {
    refreshList();
}

void ConductorPickerDialog::onClearFilters(wxCommandEvent& /*event*/) {
    m_choiceFilterFamily->SetSelection(0);
    m_txtSearchName->ChangeValue("");
    refreshTypeChoices();
    refreshList();
}

void ConductorPickerDialog::onListItemSelected(wxListEvent& event) {
    long idx = event.GetIndex();
    if (idx >= 0 && static_cast<size_t>(idx) < m_filteredRecords.size()) {
        populateFieldsFromRecord(m_filteredRecords[static_cast<size_t>(idx)]);
    }
}

void ConductorPickerDialog::onListItemActivated(wxListEvent& event) {
    long idx = event.GetIndex();
    if (idx >= 0 && static_cast<size_t>(idx) < m_filteredRecords.size()) {
        populateFieldsFromRecord(m_filteredRecords[static_cast<size_t>(idx)]);
        if (m_selectionMode) {
            m_selectedRecord = readRecordFromFields();
            EndModal(wxID_OK);
        }
    }
}

void ConductorPickerDialog::onEditFamilyChanged(wxCommandEvent& /*event*/) {
    updateInsulationControlsState();
}

void ConductorPickerDialog::onSaveToDatabase(wxCommandEvent& /*event*/) {
    ConductorRecord rec = readRecordFromFields();
    if (rec.name.empty()) {
        wxMessageBox(u8("Informe um Nome Único para o condutor antes de salvar no banco de dados."),
                     u8("Nome Obrigatório"), wxOK | wxICON_WARNING, this);
        m_txtEditName->SetFocus();
        return;
    }

    int existingIdx = m_catalog.findIndexByName(rec.name, static_cast<int>(rec.family));
    bool allowOverwrite = false;

    if (existingIdx >= 0) {
        int ans = wxMessageBox(
            u8("O condutor '" + rec.name + "' já existe nesta família do banco de dados.\n\n"
               "Deseja atualizar e sobrescrever o condutor existente?"),
            u8("Confirmar Atualização de Condutor Existente"),
            wxYES_NO | wxICON_QUESTION, this);

        if (ans == wxYES) {
            allowOverwrite = true;
        } else {
            wxMessageBox(
                u8("Operação cancelada para preservar o cadastro original.\n"
                   "Digite um outro nome no campo 'Nome Único' para salvar como um novo condutor."),
                u8("Informe um Novo Nome"), wxOK | wxICON_INFORMATION, this);
            m_txtEditName->SetFocus();
            m_txtEditName->SelectAll();
            return;
        }
    }

    std::string errMsg;
    if (!m_catalog.upsertRecord(rec, allowOverwrite, errMsg)) {
        wxMessageBox(u8(errMsg), u8("Erro ao Salvar no Catálogo"), wxOK | wxICON_ERROR, this);
        return;
    }

    m_selectedRecord = rec;
    refreshTypeChoices();
    refreshList();

    wxMessageBox(
        u8(existingIdx >= 0
           ? ("Condutor '" + rec.name + "' atualizado com sucesso no banco de dados CSV!")
           : ("Novo condutor '" + rec.name + "' cadastrado com sucesso no banco de dados CSV!")),
        u8("Catálogo Atualizado"), wxOK | wxICON_INFORMATION, this);
}

void ConductorPickerDialog::onClearFields(wxCommandEvent& /*event*/) {
    ConductorRecord blank;
    int famSel = m_choiceEditFamily->GetSelection();
    blank.family = (famSel == 1) ? CableFamily::CoveredCompact
                 : ((famSel == 2) ? CableFamily::InsulatedUnderground : CableFamily::BareOverhead);
    blank.name = "";
    blank.typeCode = (famSel == 1) ? "CP-XLPE" : ((famSel == 2) ? "XLPE-FIOS" : "CAA");
    blank.seriesOrClass = (famSel == 0) ? "Métrica" : "15";
    blank.totalAreaMm2 = 120.0;
    blank.conductingAreaMm2 = 120.0;
    blank.gmrMm = 0.0; // Calculado automaticamente se deixado 0
    if (famSel == 1) {
        blank.insulationMaterial = "XLPE";
        blank.insulationThicknessMm = 3.0;
        blank.maxOpTempC = 90.0;
        blank.maxShortCircuitTempC = 250.0;
    } else if (famSel == 2) {
        blank.insulationMaterial = "XLPE";
        blank.semiCondInnerMm = 0.5;
        blank.insulationThicknessMm = 4.5;
        blank.semiCondOuterMm = 0.6;
        blank.shieldType = ShieldType::ConcentricNeutral;
        blank.numShieldWires = 20;
        blank.shieldWireDiameterMm = 1.0;
        blank.outerJacketThicknessMm = 2.2;
        blank.maxOpTempC = 90.0;
        blank.maxShortCircuitTempC = 250.0;
    }
    populateFieldsFromRecord(blank);
    m_txtEditName->SetFocus();
}

void ConductorPickerDialog::onConfirmOk(wxCommandEvent& /*event*/) {
    if (!m_selectionMode) {
        EndModal(wxID_OK);
        return;
    }
    ConductorRecord rec = readRecordFromFields();
    if (rec.name.empty()) {
        wxMessageBox(u8("Selecione um condutor na lista ou preencha seu nome antes de confirmar."),
                     u8("Condutor Não Selecionado"), wxOK | wxICON_WARNING, this);
        return;
    }
    m_selectedRecord = rec;
    EndModal(wxID_OK);
}

} // namespace LineCalc
