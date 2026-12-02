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

#include <wx/clipbrd.h>
#include <wx/dataobj.h>
#include <wx/filedlg.h>
#include <wx/grid.h>
#include <wx/menu.h>
#include <wx/msgdlg.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <set>
#include <string>
#include <vector>

namespace LineCalc {

/**
 * @brief Utilitário reutilizável que adiciona suporte completo de Área de Transferência e Exportação
 * a qualquer wxGrid do aplicativo:
 * - Ctrl+C: Copia as células/linhas selecionadas incluindo automaticamente os nomes das colunas no topo (formato TSV p/ Excel e Bloco de Notas);
 * - Ctrl+Shift+C: Copia a tabela inteira com os cabeçalhos das colunas;
 * - Ctrl+A: Seleciona toda a grade;
 * - Botão Direito do Mouse: Abre menu de contexto rápido com todas as opções acima + Exportar para CSV (;).
 */
class GridClipboardHelper {
public:
    static void attach(wxGrid* grid, bool includeRowLabels = false) {
        if (!grid) return;

        // Atalhos de teclado (Ctrl+C, Ctrl+Shift+C, Ctrl+A)
        grid->Bind(wxEVT_KEY_DOWN, [grid, includeRowLabels](wxKeyEvent& event) {
            if (event.ControlDown()) {
                const int key = event.GetKeyCode();
                if (key == 'C' || key == 'c') {
                    if (event.ShiftDown()) {
                        copyGridToClipboard(grid, true, includeRowLabels);
                    } else {
                        copyGridToClipboard(grid, false, includeRowLabels);
                    }
                    return;
                }
                if (key == 'A' || key == 'a') {
                    grid->SelectAll();
                    return;
                }
            }
            event.Skip();
        });

        // Menu de contexto ao clicar com o botão direito nas células ou nos rótulos
        auto showContextMenu = [grid, includeRowLabels](const wxPoint& pos) {
            enum {
                ID_COPY_SEL = 29101,
                ID_COPY_ALL = 29102,
                ID_SEL_ALL  = 29103,
                ID_EXP_CSV  = 29104
            };
            wxMenu menu;
            menu.Append(ID_COPY_SEL, wxString::FromUTF8("Copiar Seleção com Cabeçalhos\tCtrl+C"));
            menu.Append(ID_COPY_ALL, wxString::FromUTF8("Copiar Tabela Inteira com Cabeçalhos\tCtrl+Shift+C"));
            menu.AppendSeparator();
            menu.Append(ID_SEL_ALL,  wxString::FromUTF8("Selecionar Tudo\tCtrl+A"));
            menu.AppendSeparator();
            menu.Append(ID_EXP_CSV,  wxString::FromUTF8("Exportar Tabela para CSV (Excel)..."));

            const int cmd = grid->GetPopupMenuSelectionFromUser(menu, pos);
            if (cmd == ID_COPY_SEL) {
                copyGridToClipboard(grid, false, includeRowLabels);
            } else if (cmd == ID_COPY_ALL) {
                copyGridToClipboard(grid, true, includeRowLabels);
            } else if (cmd == ID_SEL_ALL) {
                grid->SelectAll();
            } else if (cmd == ID_EXP_CSV) {
                exportGridToCsvFile(grid, includeRowLabels);
            }
        };

        grid->Bind(wxEVT_GRID_CELL_RIGHT_CLICK, [showContextMenu](wxGridEvent& ev) {
            showContextMenu(ev.GetPosition());
        });
        grid->Bind(wxEVT_GRID_LABEL_RIGHT_CLICK, [showContextMenu](wxGridEvent& ev) {
            showContextMenu(ev.GetPosition());
        });
    }

    static void copyGridToClipboard(wxGrid* grid, bool forceEntireGrid, bool includeRowLabels) {
        if (!grid || grid->GetNumberCols() == 0) return;

        std::vector<int> rows;
        std::vector<int> cols;

        if (!forceEntireGrid) {
            collectSelectedRowsAndCols(grid, rows, cols);
        }

        // Se o usuário deu Ctrl+C com apenas 1 célula focada em grade somente-leitura (ou pediu tabela inteira),
        // copia todas as linhas/colunas caso haja <= 1 célula selecionada na grade de resumo, ou a seleção exata
        if (forceEntireGrid || rows.empty() || cols.empty() ||
            (!grid->IsEditable() && rows.size() == 1 && cols.size() == 1 && !grid->IsInSelection(rows[0], cols[0]))) {
            rows.clear();
            cols.clear();
            for (int r = 0; r < grid->GetNumberRows(); ++r) rows.push_back(r);
            for (int c = 0; c < grid->GetNumberCols(); ++c) cols.push_back(c);
        }

        if (cols.empty()) return;

        wxString tsv;
        // 1. Primeira linha: Nomes das Colunas separados por TAB (\t) -> cola perfeito no Excel e Bloco de Notas!
        if (includeRowLabels) {
            tsv += wxString::FromUTF8("Ref.");
            if (!cols.empty()) tsv += "\t";
        }
        for (size_t ic = 0; ic < cols.size(); ++ic) {
            wxString colTitle = grid->GetColLabelValue(cols[ic]);
            colTitle.Replace("\r", " ");
            colTitle.Replace("\n", " ");
            colTitle.Replace("\t", " ");
            tsv += colTitle;
            if (ic + 1 < cols.size()) tsv += "\t";
        }
        tsv += "\r\n";

        // 2. Linhas de dados selecionadas
        for (int r : rows) {
            if (includeRowLabels) {
                wxString rowTitle = grid->GetRowLabelValue(r);
                rowTitle.Replace("\t", " ");
                tsv += rowTitle + "\t";
            }
            for (size_t ic = 0; ic < cols.size(); ++ic) {
                wxString val = grid->GetCellValue(r, cols[ic]);
                val.Replace("\r", " ");
                val.Replace("\n", " ");
                val.Replace("\t", " ");
                tsv += val;
                if (ic + 1 < cols.size()) tsv += "\t";
            }
            tsv += "\r\n";
        }

        if (wxTheClipboard->Open()) {
            wxTheClipboard->SetData(new wxTextDataObject(tsv));
            wxTheClipboard->Close();
        }
    }

