/**
 * Модульные тесты: решатели (Gauss, Seidel), автогенерация матрицы (MatrixGenerator).
 * Сборка: проект SLAE-Server.Tests. Запуск: SLAE-Server.Tests.exe
 */

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include "core/AutoTuner.hpp"
#include "core/GaussSolver.hpp"
#include "core/MatrixGenerator.hpp"
#include "core/SeidelSolver.hpp"

namespace {

#define ASSERT_MSG(cond, msg) \
    do { \
        if (!(cond)) { \
            std::cerr << "[FAIL] " << (msg) << " (" << __FILE__ << ':' << __LINE__ << ")\n"; \
            return false; \
        } \
    } while (0)

#define ASSERT(cond) ASSERT_MSG(cond, #cond)

constexpr double kTol = 1e-9;
constexpr double kTolResidual = 1e-8;

bool approx_equal(double a, double b, double tol = kTol)
{
    return std::abs(a - b) <= tol;
}

double max_abs_diff(const std::vector<double>& x, const std::vector<double>& y)
{
    if (x.size() != y.size()) return -1.0;
    double d = 0.0;
    for (std::size_t i = 0; i < x.size(); ++i)
    {
        double t = std::abs(x[i] - y[i]);
        if (t > d) d = t;
    }
    return d;
}

// --- MatrixGenerator ---

bool test_matrix_generator_empty()
{
    auto sys = MatrixGenerator::generate(0, "diagonal_dominant");
    ASSERT(sys.A.empty());
    ASSERT(sys.b.empty());
    return true;
}

bool test_matrix_generator_diagonal_dominant_size()
{
    const std::size_t n = 10;
    auto sys = MatrixGenerator::generate(n, "diagonal_dominant");
    ASSERT(sys.A.size() == n);
    ASSERT(sys.b.size() == n);
    for (std::size_t i = 0; i < n; ++i)
        ASSERT(sys.A[i].size() == n);
    return true;
}

bool test_matrix_generator_diagonal_dominance()
{
    const std::size_t n = 5;
    auto sys = MatrixGenerator::generate(n, "diagonal_dominant");
    for (std::size_t i = 0; i < n; ++i)
    {
        double diag = std::abs(sys.A[i][i]);
        double row_sum = 0.0;
        for (std::size_t j = 0; j < n; ++j)
            if (j != i)
                row_sum += std::abs(sys.A[i][j]);
        ASSERT_MSG(diag > row_sum, std::string("row ") + std::to_string(i) + ": diagonal dominance");
    }
    return true;
}

bool test_matrix_generator_diagonal_dominant_b_equals_row_sum()
{
    const std::size_t n = 7;
    auto sys = MatrixGenerator::generate(n, "diagonal_dominant");
    for (std::size_t i = 0; i < n; ++i)
    {
        double row_sum = 0.0;
        for (std::size_t j = 0; j < n; ++j)
            row_sum += std::abs(sys.A[i][j]);
        ASSERT(approx_equal(sys.b[i], row_sum, 1e-10));
    }
    return true;
}

bool test_matrix_generator_unknown_type_fallback()
{
    const std::size_t n = 3;
    auto sys = MatrixGenerator::generate(n, "unknown_type");
    ASSERT(sys.A.size() == n);
    ASSERT(sys.b.size() == n);
    for (std::size_t i = 0; i < n; ++i)
    {
        for (std::size_t j = 0; j < n; ++j)
            ASSERT(approx_equal(sys.A[i][j], (i == j ? 1.0 : 0.0)));
        ASSERT(approx_equal(sys.b[i], 1.0));
    }
    return true;
}

// --- GaussSolver ---

bool test_gauss_2x2_known()
{
    std::vector<std::vector<double>> A = { { 4.0, 1.0 }, { 1.0, 3.0 } };
    std::vector<double> b = { 15.0, 10.0 };
    GaussMetrics m;
    auto x = GaussSolver::solve(A, b, m);
    ASSERT(x.size() == 2);
    ASSERT(m.residual_norm < kTolResidual);
    double x0 = 5.0, x1 = -5.0; // 4*5 + 1*(-5)=15, 1*5 + 3*(-5)=-10 -> b2=10 so 5-15=-10 -> 1*5+3*(-5)=5-15=-10 ok
    // 4*x0 + x1 = 15, x0 + 3*x1 = 10 -> x0 = 10 - 3*x1 -> 4*(10-3*x1)+x1=15 -> 40-12*x1+x1=15 -> -11*x1=-25 -> x1=25/11, x0=10-75/11=35/11
    // Let me solve: 4a+b=15, a+3b=10. From second a=10-3b. 4(10-3b)+b=40-12b+b=40-11b=15 -> 11b=25 -> b=25/11, a=10-75/11=35/11.
    double a = 35.0 / 11.0, b1 = 25.0 / 11.0;
    ASSERT(approx_equal(x[0], a));
    ASSERT(approx_equal(x[1], b1));
    return true;
}

bool test_gauss_3x3_identity()
{
    std::vector<std::vector<double>> A = {
        { 1.0, 0.0, 0.0 },
        { 0.0, 1.0, 0.0 },
        { 0.0, 0.0, 1.0 }
    };
    std::vector<double> b = { 1.0, 2.0, 3.0 };
    GaussMetrics m;
    auto x = GaussSolver::solve(A, b, m);
    ASSERT(x.size() == 3);
    ASSERT(approx_equal(x[0], 1.0));
    ASSERT(approx_equal(x[1], 2.0));
    ASSERT(approx_equal(x[2], 3.0));
    ASSERT(m.residual_norm < kTolResidual);
    return true;
}

bool test_gauss_empty_system()
{
    std::vector<std::vector<double>> A;
    std::vector<double> b;
    GaussMetrics m;
    auto x = GaussSolver::solve(A, b, m);
    ASSERT(x.empty());
    return true;
}

bool test_gauss_mismatch_size()
{
    std::vector<std::vector<double>> A = { { 1.0, 0.0 }, { 0.0, 1.0 } };
    std::vector<double> b = { 1.0 };
    GaussMetrics m;
    auto x = GaussSolver::solve(A, b, m);
    ASSERT(x.empty());
    return true;
}

bool test_gauss_small_diagonal_dominant()
{
    auto sys = MatrixGenerator::generate(5, "diagonal_dominant");
    GaussMetrics m;
    auto x = GaussSolver::solve(sys.A, sys.b, m);
    ASSERT(x.size() == 5);
    ASSERT(m.residual_norm < 1e-10);
    return true;
}

// --- SeidelSolver ---

bool test_seidel_2x2_convergence()
{
    std::vector<std::vector<double>> A = { { 4.0, 1.0 }, { 1.0, 4.0 } };
    std::vector<double> b = { 5.0, 5.0 };
    SeidelRunMetrics met;
    auto x = SeidelSolver::solve(A, b, 1e-8, 5000, 1, met);
    ASSERT(x.size() == 2);
    ASSERT_MSG(met.converged, "Seidel 2x2 should converge");
    ASSERT(met.residual_norm < 1e-6);
    GaussMetrics gm;
    auto xG = GaussSolver::solve(A, b, gm);
    double diff = max_abs_diff(x, xG);
    ASSERT_MSG(diff < 1e-5, std::string("Seidel vs Gauss diff=") + std::to_string(diff));
    return true;
}

bool test_seidel_diagonal_dominant_convergence()
{
    auto sys = MatrixGenerator::generate(8, "diagonal_dominant");
    SeidelRunMetrics met;
    auto x = SeidelSolver::solve(sys.A, sys.b, 1e-6, 10000, 1, met);
    ASSERT(x.size() == 8);
    ASSERT_MSG(met.converged, "Seidel diagonal_dominant 8x8 should converge");
    ASSERT(met.residual_norm < 1e-5);
    GaussMetrics gm;
    auto xG = GaussSolver::solve(sys.A, sys.b, gm);
    double diff = max_abs_diff(x, xG);
    ASSERT_MSG(diff < 1e-4, std::string("Seidel vs Gauss max diff=") + std::to_string(diff));
    return true;
}

bool test_seidel_empty_system()
{
    std::vector<std::vector<double>> A;
    std::vector<double> b;
    SeidelRunMetrics met;
    auto x = SeidelSolver::solve(A, b, 1e-6, 100, 1, met);
    ASSERT(x.empty());
    return true;
}

bool test_seidel_mismatch_size()
{
    std::vector<std::vector<double>> A = { { 1.0, 0.0 }, { 0.0, 1.0 } };
    std::vector<double> b = { 1.0 };
    SeidelRunMetrics met;
    auto x = SeidelSolver::solve(A, b, 1e-6, 100, 1, met);
    ASSERT(x.empty());
    return true;
}

bool test_seidel_metrics_filled()
{
    auto sys = MatrixGenerator::generate(4, "diagonal_dominant");
    SeidelRunMetrics met;
    auto x = SeidelSolver::solve(sys.A, sys.b, 1e-6, 1000, 1, met);
    ASSERT(!x.empty());
    ASSERT(met.threads == 1);
    ASSERT(met.iterations > 0);
    ASSERT(met.time_ms >= 0.0);
    ASSERT(met.residual_norm >= 0.0);
    return true;
}

bool test_seidel_multithread_same_result()
{
    auto sys = MatrixGenerator::generate(20, "diagonal_dominant");
    SeidelRunMetrics m1, m2;
    auto x1 = SeidelSolver::solve(sys.A, sys.b, 1e-6, 5000, 1, m1);
    auto x2 = SeidelSolver::solve(sys.A, sys.b, 1e-6, 5000, 2, m2);
    ASSERT(x1.size() == 20 && x2.size() == 20);
    ASSERT_MSG(m1.converged, "1 thread converged");
    ASSERT_MSG(m2.converged, "2 threads converged");
    double diff = max_abs_diff(x1, x2);
    ASSERT_MSG(diff < 1e-4, std::string("1-thread vs 2-thread solution diff=") + std::to_string(diff));
    return true;
}

// --- AutoTuner (базово: не падает и возвращает runs) ---

bool test_autotuner_returns_runs()
{
    auto sys = MatrixGenerator::generate(10, "diagonal_dominant");
    auto result = AutoTuner::auto_tune(sys.A, sys.b, 1e-6, 5000, 2);
    ASSERT(!result.runs.empty());
    ASSERT(result.best_threads.has_value());
    return true;
}

bool test_autotuner_empty_system()
{
    std::vector<std::vector<double>> A;
    std::vector<double> b;
    auto result = AutoTuner::auto_tune(A, b, 1e-6, 100, 4);
    ASSERT(result.runs.empty());
    ASSERT(!result.best_threads.has_value());
    return true;
}

} // namespace

