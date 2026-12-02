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
#include "ConductorPickerDialogBase.h"

#include <vector>

namespace LineCalc {

/**
 * @brief Diálogo interativo de consulta, filtragem, edição e cadastro de condutores
 * conectado diretamente aos 3 catálogos CSV (Nus/Guarda, Protegidos e Isolados Subterrâneos).
 */
class ConductorPickerDialog : public ConductorPickerDialogBase {
public:
    ConductorPickerDialog(wxWindow* parent,
                          ConductorCatalogManager& catalog,
                          int initialFamilyFilter = -1,
                          const ConductorRecord* initialRecord = nullptr,
                          bool selectionMode = true);

    const ConductorRecord& getSelectedRecord() const noexcept { return m_selectedRecord; }

private:
    ConductorCatalogManager& m_catalog;
    std::vector<ConductorRecord> m_filteredRecords;
    ConductorRecord m_selectedRecord;
    bool m_selectionMode = true;

    void setupListColumns();
    void refreshTypeChoices();
    void refreshList();
    void populateFieldsFromRecord(const ConductorRecord& rec);
    ConductorRecord readRecordFromFields() const;
    void updateInsulationControlsState();

    // Tratadores de eventos da interface
    void onFilterFamilyChanged(wxCommandEvent& event);
    void onFilterChanged(wxCommandEvent& event);
    void onClearFilters(wxCommandEvent& event);
    void onListItemSelected(wxListEvent& event);
    void onListItemActivated(wxListEvent& event);
    void onEditFamilyChanged(wxCommandEvent& event);
    void onSaveToDatabase(wxCommandEvent& event);
    void onClearFields(wxCommandEvent& event);
    void onConfirmOk(wxCommandEvent& event);
};

} // namespace LineCalc
