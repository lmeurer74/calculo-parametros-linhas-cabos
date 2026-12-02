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
#include "GeometryViewerDialog.hpp"

#include "ConductorModel.hpp"
#include "GridClipboardHelper.hpp"
#include "LineGeometry.hpp"
#include "NumberFormat.hpp"

#include <wx/button.h>
#include <wx/dcbuffer.h>
#include <wx/display.h>
#include <wx/filedlg.h>
#include <wx/iconbndl.h>
#include <wx/msgdlg.h>
#include <wx/sizer.h>

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <set>
#include <sstream>

namespace LineCalc {

namespace {

wxString u8(const std::string& s) {
    return wxString::FromUTF8(s.c_str());
}

wxString fmtNum(double v, int prec = 2) {
    return u8(NumberFormat::formatDouble(v, prec, false));
}

wxString fmtCoordComma(double v) {
    return u8(NumberFormat::formatDouble(v, 2, false));
}

wxColour colorForCircuit(int circuitId) {
    static const wxColour palette[] = {
        wxColour(30, 96, 215),  // Circuito 1: Azul
        wxColour(215, 38, 38),  // Circuito 2: Vermelho
        wxColour(22, 152, 68),  // Circuito 3: Verde
        wxColour(230, 105, 12), // Circuito 4: Laranja
        wxColour(142, 55, 215), // Circuito 5: Roxo
        wxColour(0, 145, 155),  // Circuito 6: Turquesa
        wxColour(165, 82, 42),  // Circuito 7: Marrom
        wxColour(195, 35, 135)  // Circuito 8: Magenta
    };
    const int idx = std::max(0, circuitId - 1) % 8;
    return palette[idx];
}

wxColour colorForGroup(int circuitId, ConductorRole role) {
    if (!isPhaseRole(role)) {
        // Todos os cabos guarda / mensageiros / neutros na mesma cor grafite escura
        return wxColour(45, 52, 64);
    }
    return colorForCircuit(circuitId);
}

struct PlacedLabelBox {
    wxRect rect;
    wxPoint anchorPx;      // Ponto do condutor ao qual este rótulo pertence
    bool movedFar = false; // Se precisou ser deslocado para evitar sobreposição, desenha linha guia
    wxString titleLine;
    wxString coordLine;
    wxColour titleColor;
};

} // namespace

/**
 * @brief Painel gráfico 2D interativo:
 * - Bolinhas CHEIAS na altura da torre/poste, vala, caixa/eletroduto ou galeria;
 * - Bolinhas SEM PREENCHIMENTO (vazadas) indicando a altura no meio do vão (flecha);
 * - Rótulos de identificação SEMPRE FIXOS (ex: C1-A, C1-B, C1-C, GW1) sem sobreposição;
 * - Exibição opcional de coordenadas (X; Y) e escala de fonte ajustável pelo usuário.
 */
class GeometryCanvasPanel : public wxPanel {
public:
    GeometryCanvasPanel(wxWindow* parent, wxStaticText* cursorLabel)
        : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxFULL_REPAINT_ON_RESIZE | wxBORDER_SIMPLE),
          m_lblCursor(cursorLabel) {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        Bind(wxEVT_PAINT, &GeometryCanvasPanel::onPaint, this);
        Bind(wxEVT_MOUSEWHEEL, &GeometryCanvasPanel::onMouseWheel, this);
        Bind(wxEVT_LEFT_DOWN, &GeometryCanvasPanel::onLeftDown, this);
        Bind(wxEVT_LEFT_UP, &GeometryCanvasPanel::onLeftUp, this);
        Bind(wxEVT_MOTION, &GeometryCanvasPanel::onMouseMove, this);
    }

    void setData(const std::vector<VisualConductorGroup>& groups, const SystemInput& sys, bool resetZoom) {
        m_groups = groups;
        m_sys = sys;
        if (resetZoom) {
            fitToView();
        } else {
            Refresh();
        }
    }

    void setDisplayOptions(bool showMidSpanSag, bool showCoords, int fontSizePt) {
        m_showMidSpanSag = showMidSpanSag;
        m_showCoords = showCoords;
        m_fontSizePt = std::clamp(fontSizePt, 6, 24);
        Refresh();
    }

    void zoomBy(double factor) {
        m_scalePxPerM = std::clamp(m_scalePxPerM * factor, 4.0, 3000.0);
        Refresh();
    }

    void fitToView() {
        wxSize sz = GetClientSize();
        if (sz.GetWidth() < 80 || sz.GetHeight() < 80) {
            sz = wxSize(820, 440);
        }

        double minX = -2.0, maxX = 2.0;
        double minY = 0.0, maxY = 5.0; // Sempre inclui o nível do solo Y = 0

        if (!m_groups.empty()) {
            minX = m_groups[0].xCenter_m;
            maxX = m_groups[0].xCenter_m;
            minY = std::min(0.0, m_groups[0].yRef_m);
            maxY = std::max(0.0, m_groups[0].yRef_m);

            for (const auto& g : m_groups) {
                for (const auto& pt : g.subCoordsTower) {
                    minX = std::min(minX, pt.first);
                    maxX = std::max(maxX, pt.first);
                    minY = std::min(minY, pt.second);
                    maxY = std::max(maxY, pt.second);
                }
                if (m_showMidSpanSag && g.install == InstallationMethod::Overhead) {
                    minY = std::min(minY, g.yMidSpan_m);
                }
            }
        }

        double spanX = std::max(0.50, maxX - minX);
        double spanY = std::max(0.50, maxY - minY);

        minX -= 0.30 * spanX;
        maxX += 0.30 * spanX;
        minY -= 0.16 * spanY;
        maxY += 0.18 * spanY;

        const double padPx = 58.0;
        const double availW = std::max(120.0, sz.GetWidth() - 2.0 * padPx);
        const double availH = std::max(120.0, sz.GetHeight() - 2.0 * padPx);

        m_scalePxPerM = std::min(availW / (maxX - minX), availH / (maxY - minY));
        m_scalePxPerM = std::clamp(m_scalePxPerM, 4.0, 3000.0);

        m_centerWorldX = 0.5 * (minX + maxX);
        m_centerWorldY = 0.5 * (minY + maxY);
        Refresh();
    }

    bool exportToPng(const wxString& filePath) {
        wxSize sz = GetClientSize();
        if (sz.GetWidth() < 100 || sz.GetHeight() < 100) sz = wxSize(1024, 680);
        wxBitmap bmp(sz.GetWidth(), sz.GetHeight(), 24);
        wxMemoryDC memDc(bmp);
        renderScene(memDc, sz);
        memDc.SelectObject(wxNullBitmap);
        return bmp.SaveFile(filePath, wxBITMAP_TYPE_PNG);
    }

private:
    std::vector<VisualConductorGroup> m_groups;
    SystemInput m_sys;
    wxStaticText* m_lblCursor = nullptr;