int main()
{
    int failed = 0;
#define RUN(t) \
    do { \
        if (t()) { std::cout << "[OK] " << #t << "\n"; } \
        else { ++failed; std::cout << "[FAIL] " << #t << "\n"; } \
    } while (0)

    std::cout << "--- MatrixGenerator ---\n";
    RUN(test_matrix_generator_empty);
    RUN(test_matrix_generator_diagonal_dominant_size);
    RUN(test_matrix_generator_diagonal_dominance);
    RUN(test_matrix_generator_diagonal_dominant_b_equals_row_sum);
    RUN(test_matrix_generator_unknown_type_fallback);

    std::cout << "--- GaussSolver ---\n";
    RUN(test_gauss_2x2_known);
    RUN(test_gauss_3x3_identity);
    RUN(test_gauss_empty_system);
    RUN(test_gauss_mismatch_size);
    RUN(test_gauss_small_diagonal_dominant);

    std::cout << "--- SeidelSolver ---\n";
    RUN(test_seidel_2x2_convergence);
    RUN(test_seidel_diagonal_dominant_convergence);
    RUN(test_seidel_empty_system);
    RUN(test_seidel_mismatch_size);
    RUN(test_seidel_metrics_filled);
    RUN(test_seidel_multithread_same_result);

    std::cout << "--- AutoTuner ---\n";
    RUN(test_autotuner_returns_runs);
    RUN(test_autotuner_empty_system);

    std::cout << "--- Total: " << (failed == 0 ? "all passed" : std::to_string(failed) + " failed") << " ---\n";
    return failed == 0 ? 0 : 1;
}
