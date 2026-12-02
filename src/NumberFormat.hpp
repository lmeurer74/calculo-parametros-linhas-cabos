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

#include <clocale>
#include <iomanip>
#include <sstream>
#include <string>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <windows.h>
#endif

namespace LineCalc {

enum class DecimalSeparatorMode {
    SystemDefault = 0, // Usa a configuração regional do Sistema Operacional (',' no Windows pt-BR)
    CommaPtBr     = 1, // Força vírgula decimal ',' (Padrão Brasil / ABNT)
    DotIntl       = 2  // Força ponto decimal '.' (Padrão Internacional / ATP / Python)
};

/**
 * @brief Gerenciador global leve de formatação numérica para exibição na interface e nos relatórios.
 * Nota: Arquivos de dados em disco (.csv e .seproj) utilizam sempre ponto invariante para portabilidade,
 * enquanto a leitura de entrada (parseDoubleSafe) aceita tanto ',' quanto '.' indistintamente.
 */
class NumberFormat {
public:
    static void setMode(DecimalSeparatorMode mode) noexcept {
        modeRef() = mode;
    }

    static DecimalSeparatorMode getMode() noexcept {
        return modeRef();
    }

    static char detectOsDecimalSeparator() noexcept {
#ifdef _WIN32
        wchar_t buf[8] = {0};
        if (GetLocaleInfoW(LOCALE_USER_DEFAULT, LOCALE_SDECIMAL, buf, 8) > 0) {
            if (buf[0] == L',') return ',';
            if (buf[0] == L'.') return '.';
        }
        return ',';
#else
        const std::lconv* lc = std::localeconv();
        if (lc && lc->decimal_point && lc->decimal_point[0] == ',') {
            return ',';
        }
        return '.';
#endif
    }

    static char getDecimalChar() noexcept {
        const DecimalSeparatorMode m = modeRef();
        if (m == DecimalSeparatorMode::CommaPtBr) return ',';
        if (m == DecimalSeparatorMode::DotIntl) return '.';
        return detectOsDecimalSeparator();
    }

    static std::string formatDouble(double val, int precision = 4, bool trimTrailingZeros = false) {
        std::ostringstream oss;
        oss.imbue(std::locale::classic());
        oss << std::fixed << std::setprecision(precision) << val;
        std::string s = oss.str();

        if (trimTrailingZeros && s.find('.') != std::string::npos) {
            while (s.size() > 2 && s.back() == '0' && s[s.size() - 2] != '.') {
                s.pop_back();
            }
        }

        const char dec = getDecimalChar();
        if (dec != '.') {
            for (char& ch : s) {
                if (ch == '.') ch = dec;
            }
        }
        return s;
    }

    // Converte o separador decimal de uma string numérica já existente na tela ao alternar o modo
    static std::string reformatExistingNumericText(const std::string& text) {
        std::string out = text;
        const char target = getDecimalChar();
        const char other = (target == ',') ? '.' : ',';
        for (char& ch : out) {
            if (ch == other) ch = target;
        }
        return out;
    }

private:
    static DecimalSeparatorMode& modeRef() noexcept {
        static DecimalSeparatorMode s_mode = DecimalSeparatorMode::SystemDefault;
        return s_mode;
    }
};

} // namespace LineCalc