    double m_scalePxPerM = 20.0;
    double m_centerWorldX = 0.0;
    double m_centerWorldY = 12.0;

    bool m_showMidSpanSag = false;
    bool m_showCoords = false;
    int m_fontSizePt = 9;

    bool m_dragging = false;
    wxPoint m_dragStartMouse;
    double m_dragStartWorldX = 0.0;
    double m_dragStartWorldY = 0.0;

    double worldToScreenX(double wx, const wxSize& sz) const {
        return 0.5 * sz.GetWidth() + (wx - m_centerWorldX) * m_scalePxPerM;
    }

    double worldToScreenY(double wy, const wxSize& sz) const {
        return 0.5 * sz.GetHeight() - (wy - m_centerWorldY) * m_scalePxPerM;
    }

    double screenToWorldX(int sx, const wxSize& sz) const {
        return m_centerWorldX + (sx - 0.5 * sz.GetWidth()) / m_scalePxPerM;
    }

    double screenToWorldY(int sy, const wxSize& sz) const {
        return m_centerWorldY - (sy - 0.5 * sz.GetHeight()) / m_scalePxPerM;
    }

    double chooseNiceGridStep() const {
        const double rawStep = 80.0 / m_scalePxPerM;
        const double pow10 = std::pow(10.0, std::floor(std::log10(rawStep)));
        const double norm = rawStep / pow10;
        if (norm < 1.5) return 1.0 * pow10;
        if (norm < 3.5) return 2.0 * pow10;
        if (norm < 7.5) return 5.0 * pow10;
        return 10.0 * pow10;
    }

    void drawFilledConductorSymbol(wxDC& dc, int sx, int sy, int rPx,
                                   CableFamily fam, ConductorRole role, const wxColour& col) {
        if (fam == CableFamily::InsulatedUnderground) {
            // Cabo isolado subterrâneo cheio: capa externa + anel de blindagem em cobre + isolação + veia cheia
            const int rCab = std::max(8, rPx);
            dc.SetPen(wxPen(wxColour(35, 38, 45), 2));
            dc.SetBrush(wxBrush(wxColour(65, 70, 78)));
            dc.DrawCircle(sx, sy, rCab);

            dc.SetPen(wxPen(wxColour(198, 108, 32), 2));
            dc.SetBrush(wxBrush(wxColour(240, 244, 250)));
            dc.DrawCircle(sx, sy, std::max(5, rCab - 2));

            dc.SetPen(wxPen(col, 1));
            dc.SetBrush(wxBrush(col));
            dc.DrawCircle(sx, sy, std::max(3, rCab / 2));
        } else if (fam == CableFamily::CoveredCompact && isPhaseRole(role)) {
            // Cabo protegido/semi-isolado cheio: anel escuro da cobertura XLPE + núcleo colorido cheio
            const int rCov = std::max(6, rPx);
            dc.SetPen(wxPen(wxColour(50, 55, 65), 2));
            dc.SetBrush(wxBrush(col));
            dc.DrawCircle(sx, sy, rCov);
        } else {
            // Condutor aéreo nu ou guarda cheio
            dc.SetPen(wxPen(col.ChangeLightness(70), 1));
            dc.SetBrush(wxBrush(col));
            dc.DrawCircle(sx, sy, rPx);
        }
    }

    void drawHollowMidSpanSymbol(wxDC& dc, int sx, int sy, int rPx, const wxColour& col) {
        // Bolinha SEM PREENCHIMENTO (vazada) indicando a altura no meio do vão (flecha)
        dc.SetPen(wxPen(col, 2));
        dc.SetBrush(*wxWHITE_BRUSH);
        dc.DrawCircle(sx, sy, std::max(5, rPx));
    }

