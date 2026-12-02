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

#include <cmath>
#include <complex>
#include <stdexcept>
#include <string>
#include <vector>

namespace LineCalc {

// Tipo complexo em precisão dupla utilizado em todo o motor eletromagnético
using Complex = std::complex<double>;

// Constantes físicas fundamentais no Sistema Internacional (SI)
namespace Constants {
    constexpr double PI = 3.14159265358979323846;
    constexpr double MU_0 = 4.0 * PI * 1.0e-7;          // Permeabilidade magnética do vácuo [H/m]
    constexpr double EPS_0 = 8.854187817620389e-12;     // Permissividade elétrica do vácuo [F/m]
    constexpr double STEFAN_BOLTZMANN = 5.670374419e-8; // Constante de Stefan-Boltzmann [W/(m²·K⁴)]
}

/**
 * @brief Matriz genérica densa (real ou complexa) com suporte a operações algébricas,
 * inversão por eliminação de Gauss-Jordan com pivoteamento parcial e Redução de Kron.
 */
template <typename T>
class Matrix {
public:
    Matrix() : m_rows(0), m_cols(0) {}

    Matrix(size_t rows, size_t cols, T initialValue = T(0))
        : m_rows(rows), m_cols(cols), m_data(rows * cols, initialValue) {}

    size_t rows() const noexcept { return m_rows; }
    size_t cols() const noexcept { return m_cols; }
    bool empty() const noexcept { return m_rows == 0 || m_cols == 0; }

    T& operator()(size_t r, size_t c) {
        if (r >= m_rows || c >= m_cols) {
            throw std::out_of_range("Índice de matriz fora dos limites permitidos.");
        }
        return m_data[r * m_cols + c];
    }

    const T& operator()(size_t r, size_t c) const {
        if (r >= m_rows || c >= m_cols) {
            throw std::out_of_range("Índice de matriz fora dos limites permitidos.");
        }
        return m_data[r * m_cols + c];
    }

    static Matrix<T> identity(size_t n) {
        Matrix<T> mat(n, n, T(0));
        for (size_t i = 0; i < n; ++i) {
            mat(i, i) = T(1);
        }
        return mat;
    }

    Matrix<T> operator+(const Matrix<T>& other) const {
        if (m_rows != other.m_rows || m_cols != other.m_cols) {
            throw std::invalid_argument("Dimensões incompatíveis para soma matricial.");
        }
        Matrix<T> res(m_rows, m_cols);
        for (size_t i = 0; i < m_data.size(); ++i) {
            res.m_data[i] = m_data[i] + other.m_data[i];
        }
        return res;
    }

    Matrix<T> operator-(const Matrix<T>& other) const {
        if (m_rows != other.m_rows || m_cols != other.m_cols) {
            throw std::invalid_argument("Dimensões incompatíveis para subtração matricial.");
        }
        Matrix<T> res(m_rows, m_cols);
        for (size_t i = 0; i < m_data.size(); ++i) {
            res.m_data[i] = m_data[i] - other.m_data[i];
        }
        return res;
    }

    Matrix<T> operator*(const Matrix<T>& other) const {
        if (m_cols != other.m_rows) {
            throw std::invalid_argument("Dimensões incompatíveis para multiplicação matricial.");
        }
        Matrix<T> res(m_rows, other.m_cols, T(0));
        for (size_t i = 0; i < m_rows; ++i) {
            for (size_t k = 0; k < m_cols; ++k) {
                const T aik = (*this)(i, k);
                if (std::abs(aik) == 0.0) continue;
                for (size_t j = 0; j < other.m_cols; ++j) {
                    res(i, j) += aik * other(k, j);
                }
            }
        }
        return res;
    }

    Matrix<T> operator*(T scalar) const {
        Matrix<T> res(m_rows, m_cols);
        for (size_t i = 0; i < m_data.size(); ++i) {
            res.m_data[i] = m_data[i] * scalar;
        }
        return res;
    }

    Matrix<T> submatrix(const std::vector<size_t>& rowIndices, const std::vector<size_t>& colIndices) const {
        Matrix<T> sub(rowIndices.size(), colIndices.size(), T(0));
        for (size_t i = 0; i < rowIndices.size(); ++i) {
            for (size_t j = 0; j < colIndices.size(); ++j) {
                sub(i, j) = (*this)(rowIndices[i], colIndices[j]);
            }
        }
        return sub;
    }

    /**
     * @brief Inversão matricial exata por eliminação de Gauss-Jordan com pivoteamento parcial.
     */
    Matrix<T> inverse() const {
        if (m_rows != m_cols || m_rows == 0) {
            throw std::invalid_argument("Apenas matrizes quadradas não vazias podem ser invertidas.");
        }
        const size_t n = m_rows;
        Matrix<T> a = *this;
        Matrix<T> inv = Matrix<T>::identity(n);

        for (size_t col = 0; col < n; ++col) {
            // Busca do maior pivô na coluna atual para estabilidade numérica
            size_t pivotRow = col;
            double maxAbs = std::abs(a(col, col));
            for (size_t r = col + 1; r < n; ++r) {
                double val = std::abs(a(r, col));
                if (val > maxAbs) {
                    maxAbs = val;
                    pivotRow = r;
                }
            }

            if (maxAbs < 1.0e-15) {
                throw std::runtime_error("Matriz singular ou mal condicionada durante inversão de Gauss-Jordan.");
            }

            // Troca de linhas se necessário
            if (pivotRow != col) {
                for (size_t j = 0; j < n; ++j) {
                    std::swap(a(col, j), a(pivotRow, j));
                    std::swap(inv(col, j), inv(pivotRow, j));
                }
            }

            // Normalização da linha pivô
            const T pivot = a(col, col);
            for (size_t j = 0; j < n; ++j) {
                a(col, j) /= pivot;
                inv(col, j) /= pivot;
            }

            // Eliminação das demais linhas
            for (size_t r = 0; r < n; ++r) {
                if (r == col) continue;
                const T factor = a(r, col);
                if (std::abs(factor) == 0.0) continue;
                for (size_t j = 0; j < n; ++j) {
                    a(r, j) -= factor * a(col, j);
                    inv(r, j) -= factor * inv(col, j);
                }
            }
        }
        return inv;
    }

    /**
     * @brief Aplica a Redução de Kron particionando a matriz entre índices mantidos (fases, w)
     * e índices aterrados/eliminados (guardas, mensageiros ou blindagens, g):
     * M_red = M_ww - M_wg * (M_gg^-1) * M_gw
     */
    Matrix<T> kronReduce(const std::vector<size_t>& keepIndices,
                         const std::vector<size_t>& elimIndices) const {
        if (elimIndices.empty()) {
            return submatrix(keepIndices, keepIndices);
        }
        Matrix<T> m_ww = submatrix(keepIndices, keepIndices);
        Matrix<T> m_wg = submatrix(keepIndices, elimIndices);
        Matrix<T> m_gw = submatrix(elimIndices, keepIndices);
        Matrix<T> m_gg = submatrix(elimIndices, elimIndices);
        return m_ww - (m_wg * m_gg.inverse() * m_gw);
    }

private:
    size_t m_rows;
    size_t m_cols;
    std::vector<T> m_data;
};

using RealMatrix = Matrix<double>;
using ComplexMatrix = Matrix<Complex>;

} // namespace LineCalc
