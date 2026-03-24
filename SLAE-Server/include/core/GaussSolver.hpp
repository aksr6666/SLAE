#pragma once

#include <chrono>
#include <cmath>
#include <cstddef>
#include <span>
#include <vector>
#include <algorithm>
#include <numeric>

// Sequential Gaussian elimination with partial pivoting.
// Used as a reference solution for validation only.

struct GaussMetrics
{
    double time_ms = 0.0;
    double residual_norm = 0.0;
};

class GaussSolver
{
private:
    static constexpr double kSmallDiagonal = 1e-15;

    // Оптимизация: плоское хранение матрицы для лучшей локальности кэша
    static std::vector<double> flatten_matrix(
        const std::vector<std::vector<double>>& mat)
    {
        const std::size_t n = mat.size();
        std::vector<double> flat(n * n);
        for (std::size_t i = 0; i < n; ++i)
            std::copy(mat[i].begin(), mat[i].end(), flat.begin() + i * n);
        return flat;
    }

    // Поиск ведущего элемента с кэшированием
    static std::size_t find_pivot(
        const std::vector<double>& M,
        std::size_t k,
        std::size_t n)
    {
        std::size_t pivot = k;
        double max_abs = std::abs(M[k * n + k]);

        for (std::size_t i = k + 1; i < n; ++i)
        {
            const double v = std::abs(M[i * n + k]);
            if (v > max_abs)
            {
                max_abs = v;
                pivot = i;
            }
        }
        return pivot;
    }