    void renderScene(wxDC& dc, const wxSize& sz) {
        dc.SetBackground(*wxWHITE_BRUSH);
        dc.Clear();

        const int axisFontPt = std::max(7, m_fontSizePt - 1);
        const wxFont fontAxis(axisFontPt, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL);
        const wxFont fontLabelBold(m_fontSizePt, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD);
        const wxFont fontCoord(std::max(7, m_fontSizePt - 1), wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL);

        const double yGroundPx = worldToScreenY(0.0, sz);

        // Verifica se existem condutores abaixo do solo (Y < 0) para destacar o subsolo
        bool hasSubsurface = false;
        for (const auto& g : m_groups) {
            if (g.yRef_m < -1.0e-4) {
                hasSubsurface = true;
                break;
            }
        }

        if (hasSubsurface && yGroundPx < sz.GetHeight()) {
            int topSub = std::max(0, static_cast<int>(std::round(yGroundPx)));
            dc.SetPen(*wxTRANSPARENT_PEN);
            dc.SetBrush(wxBrush(wxColour(244, 239, 230)));
            dc.DrawRectangle(0, topSub, sz.GetWidth(), sz.GetHeight() - topSub);
        }

        // 1. Grade cartesiana leve e cotas dos eixos
        const double step = chooseNiceGridStep();
        const int decPlaces = (step < 0.09) ? 2 : ((step < 0.9) ? 1 : 0);

        const double leftW = screenToWorldX(0, sz);
        const double rightW = screenToWorldX(sz.GetWidth(), sz);
        const double bottomW = screenToWorldY(sz.GetHeight(), sz);
        const double topW = screenToWorldY(0, sz);

        dc.SetPen(wxPen(wxColour(235, 238, 243), 1));
        dc.SetFont(fontAxis);
        dc.SetTextForeground(wxColour(115, 122, 134));

        for (double gx = std::floor(leftW / step) * step; gx <= rightW; gx += step) {
            int sx = static_cast<int>(std::round(worldToScreenX(gx, sz)));
            if (!hasSubsurface && yGroundPx < sz.GetHeight()) {
                dc.DrawLine(sx, 0, sx, static_cast<int>(std::round(yGroundPx)));
            } else {
                dc.DrawLine(sx, 0, sx, sz.GetHeight());
            }
            int yTickText = (!hasSubsurface && yGroundPx > 30 && yGroundPx < sz.GetHeight() - 24)
                          ? (static_cast<int>(std::round(yGroundPx)) + 13)
                          : (sz.GetHeight() - 20);
            dc.DrawText(fmtNum(gx, decPlaces) + "m", sx - 10, yTickText);
        }

        for (double gy = std::floor(bottomW / step) * step; gy <= topW; gy += step) {
            if (!hasSubsurface && gy < -1.0e-5) continue;
            int sy = static_cast<int>(std::round(worldToScreenY(gy, sz)));
            dc.DrawLine(0, sy, sz.GetWidth(), sy);
            if (std::abs(gy) > 1.0e-5) {
                dc.DrawText(fmtNum(gy, decPlaces) + " m", 8, sy - 8);
            }
        }

        // Eixo vertical central da torre/vala (X = 0 m)
        int xZeroPx = static_cast<int>(std::round(worldToScreenX(0.0, sz)));
        int yBottomAxis = (!hasSubsurface && yGroundPx < sz.GetHeight())
                        ? static_cast<int>(std::round(yGroundPx))
                        : sz.GetHeight();
        dc.SetPen(wxPen(wxColour(160, 174, 192), 1, wxPENSTYLE_SHORT_DASH));
        dc.DrawLine(xZeroPx, 10, xZeroPx, yBottomAxis);

        // 2. Linha do Solo (Y = 0 m) com hachuras de engenharia
        if (yGroundPx >= -20.0 && yGroundPx <= sz.GetHeight() + 20.0) {
            int gy = static_cast<int>(std::round(yGroundPx));
            dc.SetPen(wxPen(wxColour(30, 41, 59), 2));
            dc.DrawLine(20, gy, sz.GetWidth() - 20, gy);
            dc.SetPen(wxPen(wxColour(71, 85, 105), 1));
            for (int hx = 28; hx < sz.GetWidth() - 24; hx += 12) {
                dc.DrawLine(hx, gy, hx - 7, gy + 9);
            }
            dc.SetFont(fontAxis);
            dc.SetTextForeground(wxColour(71, 85, 105));
            dc.DrawText(u8("Solo (Y = 0 m)"), 24, gy - 18);
        }

        // 3. Estruturas Subterrâneas (Galeria Subterrânea / Caixa de Passagem e Eletrodutos)
        std::vector<const VisualConductorGroup*> galleryGroups;
        for (const auto& g : m_groups) {
            if (g.install == InstallationMethod::UndergroundGallery) {
                galleryGroups.push_back(&g);
            } else if (g.install == InstallationMethod::BuriedConduit) {
                double rOutM = std::max(g.outerDiamMm * 0.6e-3, 0.5 * m_sys.conduitOuterDiamMm * 1.0e-3);
                int rDuctPx = static_cast<int>(std::round(std::max(10.0, rOutM * m_scalePxPerM)));
                int cx = static_cast<int>(std::round(worldToScreenX(g.xCenter_m, sz)));
                int cy = static_cast<int>(std::round(worldToScreenY(g.yRef_m, sz)));
                dc.SetPen(wxPen(wxColour(100, 110, 125), 2));
                dc.SetBrush(wxBrush(wxColour(250, 250, 252)));
                dc.DrawCircle(cx, cy, rDuctPx);
            }
        }

        if (!galleryGroups.empty()) {
            double minGx = galleryGroups[0]->xCenter_m, maxGx = galleryGroups[0]->xCenter_m;
            double minGy = galleryGroups[0]->yRef_m, maxGy = galleryGroups[0]->yRef_m;
            for (const auto* gp : galleryGroups) {
                minGx = std::min(minGx, gp->xCenter_m);
                maxGx = std::max(maxGx, gp->xCenter_m);
                minGy = std::min(minGy, gp->yRef_m);
                maxGy = std::max(maxGy, gp->yRef_m);
            }
            double padM = std::max(0.22, 0.35 * (maxGx - minGx + 0.35));
            int rx1 = static_cast<int>(std::round(worldToScreenX(minGx - padM, sz)));
            int rx2 = static_cast<int>(std::round(worldToScreenX(maxGx + padM, sz)));
            int ry1 = static_cast<int>(std::round(worldToScreenY(maxGy + padM, sz)));
            int ry2 = static_cast<int>(std::round(worldToScreenY(minGy - padM, sz)));

            dc.SetPen(wxPen(wxColour(95, 102, 112), 3));
            dc.SetBrush(wxBrush(wxColour(248, 250, 252)));
            dc.DrawRectangle(rx1, ry1, std::max(28, rx2 - rx1), std::max(28, ry2 - ry1));
            dc.SetFont(fontAxis);
            dc.SetTextForeground(wxColour(75, 85, 99));
            dc.DrawText(u8("Galeria / Caixa Subterrânea"), rx1 + 6, ry1 + 4);
        }

        // 4. Espaçador Losangular Polimérico (Rede Aérea Compacta na Torre)
        const VisualConductorGroup* messengerGrp = nullptr;
        std::vector<const VisualConductorGroup*> compactPhaseGrps;
        for (const auto& g : m_groups) {
            if (g.role == ConductorRole::Messenger && g.install == InstallationMethod::Overhead) {
                messengerGrp = &g;
            } else if (g.family == CableFamily::CoveredCompact && isPhaseRole(g.role) && g.install == InstallationMethod::Overhead) {
                compactPhaseGrps.push_back(&g);
            }
        }
        if (messengerGrp && compactPhaseGrps.size() >= 2) {
            dc.SetPen(wxPen(wxColour(148, 163, 184), 2, wxPENSTYLE_SHORT_DASH));
            int mx = static_cast<int>(std::round(worldToScreenX(messengerGrp->xCenter_m, sz)));
            int my = static_cast<int>(std::round(worldToScreenY(messengerGrp->yRef_m, sz)));
            for (const auto* ph : compactPhaseGrps) {
                int px = static_cast<int>(std::round(worldToScreenX(ph->xCenter_m, sz)));
                int py = static_cast<int>(std::round(worldToScreenY(ph->yRef_m, sz)));
                dc.DrawLine(mx, my, px, py);
            }
            for (size_t i = 0; i < compactPhaseGrps.size(); ++i) {
                for (size_t j = i + 1; j < compactPhaseGrps.size(); ++j) {
                    int x1 = static_cast<int>(std::round(worldToScreenX(compactPhaseGrps[i]->xCenter_m, sz)));
                    int y1 = static_cast<int>(std::round(worldToScreenY(compactPhaseGrps[i]->yRef_m, sz)));
                    int x2 = static_cast<int>(std::round(worldToScreenX(compactPhaseGrps[j]->xCenter_m, sz)));
                    int y2 = static_cast<int>(std::round(worldToScreenY(compactPhaseGrps[j]->yRef_m, sz)));
                    dc.DrawLine(x1, y1, x2, y2);
                }
            }
        }

        // 5. Desenho das Bolinhas Vazadas no Meio do Vão (Flecha) + Linhas Tracejadas Verticais
        std::vector<wxRect> obstacleCircles;
        if (m_showMidSpanSag) {
            for (const auto& g : m_groups) {
                if (g.install != InstallationMethod::Overhead || g.sag_m <= 0.005) continue;
                const wxColour baseCol = colorForGroup(g.circuitId, g.role);
                const wxColour lightLineCol = baseCol.ChangeLightness(155);

                const int cxTower = static_cast<int>(std::round(worldToScreenX(g.xCenter_m, sz)));
                const int cyTower = static_cast<int>(std::round(worldToScreenY(g.yRef_m, sz)));
                const int cyMid   = static_cast<int>(std::round(worldToScreenY(g.yMidSpan_m, sz)));

                dc.SetPen(wxPen(lightLineCol, 1, wxPENSTYLE_SHORT_DASH));
                dc.DrawLine(cxTower, cyTower, cxTower, cyMid);

                const double physRadPx = 0.5 * (g.outerDiamMm * 1.0e-3) * m_scalePxPerM;
                const int rPx = static_cast<int>(std::clamp(physRadPx, 5.0, 18.0));

                for (const auto& ptMid : g.subCoordsMidSpan) {
                    int sx = static_cast<int>(std::round(worldToScreenX(ptMid.first, sz)));
                    int sy = static_cast<int>(std::round(worldToScreenY(ptMid.second, sz)));
                    drawHollowMidSpanSymbol(dc, sx, sy, rPx, baseCol);
                    obstacleCircles.emplace_back(sx - rPx - 2, sy - rPx - 2, 2 * rPx + 4, 2 * rPx + 4);
                }

                // Se coordenadas estiverem ativadas, mostra a altura no meio do vão ao lado da bolinha vazada
                if (m_showCoords) {
                    dc.SetFont(fontCoord);
                    dc.SetTextForeground(wxColour(90, 98, 110));
                    wxString sagText = u8("Ymeio=") + fmtCoordComma(g.yMidSpan_m) + "m";
                    dc.DrawText(sagText, cxTower + rPx + 6, cyMid - 7);
                }
            }
        }

        // 6. Desenho das Bolinhas CHEIAS (Posição na Torre/Poste, Vala, Caixa ou Galeria)
        std::vector<PlacedLabelBox> labels;
        labels.reserve(m_groups.size());

        for (const auto& g : m_groups) {
            const wxColour col = colorForGroup(g.circuitId, g.role);
            const double physRadPx = 0.5 * (g.outerDiamMm * 1.0e-3) * m_scalePxPerM;
            const int rPx = static_cast<int>(std::clamp(physRadPx, 5.0, 20.0));

            int minSubSx = 999999, maxSubSx = -999999;
            int avgSubSy = static_cast<int>(std::round(worldToScreenY(g.yRef_m, sz)));

            // Se for feixe expandido (N > 1), conecta os subcondutores com traço sutil de espaçador
            if (g.subCoordsTower.size() > 1) {
                dc.SetPen(wxPen(col.ChangeLightness(145), 1, wxPENSTYLE_DOT));
                for (size_t k = 0; k < g.subCoordsTower.size(); ++k) {
                    size_t nextK = (k + 1) % g.subCoordsTower.size();
                    int x1 = static_cast<int>(std::round(worldToScreenX(g.subCoordsTower[k].first, sz)));
                    int y1 = static_cast<int>(std::round(worldToScreenY(g.subCoordsTower[k].second, sz)));
                    int x2 = static_cast<int>(std::round(worldToScreenX(g.subCoordsTower[nextK].first, sz)));
                    int y2 = static_cast<int>(std::round(worldToScreenY(g.subCoordsTower[nextK].second, sz)));
                    dc.DrawLine(x1, y1, x2, y2);
                }
            }

            for (const auto& pt : g.subCoordsTower) {
                int sx = static_cast<int>(std::round(worldToScreenX(pt.first, sz)));
                int sy = static_cast<int>(std::round(worldToScreenY(pt.second, sz)));
                minSubSx = std::min(minSubSx, sx);
                maxSubSx = std::max(maxSubSx, sx);
                drawFilledConductorSymbol(dc, sx, sy, rPx, g.family, g.role, col);
                obstacleCircles.emplace_back(sx - rPx - 3, sy - rPx - 3, 2 * rPx + 6, 2 * rPx + 6);
            }

            // Prepara o bloco de rótulo FIXO do grupo (1 por linha da grade, nunca repetido por subcondutor)
            PlacedLabelBox lb;
            lb.titleLine = u8(g.fixedLabel);
            lb.titleColor = col;
            if (m_showCoords) {
                lb.coordLine = "(" + fmtCoordComma(g.xCenter_m) + "; " + fmtCoordComma(g.yRef_m) + ")";
            }

            dc.SetFont(fontLabelBold);
            wxSize szTitle = dc.GetTextExtent(lb.titleLine);
            wxSize szCoord(0, 0);
            if (!lb.coordLine.IsEmpty()) {
                dc.SetFont(fontCoord);
                szCoord = dc.GetTextExtent(lb.coordLine);
            }

            const int boxW = std::max(szTitle.GetWidth(), szCoord.GetWidth()) + 4;
            const int boxH = szTitle.GetHeight() + (lb.coordLine.IsEmpty() ? 0 : (szCoord.GetHeight() + 1));

            // Posicionamento inicial elegante (estilo Imagens 3 e 4):
            // - Cabos guarda/mensageiro no topo -> acima da bolinha
            // - Fases à esquerda (X < -0.05) -> à esquerda do feixe
            // - Fases no centro ou à direita -> à direita do feixe
            int prefX = maxSubSx + rPx + 7;
            int prefY = avgSubSy - boxH / 2;
            lb.anchorPx = wxPoint((minSubSx + maxSubSx) / 2, avgSubSy);

            if (!isPhaseRole(g.role) && g.install == InstallationMethod::Overhead) {
                prefX = (minSubSx + maxSubSx) / 2 - boxW / 2;
                prefY = avgSubSy - rPx - boxH - 6;
                lb.anchorPx = wxPoint((minSubSx + maxSubSx) / 2, avgSubSy - rPx);
            } else if (g.xCenter_m < -0.05) {
                prefX = minSubSx - rPx - boxW - 7;
                lb.anchorPx = wxPoint(minSubSx - rPx, avgSubSy);
            } else {
                prefX = maxSubSx + rPx + 7;
                lb.anchorPx = wxPoint(maxSubSx + rPx, avgSubSy);
            }

            lb.rect = wxRect(prefX, prefY, boxW, boxH);
            labels.push_back(lb);
        }

        // 7. Algoritmo Automático Anti-Sobreposição de Rótulos (garante separação mesmo sem zoom!)
        for (size_t i = 0; i < labels.size(); ++i) {
            const wxPoint origPos = labels[i].rect.GetPosition();
            auto hasConflict = [&](const wxRect& candidate) {
                if (candidate.GetLeft() < 4 || candidate.GetTop() < 4 ||
                    candidate.GetRight() > sz.GetWidth() - 4 || candidate.GetBottom() > sz.GetHeight() - 4) {
                    return true;
                }
                for (size_t j = 0; j < i; ++j) {
                    wxRect padded = labels[j].rect;
                    padded.Inflate(3, 2);
                    if (candidate.Intersects(padded)) return true;
                }
                for (const auto& obs : obstacleCircles) {
                    if (candidate.Intersects(obs)) return true;
                }
                return false;
            };

            if (hasConflict(labels[i].rect)) {
                // Busca em espiral vertical/horizontal a posição livre mais próxima do condutor
                bool placed = false;
                for (int radiusStep = 1; radiusStep <= 16 && !placed; ++radiusStep) {
                    const int dyStep = radiusStep * (labels[i].rect.GetHeight() / 2 + 6);
                    const int dxStep = radiusStep * 18;
                    const wxPoint offsets[] = {
                        {0, -dyStep}, {0, +dyStep},
                        {+dxStep, -dyStep}, {-dxStep, -dyStep},
                        {+dxStep, +dyStep}, {-dxStep, +dyStep},
                        {+dxStep * 2, 0}, {-dxStep * 2, 0}
                    };
                    for (const auto& off : offsets) {
                        wxRect cand(origPos.x + off.x, origPos.y + off.y,
                                    labels[i].rect.GetWidth(), labels[i].rect.GetHeight());
                        if (!hasConflict(cand)) {
                            labels[i].rect = cand;
                            placed = true;
                            break;
                        }
                    }
                }
                double movedDist = std::hypot(labels[i].rect.x - origPos.x, labels[i].rect.y - origPos.y);
                labels[i].movedFar = (movedDist > 22.0);
            }
        }

        // Renderiza os rótulos e eventuais linhas de chamada sutis
        for (const auto& lb : labels) {
            if (lb.movedFar) {
                wxPoint boxCenter(lb.rect.x + lb.rect.width / 2, lb.rect.y + lb.rect.height / 2);
                dc.SetPen(wxPen(wxColour(175, 182, 195), 1, wxPENSTYLE_DOT));
                dc.DrawLine(lb.anchorPx, boxCenter);
            }
            dc.SetFont(fontLabelBold);
            dc.SetTextForeground(lb.titleColor);
            dc.DrawText(lb.titleLine, lb.rect.x + 2, lb.rect.y);

            if (!lb.coordLine.IsEmpty()) {
                wxSize szT = dc.GetTextExtent(lb.titleLine);
                dc.SetFont(fontCoord);
                dc.SetTextForeground(wxColour(71, 85, 105));
                dc.DrawText(lb.coordLine, lb.rect.x + 2, lb.rect.y + szT.GetHeight() + 1);
            }
        }

        // 8. Legenda dinâmica por Circuito no canto superior direito
        std::set<int> presentCircuits;
        bool hasGuardOrMessenger = false;
        bool hasMultilayerCable = false;
        for (const auto& g : m_groups) {
            if (isPhaseRole(g.role)) {
                presentCircuits.insert(std::max(1, g.circuitId));
            } else {
                hasGuardOrMessenger = true;
            }
            if (g.family != CableFamily::BareOverhead) {
                hasMultilayerCable = true;
            }
        }

        int numLegendRows = static_cast<int>(presentCircuits.size())
                          + (hasGuardOrMessenger ? 1 : 0)
                          + (m_showMidSpanSag ? 1 : 0)
                          + (hasMultilayerCable ? 1 : 0);
        const int legW = 242;
        const int legH = 30 + std::max(1, numLegendRows) * 20;
        const int lx = sz.GetWidth() - legW - 12;
        const int ly = 12;
        if (lx > 160) {
            dc.SetPen(wxPen(wxColour(203, 213, 225), 1));
            dc.SetBrush(wxBrush(wxColour(248, 250, 252)));
            dc.DrawRoundedRectangle(lx, ly, legW, legH, 5);

            dc.SetFont(wxFont(8, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
            dc.SetTextForeground(wxColour(30, 41, 59));
            dc.DrawText(u8("Legenda"), lx + 10, ly + 7);

            dc.SetFont(wxFont(8, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL));
            int curY = ly + 30;

            for (int cid : presentCircuits) {
                wxColour cCol = colorForCircuit(cid);
                dc.SetPen(wxPen(cCol.ChangeLightness(75), 1));
                dc.SetBrush(wxBrush(cCol));
                dc.DrawCircle(lx + 16, curY, 5);
                dc.DrawText(wxString::Format(u8("Circuito %d (Fases A, B, C)"), cid), lx + 28, curY - 7);
                curY += 20;
            }

            if (hasGuardOrMessenger) {
                wxColour gCol(45, 52, 64);
                dc.SetPen(wxPen(gCol, 1));
                dc.SetBrush(wxBrush(gCol));
                dc.DrawCircle(lx + 16, curY, 5);
                dc.DrawText(u8("Cabo Guarda / Mensageiro / Neutro"), lx + 28, curY - 7);
                curY += 20;
            }

            if (m_showMidSpanSag) {
                wxColour sCol = presentCircuits.empty() ? wxColour(30, 96, 215) : colorForCircuit(*presentCircuits.begin());
                dc.SetPen(wxPen(sCol, 2));
                dc.SetBrush(*wxWHITE_BRUSH);
                dc.DrawCircle(lx + 16, curY, 5);
                dc.DrawText(u8("Altura no Meio do Vão (Flecha)"), lx + 28, curY - 7);
                curY += 20;
            }

            if (hasMultilayerCable) {
                dc.SetPen(wxPen(wxColour(198, 108, 32), 2));
                dc.SetBrush(wxBrush(wxColour(240, 244, 250)));
                dc.DrawCircle(lx + 16, curY, 5);
                dc.DrawText(u8("Cabo Protegido / Isolado Blindado"), lx + 28, curY - 7);
                curY += 20;
            }
        }
    }

    void onPaint(wxPaintEvent& /*event*/) {
        wxAutoBufferedPaintDC dc(this);
        renderScene(dc, GetClientSize());
    }

    void onMouseWheel(wxMouseEvent& event) {
        if (event.GetWheelRotation() > 0) zoomBy(1.20);
        else if (event.GetWheelRotation() < 0) zoomBy(1.0 / 1.20);
    }

    void onLeftDown(wxMouseEvent& event) {
        m_dragging = true;
        m_dragStartMouse = event.GetPosition();
        m_dragStartWorldX = m_centerWorldX;
        m_dragStartWorldY = m_centerWorldY;
        CaptureMouse();
    }

    void onLeftUp(wxMouseEvent& /*event*/) {
        if (m_dragging) {
            m_dragging = false;
            if (HasCapture()) ReleaseMouse();
        }
    }

    void onMouseMove(wxMouseEvent& event) {
        wxSize sz = GetClientSize();
        const double wx = screenToWorldX(event.GetX(), sz);
        const double wy = screenToWorldY(event.GetY(), sz);

        if (m_lblCursor) {
            wxString region = (wy >= 0.0) ? u8("Acima do Solo") : u8("Subsolo");
            m_lblCursor->SetLabel(wxString::Format("Cursor: X = %.2f m | Y = %.2f m (%s)", wx, wy, region));
        }

        if (m_dragging && event.Dragging() && event.LeftIsDown()) {
            int dxPx = event.GetX() - m_dragStartMouse.x;
            int dyPx = event.GetY() - m_dragStartMouse.y;
            m_centerWorldX = m_dragStartWorldX - dxPx / m_scalePxPerM;
            m_centerWorldY = m_dragStartWorldY + dyPx / m_scalePxPerM;
            Refresh();
        }
    }
};

// =============================================================================
// Implementação de GeometryViewerDialog
// =============================================================================

GeometryViewerDialog::GeometryViewerDialog(wxWindow* parent, const SystemInput& sysInput)
    : wxDialog(parent, wxID_ANY,
               u8("Visualização da Geometria Transversal (Torre, Rede Compacta, Vala e Galeria)"),
               wxDefaultPosition, wxSize(960, 610),
               wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER | wxMAXIMIZE_BOX),
      m_sysInput(sysInput) {

    int dispIdx = wxDisplay::GetFromWindow(parent ? parent : this);
    wxRect clientArea = wxDisplay(dispIdx != wxNOT_FOUND ? dispIdx : 0).GetClientArea();
    int targetW = std::min(960, static_cast<int>(clientArea.GetWidth() * 0.90));
    int targetH = std::min(610, static_cast<int>(clientArea.GetHeight() * 0.88));
    SetSize(wxSize(targetW, targetH));
    SetMinSize(wxSize(760, 480));

#ifdef __WINDOWS__
    wxIconBundle icons("AAAA_APP_ICON", static_cast<WXHINSTANCE>(nullptr));
    if (!icons.IsEmpty()) {
        SetIcons(icons);
    }
#endif

    auto* rootSizer = new wxBoxSizer(wxVERTICAL);

    // Barra superior de opções idêntica à solicitada + controle de escala de fonte e zoom
    auto* toolSizer = new wxBoxSizer(wxHORIZONTAL);
    m_chkShowMidSpanSag = new wxCheckBox(this, wxID_ANY, u8("Mostrar posição no meio do vão (flecha)"));
    m_chkShowMidSpanSag->SetValue(false); // Inicia limpo mostrando as bolinhas cheias na torre/galeria

    m_chkExpandBundles = new wxCheckBox(this, wxID_ANY, u8("Expandir subcondutores"));
    m_chkExpandBundles->SetValue(true);

    m_chkShowCoords = new wxCheckBox(this, wxID_ANY, u8("Exibir coordenadas (X, Y) [m]"));
    m_chkShowCoords->SetValue(false); // Rótulos C1-A / GW ficam sempre fixos; este liga/desliga as cotas!

    auto* lblFont = new wxStaticText(this, wxID_ANY, u8("Fonte:"));
    m_spinFontSize = new wxSpinCtrl(this, wxID_ANY, "9", wxDefaultPosition, wxSize(58, -1),
                                    wxSP_ARROW_KEYS, 6, 22, 9);
    m_spinFontSize->SetToolTip(u8("Altera a escala de altura da fonte (6 a 22 pt) na tela e ao salvar em imagem PNG."));

    auto* btnZoomIn  = new wxButton(this, wxID_ANY, u8("Zoom +"), wxDefaultPosition, wxSize(66, -1));
    auto* btnZoomOut = new wxButton(this, wxID_ANY, u8("Zoom -"), wxDefaultPosition, wxSize(66, -1));
    auto* btnZoomFit = new wxButton(this, wxID_ANY, u8("Ajustar"));
    auto* btnSavePng = new wxButton(this, wxID_ANY, u8("Salvar PNG..."));

    toolSizer->Add(m_chkShowMidSpanSag, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 10);
    toolSizer->Add(m_chkExpandBundles, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 10);
    toolSizer->Add(m_chkShowCoords, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 10);
    toolSizer->Add(lblFont, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 3);
    toolSizer->Add(m_spinFontSize, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);
    toolSizer->AddStretchSpacer(1);
    toolSizer->Add(btnZoomIn, 0, wxRIGHT, 3);
    toolSizer->Add(btnZoomOut, 0, wxRIGHT, 3);
    toolSizer->Add(btnZoomFit, 0, wxRIGHT, 6);
    toolSizer->Add(btnSavePng, 0);
    rootSizer->Add(toolSizer, 0, wxEXPAND | wxALL, 6);

    auto* notebook = new wxNotebook(this, wxID_ANY);

    // Aba 1: Gráfico 2D
    auto* pagePlot = new wxPanel(notebook, wxID_ANY);
    auto* plotSizer = new wxBoxSizer(wxVERTICAL);
    m_lblCursorCoords = new wxStaticText(pagePlot, wxID_ANY,
        u8("Use a roda do mouse para Zoom e arraste para mover. Rótulos fixos seguem Circuito + Fase/Guarda da grade."));
    m_canvas = new GeometryCanvasPanel(pagePlot, m_lblCursorCoords);
    plotSizer->Add(m_canvas, 1, wxEXPAND | wxALL, 4);
    plotSizer->Add(m_lblCursorCoords, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 4);
    pagePlot->SetSizer(plotSizer);
    notebook->AddPage(pagePlot, u8("1. Seção Transversal (Torre / Compacta / Subterrâneo)"));

    // Aba 2: Coordenadas Expandidas e Matriz de Distâncias
    auto* pageTables = new wxPanel(notebook, wxID_ANY);
    auto* tabSizer = new wxBoxSizer(wxVERTICAL);

    auto* lblT1 = new wxStaticText(pageTables, wxID_ANY,
        u8("Condutores Físicos Expandidos (Cota na Torre/Solo, Meio do Vão e Altura Média Equivalente h_média):"));
    m_gridCoords = new wxGrid(pageTables, wxID_ANY);
    m_gridCoords->CreateGrid(0, 9);
    m_gridCoords->EnableEditing(false);

    auto* lblT2 = new wxStaticText(pageTables, wxID_ANY,
        u8("Matriz Simétrica de Distâncias Diretas entre Condutores d_ij [m]:"));
    m_gridDistances = new wxGrid(pageTables, wxID_ANY);
    m_gridDistances->CreateGrid(0, 0);
    m_gridDistances->EnableEditing(false);

    GridClipboardHelper::attach(m_gridCoords, false);
    GridClipboardHelper::attach(m_gridDistances, true);

    tabSizer->Add(lblT1, 0, wxALL, 4);
    tabSizer->Add(m_gridCoords, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 4);
    tabSizer->Add(lblT2, 0, wxALL, 4);
    tabSizer->Add(m_gridDistances, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 4);
    pageTables->SetSizer(tabSizer);
    notebook->AddPage(pageTables, u8("2. Coordenadas Expandidas e Matriz d_ij [m]"));

    rootSizer->Add(notebook, 1, wxEXPAND | wxLEFT | wxRIGHT, 6);

    auto* footerSizer = new wxBoxSizer(wxHORIZONTAL);
    footerSizer->AddStretchSpacer(1);
    auto* btnClose = new wxButton(this, wxID_OK, u8("Fechar"));
    footerSizer->Add(btnClose, 0);
    rootSizer->Add(footerSizer, 0, wxEXPAND | wxALL, 6);

    SetSizer(rootSizer);
    Centre(wxBOTH);

    rebuildVisualData();
    populateTables();
    m_canvas->setDisplayOptions(m_chkShowMidSpanSag->GetValue(),
                                m_chkShowCoords->GetValue(),
                                m_spinFontSize->GetValue());
    m_canvas->setData(m_visualGroups, m_sysInput, true);

    m_chkShowMidSpanSag->Bind(wxEVT_CHECKBOX, &GeometryViewerDialog::onOptionToggled, this);
    m_chkExpandBundles->Bind(wxEVT_CHECKBOX, &GeometryViewerDialog::onOptionToggled, this);
    m_chkShowCoords->Bind(wxEVT_CHECKBOX, &GeometryViewerDialog::onOptionToggled, this);
    m_spinFontSize->Bind(wxEVT_SPINCTRL, &GeometryViewerDialog::onFontSizeChanged, this);
    btnZoomIn->Bind(wxEVT_BUTTON, &GeometryViewerDialog::onZoomIn, this);
    btnZoomOut->Bind(wxEVT_BUTTON, &GeometryViewerDialog::onZoomOut, this);
    btnZoomFit->Bind(wxEVT_BUTTON, &GeometryViewerDialog::onZoomFit, this);
    btnSavePng->Bind(wxEVT_BUTTON, &GeometryViewerDialog::onSavePng, this);
}

void GeometryViewerDialog::rebuildVisualData() {
    m_visualConds.clear();
    m_visualGroups.clear();

    const bool expandBundles = m_chkExpandBundles ? m_chkExpandBundles->GetValue() : true;

    // Conta quantos guardas/mensageiros/neutros existem para numerar apenas quando houver mais de 1
    int totalGw = 0, totalMens = 0, totalNeut = 0;
    for (const auto& r : m_sysInput.rows) {
        if (r.role == ConductorRole::ShieldWire) ++totalGw;
        else if (r.role == ConductorRole::Messenger) ++totalMens;
        else if (r.role == ConductorRole::Neutral) ++totalNeut;
    }

    int gwIdx = 1, mensIdx = 1, neutIdx = 1;

    for (size_t i = 0; i < m_sysInput.rows.size(); ++i) {
        ConductorRowInput row = m_sysInput.rows[i];
        bool gAuto = false, sAuto = false;
        std::vector<std::string> dummyNotes;
        ConductorModel::resolveMissingParameters(row.cable, gAuto, sAuto, dummyNotes);

        InstallationMethod effInst = LineGeometry::resolveInstallation(row.installation, row.y_m);
        double sagM = 0.0, effYm = 0.0;
        LineGeometry::computeSagAndEffectiveY(row, effInst, m_sysInput, sagM, effYm);

        const double yRef = (effInst == InstallationMethod::Overhead) ? std::max(0.5, std::abs(row.y_m)) : effYm;
        const double yMid = (effInst == InstallationMethod::Overhead) ? (yRef - sagM) : effYm;

        // Nomenclatura fixa de acordo com o que consta na Grade (Circuito + Fase/Guarda)
        std::string fixedLbl;
        if (row.role == ConductorRole::PhaseA) fixedLbl = "C" + std::to_string(row.circuitId) + "-A";
        else if (row.role == ConductorRole::PhaseB) fixedLbl = "C" + std::to_string(row.circuitId) + "-B";
        else if (row.role == ConductorRole::PhaseC) fixedLbl = "C" + std::to_string(row.circuitId) + "-C";
        else if (row.role == ConductorRole::ShieldWire) {
            fixedLbl = (totalGw > 1) ? ("GW" + std::to_string(gwIdx++)) : "GW1";
        } else if (row.role == ConductorRole::Messenger) {
            fixedLbl = (totalMens > 1) ? ("Mens" + std::to_string(mensIdx++)) : "Mensageiro";
        } else {
            fixedLbl = (totalNeut > 1) ? ("Neutro" + std::to_string(neutIdx++)) : "Neutro";
        }

        VisualConductorGroup grp;
        grp.fixedLabel = fixedLbl;
        grp.circuitId = row.circuitId;
        grp.role = row.role;
        grp.family = row.cable.family;
        grp.install = effInst;
        grp.xCenter_m = row.x_m;
        grp.yRef_m = yRef;
        grp.yMidSpan_m = yMid;
        grp.yAvg_m = effYm;
        grp.sag_m = sagM;
        grp.outerDiamMm = row.cable.overallDiameterMm;

        if (!expandBundles || row.numSubconductors <= 1) {
            grp.subCoordsTower = {{row.x_m, yRef}};
            grp.subCoordsMidSpan = {{row.x_m, yMid}};

            ExpandedVisualConductor vc;
            vc.id = fixedLbl;
            vc.circuitId = row.circuitId;
            vc.role = row.role;
            vc.family = row.cable.family;
            vc.install = effInst;
            vc.shieldType = row.cable.shieldType;
            vc.x_m = row.x_m;
            vc.yRef_m = yRef;
            vc.yMidSpan_m = yMid;
            vc.yAvg_m = effYm;
            vc.sag_m = sagM;
            vc.condDiamMm = row.cable.conductorDiameterMm;
            vc.outerDiamMm = row.cable.overallDiameterMm;
            vc.gmrMm = row.cable.gmrMm;
            m_visualConds.push_back(vc);
        } else {
            grp.subCoordsTower = LineGeometry::expandBundleSubconductors(row.x_m, yRef, row);
            grp.subCoordsMidSpan = LineGeometry::expandBundleSubconductors(row.x_m, yMid, row);
            auto subAvg = LineGeometry::expandBundleSubconductors(row.x_m, effYm, row);

            for (size_t k = 0; k < grp.subCoordsTower.size(); ++k) {
                ExpandedVisualConductor vc;
                vc.id = fixedLbl + "_s" + std::to_string(k + 1);
                vc.circuitId = row.circuitId;
                vc.role = row.role;
                vc.family = row.cable.family;
                vc.install = effInst;
                vc.shieldType = row.cable.shieldType;
                vc.x_m = subAvg[k].first;
                vc.yRef_m = grp.subCoordsTower[k].second;
                vc.yMidSpan_m = grp.subCoordsMidSpan[k].second;
                vc.yAvg_m = subAvg[k].second;
                vc.sag_m = sagM;
                vc.condDiamMm = row.cable.conductorDiameterMm;
                vc.outerDiamMm = row.cable.overallDiameterMm;
                vc.gmrMm = row.cable.gmrMm;
                m_visualConds.push_back(vc);
            }
        }
        m_visualGroups.push_back(std::move(grp));
    }
}

void GeometryViewerDialog::populateTables() {
    m_gridCoords->Freeze();
    if (m_gridCoords->GetNumberRows() > 0) {
        m_gridCoords->DeleteRows(0, m_gridCoords->GetNumberRows());
    }
    const wxString headers[9] = {
        u8("ID"), u8("Circuito"), u8("Família"), u8("Instalação"),
        u8("X [m]"), u8("Y_torre/Solo [m]"), u8("Y_meio [m]"),
        u8("h_média / Prof [m]"), u8("D_ext / GMR [mm]")
    };
    const int widths[9] = {80, 65, 165, 145, 78, 115, 90, 120, 125};
    for (int c = 0; c < 9; ++c) {
        m_gridCoords->SetColLabelValue(c, headers[c]);
        m_gridCoords->SetColSize(c, widths[c]);
    }

    if (!m_visualConds.empty()) {
        m_gridCoords->AppendRows(static_cast<int>(m_visualConds.size()));
    }
    for (size_t i = 0; i < m_visualConds.size(); ++i) {
        const auto& vc = m_visualConds[i];
        int r = static_cast<int>(i);
        m_gridCoords->SetCellValue(r, 0, u8(vc.id));
        m_gridCoords->SetCellValue(r, 1, vc.circuitId > 0 ? wxString::Format("%d", vc.circuitId) : u8("-"));
        m_gridCoords->SetCellValue(r, 2, u8(familyToLabelPtBr(vc.family)));
        m_gridCoords->SetCellValue(r, 3, u8(installationToLabelPtBr(vc.install)));
        m_gridCoords->SetCellValue(r, 4, fmtNum(vc.x_m, 3));
        m_gridCoords->SetCellValue(r, 5, fmtNum(vc.yRef_m, 3));
        m_gridCoords->SetCellValue(r, 6, fmtNum(vc.yMidSpan_m, 3));
        m_gridCoords->SetCellValue(r, 7, fmtNum(vc.yAvg_m, 3));
        m_gridCoords->SetCellValue(r, 8, fmtNum(vc.outerDiamMm, 2) + " / " + fmtNum(vc.gmrMm, 2));
    }
    m_gridCoords->Thaw();

    m_gridDistances->Freeze();
    if (m_gridDistances->GetNumberRows() > 0) m_gridDistances->DeleteRows(0, m_gridDistances->GetNumberRows());
    if (m_gridDistances->GetNumberCols() > 0) m_gridDistances->DeleteCols(0, m_gridDistances->GetNumberCols());

    const int N = static_cast<int>(m_visualConds.size());
    if (N > 0) {
        m_gridDistances->AppendCols(N);
        m_gridDistances->AppendRows(N);
        m_gridDistances->SetRowLabelSize(72);
        for (int i = 0; i < N; ++i) {
            m_gridDistances->SetColLabelValue(i, u8(m_visualConds[static_cast<size_t>(i)].id));
            m_gridDistances->SetRowLabelValue(i, u8(m_visualConds[static_cast<size_t>(i)].id));
            m_gridDistances->SetColSize(i, 78);
            for (int j = 0; j < N; ++j) {
                double dx = m_visualConds[static_cast<size_t>(i)].x_m - m_visualConds[static_cast<size_t>(j)].x_m;
                double dy = m_visualConds[static_cast<size_t>(i)].yAvg_m - m_visualConds[static_cast<size_t>(j)].yAvg_m;
                double dij = (i == j) ? 0.0 : std::hypot(dx, dy);
                m_gridDistances->SetCellValue(i, j, fmtNum(dij, 4));
                m_gridDistances->SetCellAlignment(i, j, wxALIGN_RIGHT, wxALIGN_CENTER);
            }
        }
    }
    m_gridDistances->Thaw();
}

void GeometryViewerDialog::onOptionToggled(wxCommandEvent& /*event*/) {
    rebuildVisualData();
    populateTables();
    m_canvas->setDisplayOptions(m_chkShowMidSpanSag->GetValue(),
                                m_chkShowCoords->GetValue(),
                                m_spinFontSize->GetValue());
    m_canvas->setData(m_visualGroups, m_sysInput, false);
}

void GeometryViewerDialog::onFontSizeChanged(wxSpinEvent& /*event*/) {
    m_canvas->setDisplayOptions(m_chkShowMidSpanSag->GetValue(),
                                m_chkShowCoords->GetValue(),
                                m_spinFontSize->GetValue());
}

void GeometryViewerDialog::onZoomIn(wxCommandEvent& /*event*/) {
    m_canvas->zoomBy(1.25);
}

void GeometryViewerDialog::onZoomOut(wxCommandEvent& /*event*/) {
    m_canvas->zoomBy(0.80);
}

void GeometryViewerDialog::onZoomFit(wxCommandEvent& /*event*/) {
    m_canvas->fitToView();
}

void GeometryViewerDialog::onSavePng(wxCommandEvent& /*event*/) {
    wxFileDialog saveDlg(this, u8("Salvar Diagrama da Geometria em PNG"),
                         "", u8("Geometria_Condutores.png"),
                         u8("Imagem PNG (*.png)|*.png"), wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
    if (saveDlg.ShowModal() != wxID_OK) return;

    if (m_canvas->exportToPng(saveDlg.GetPath())) {
        wxMessageBox(u8("Diagrama geométrico exportado com sucesso!"),
                     u8("Imagem Salva"), wxOK | wxICON_INFORMATION, this);
    } else {
        wxMessageBox(u8("Falha ao salvar a imagem PNG."),
                     u8("Erro"), wxOK | wxICON_ERROR, this);
    }
}

} // namespace LineCalc