    static void exportGridToCsvFile(wxGrid* grid, bool includeRowLabels) {
        if (!grid) return;
        wxFileDialog saveDlg(grid, wxString::FromUTF8("Exportar Tabela para CSV (Compatível com Excel)"),
                             "", wxString::FromUTF8("Tabela_Exportada.csv"),
                             wxString::FromUTF8("Arquivos CSV (*.csv)|*.csv"),
                             wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
        if (saveDlg.ShowModal() != wxID_OK) return;

        auto utf8Path = saveDlg.GetPath().utf8_str();
        std::string path(utf8Path.data(), utf8Path.length());
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif
        std::ofstream ofs(std::filesystem::u8path(path), std::ios::binary | std::ios::trunc);
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
        if (!ofs.is_open()) {
            wxMessageBox(wxString::FromUTF8("Não foi possível gravar o arquivo CSV."),
                         wxString::FromUTF8("Erro"), wxOK | wxICON_ERROR, grid);
            return;
        }

        // BOM UTF-8 para abertura direta com acentos no Excel
        const unsigned char bom[3] = {0xEF, 0xBB, 0xBF};
        ofs.write(reinterpret_cast<const char*>(bom), 3);

        auto cleanCsvField = [](wxString s) -> std::string {
            s.Replace("\r", " ");
            s.Replace("\n", " ");
            s.Replace(";", ",");
            auto b = s.utf8_str();
            return std::string(b.data(), b.length());
        };

        const int nCols = grid->GetNumberCols();
        const int nRows = grid->GetNumberRows();

        if (includeRowLabels) {
            ofs << "Ref." << (nCols > 0 ? ";" : "");
        }
        for (int c = 0; c < nCols; ++c) {
            ofs << cleanCsvField(grid->GetColLabelValue(c));
            if (c + 1 < nCols) ofs << ';';
        }
        ofs << "\r\n";

        for (int r = 0; r < nRows; ++r) {
            if (includeRowLabels) {
                ofs << cleanCsvField(grid->GetRowLabelValue(r)) << (nCols > 0 ? ";" : "");
            }
            for (int c = 0; c < nCols; ++c) {
                ofs << cleanCsvField(grid->GetCellValue(r, c));
                if (c + 1 < nCols) ofs << ';';
            }
            ofs << "\r\n";
        }
    }

private:
    static void collectSelectedRowsAndCols(wxGrid* grid, std::vector<int>& outRows, std::vector<int>& outCols) {
        std::set<int> rowSet;
        std::set<int> colSet;
        const int nRows = grid->GetNumberRows();
        const int nCols = grid->GetNumberCols();

        // Linhas inteiras selecionadas
        wxArrayInt selRows = grid->GetSelectedRows();
        for (size_t i = 0; i < selRows.GetCount(); ++i) {
            rowSet.insert(selRows[i]);
            for (int c = 0; c < nCols; ++c) colSet.insert(c);
        }

        // Colunas inteiras selecionadas
        wxArrayInt selCols = grid->GetSelectedCols();
        for (size_t i = 0; i < selCols.GetCount(); ++i) {
            colSet.insert(selCols[i]);
            for (int r = 0; r < nRows; ++r) rowSet.insert(r);
        }

        // Blocos retangulares arrastados com o mouse ou Shift+Setas
        wxGridCellCoordsArray tl = grid->GetSelectionBlockTopLeft();
        wxGridCellCoordsArray br = grid->GetSelectionBlockBottomRight();
        const size_t nBlocks = std::min(tl.GetCount(), br.GetCount());
        for (size_t b = 0; b < nBlocks; ++b) {
            for (int r = tl[b].GetRow(); r <= br[b].GetRow(); ++r) rowSet.insert(r);
            for (int c = tl[b].GetCol(); c <= br[b].GetCol(); ++c) colSet.insert(c);
        }

        // Células individuais selecionadas com Ctrl+Clique
        wxGridCellCoordsArray cells = grid->GetSelectedCells();
        for (size_t i = 0; i < cells.GetCount(); ++i) {
            rowSet.insert(cells[i].GetRow());
            colSet.insert(cells[i].GetCol());
        }

        // Se nenhum bloco foi marcado mas há uma linha válida no cursor (grade editável), pega a linha atual inteira
        if (rowSet.empty() && grid->IsEditable()) {
            int curR = grid->GetGridCursorRow();
            if (curR >= 0 && curR < nRows) {
                rowSet.insert(curR);
                for (int c = 0; c < nCols; ++c) colSet.insert(c);
            }
        }

        outRows.assign(rowSet.begin(), rowSet.end());
        outCols.assign(colSet.begin(), colSet.end());
    }
};

} // namespace LineCalc