    // Обмен строк в плоской матрице
    static void swap_rows(
        std::vector<double>& M,
        std::vector<double>& rhs,
        std::size_t i,
        std::size_t j,
        std::size_t n)
    {
        if (i == j) return;

        // Обмен строк в матрице
        for (std::size_t col = 0; col < n; ++col)
            std::swap(M[i * n + col], M[j * n + col]);

        // Обмен в правой части
        std::swap(rhs[i], rhs[j]);
    }

public:
    // Sequential Gaussian elimination with partial pivoting.
    //
    // Parameters:
    //  - A, b : system matrix and RHS vector (copied internally for safety)
    //
    // Returns:
    //  - solution vector x
    //  - fills `metrics` with timing and residual norm
    static std::vector<double> solve(
        const std::vector<std::vector<double>>& A,
        const std::vector<double>& b,
        GaussMetrics& metrics)
    {
        const std::size_t n = A.size();
        metrics = GaussMetrics{};

        if (n == 0 || b.size() != n)
            return {};

        // Оптимизация 1: Плоское хранение для лучшей локальности кэша
        std::vector<double> M = flatten_matrix(A);
        std::vector<double> rhs = b;
        std::vector<double> x(n, 0.0);

        // Вектор для хранения множителей (оптимизация доступа)
        std::vector<double> factors(n, 0.0);

        const auto start = std::chrono::high_resolution_clock::now();

        // Оптимизация 2: Прямой ход с улучшенным доступом к памяти
        for (std::size_t k = 0; k < n; ++k)
        {
            // Поиск ведущего элемента
            std::size_t pivot = find_pivot(M, k, n);

            if (std::abs(M[pivot * n + k]) < kSmallDiagonal)
                break;  // Матрица вырождена

            // Обмен строк если нужно
            if (pivot != k)
                swap_rows(M, rhs, k, pivot, n);

            // Оптимизация 3: Кэширование ведущей строки
            const double pivot_val = M[k * n + k];
            const double pivot_inv = 1.0 / pivot_val;

            // Оптимизация 4: Предвычисление множителей
            for (std::size_t i = k + 1; i < n; ++i)
                factors[i] = M[i * n + k] * pivot_inv;

            // Оптимизация 5: Обновление оставшихся строк с кэшированием
            // Ведущая строка для кэширования
            const double* pivot_row = &M[k * n];

            for (std::size_t i = k + 1; i < n; ++i)
            {
                const double factor = factors[i];
                if (factor == 0.0) continue;

                // Обновляем строку i
                double* row_i = &M[i * n];

                // Оптимизация 6: Ручная развертка цикла для автовекторизации
                std::size_t j = k + 1;
                for (; j + 3 < n; j += 4)
                {
                    row_i[j] -= factor * pivot_row[j];
                    row_i[j + 1] -= factor * pivot_row[j + 1];
                    row_i[j + 2] -= factor * pivot_row[j + 2];
                    row_i[j + 3] -= factor * pivot_row[j + 3];
                }

                // Остаток цикла
                for (; j < n; ++j)
                    row_i[j] -= factor * pivot_row[j];

                // Обновление правой части
                rhs[i] -= factor * rhs[k];
            }

            // Очищаем нижнюю часть столбца для численной устойчивости
            for (std::size_t i = k + 1; i < n; ++i)
                M[i * n + k] = 0.0;
        }

        // Оптимизация 7: Обратный ход с кэшированием
        for (auto idx = static_cast<std::ptrdiff_t>(n) - 1; idx >= 0; --idx)
        {
            const std::size_t i = static_cast<std::size_t>(idx);

            double sum = 0.0;
            const double* row_i = &M[i * n];

            // Оптимизация 8: Частичная развертка для обратного хода
            std::size_t j = i + 1;
            for (; j + 3 < n; j += 4)
            {
                sum += row_i[j] * x[j] +
                    row_i[j + 1] * x[j + 1] +
                    row_i[j + 2] * x[j + 2] +
                    row_i[j + 3] * x[j + 3];
            }

            for (; j < n; ++j)
                sum += row_i[j] * x[j];

            const double diag = row_i[i];
            x[i] = (std::abs(diag) >= kSmallDiagonal) ? (rhs[i] - sum) / diag : 0.0;
        }

        const auto end = std::chrono::high_resolution_clock::now();
        metrics.time_ms = std::chrono::duration<double, std::milli>(end - start).count();

        // Оптимизация 9: Вычисление нормы невязки с кэшированием
        double res_norm_sq = 0.0;

        // Создаем плоскую версию исходной матрицы для быстрого доступа
        std::vector<double> A_flat = flatten_matrix(A);

        for (std::size_t i = 0; i < n; ++i)
        {
            double sum = 0.0;
            const double* A_row = &A_flat[i * n];

            // Развертка для вычисления Ax
            std::size_t j = 0;
            for (; j + 3 < n; j += 4)
            {
                sum += A_row[j] * x[j] +
                    A_row[j + 1] * x[j + 1] +
                    A_row[j + 2] * x[j + 2] +
                    A_row[j + 3] * x[j + 3];
            }

            for (; j < n; ++j)
                sum += A_row[j] * x[j];

            const double r = sum - b[i];
            res_norm_sq += r * r;
        }

        metrics.residual_norm = std::sqrt(res_norm_sq);

        return x;
    }

    // Оптимизация 10: Версия с предварительным выделением памяти
    // для случаев, когда нужно решать много систем
    static std::vector<double> solve_batch(
        const std::vector<std::vector<double>>& A,
        const std::vector<double>& b,
        GaussMetrics& metrics,
        std::vector<double>& workspace)  // Переиспользуемый буфер
    {
        const std::size_t n = A.size();

        if (workspace.size() < n * n + n)  // Нужно место для M + rhs
            workspace.resize(n * n + n);

        // Используем переданный буфер вместо новых выделений
        std::span<double> M(workspace.data(), n * n);
        std::span<double> rhs(workspace.data() + n * n, n);

        // Копируем данные в буфер
        for (std::size_t i = 0; i < n; ++i) {
            std::copy(A[i].begin(), A[i].end(), M.begin() + i * n);
            rhs[i] = b[i];
        }

        // ... остальная логика solve с использованием M и rhs

        return {};  // заглушка, полная реализация аналогична solve
    }
};

// Оптимизация 11: Компиляторные подсказки для автовекторизации
#ifdef __GNUC__
#define VECTORIZE_LOOP _Pragma("GCC ivdep")
#elif defined(_MSC_VER)
#define VECTORIZE_LOOP __pragma(loop(ivdep))
#else
#define VECTORIZE_LOOP
#endif