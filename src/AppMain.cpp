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

#include <wx/app.h>
#include <wx/image.h>

namespace LineCalc {

/**
 * @brief Ponto de entrada da aplicação desktop nativa wxWidgets 3.2.
 */
class LineCalcApp : public wxApp {
public:
    bool OnInit() override {
        wxInitAllImageHandlers();

        auto* frame = new MainFrame(nullptr);
        if (argc > 1) {
            wxString argPath(argv[1]);
            auto utf8 = argPath.utf8_str();
            frame->loadProjectFromFile(std::string(utf8.data(), utf8.length()));
        }
        frame->Show(true);
        SetTopWindow(frame);
        return true;
    }
};

} // namespace LineCalc

wxIMPLEMENT_APP(LineCalc::LineCalcApp);
