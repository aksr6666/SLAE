#pragma once

#include <atomic>
#include <barrier>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <span>
#include <thread>
#include <vector>

struct SeidelRunMetrics
{
    unsigned int threads = 1;
    std::size_t iterations = 0;
    double time_ms = 0.0;
    bool converged = false;
    double speedup = 0.0;
    double efficiency = 0.0;
    double residual_norm = 0.0;
};

class SeidelSolver
{
private:
    static constexpr double kSmallDiagonal = 1e-15;
    static constexpr double kOmega = 1.15;                 // SOR relaxation
    static constexpr std::size_t residual_check_period = 10;

    static std::vector<double> flatten_matrix(
        const std::vector<std::vector<double>>& mat)
    {
        const std::size_t n = mat.size();
        std::vector<double> flat(n * n);
        for (std::size_t i = 0; i < n; ++i)
            std::copy(mat[i].begin(), mat[i].end(),
                flat.begin() + i * n);
        return flat;
    }

    static double compute_residual_norm(
        std::span<const double> A,
        std::span<const double> x,
        std::span<const double> b)
    {
        const std::size_t n = x.size();
        double total = 0.0;

        for (std::size_t i = 0; i < n; ++i)
        {
            const double* row = &A[i * n];
            double sum = 0.0;

            for (std::size_t j = 0; j < n; ++j)
                sum += row[j] * x[j];

            const double r = sum - b[i];
            total += r * r;
        }
        return std::sqrt(total);
    }

    static bool is_diag_safe(double d) noexcept
    {
        return std::abs(d) >= kSmallDiagonal;
    }

    static std::pair<std::size_t, bool> solve_parallel(
        std::vector<double>& A,
        std::vector<double>& x,
        std::span<const double> b,
        std::size_t n,
        double epsilon,
        std::size_t max_iter,
        unsigned int threads)
    {
        std::atomic<bool> converged{ false };
        std::atomic<std::size_t> global_iter{ 0 };

        std::barrier sync_point(static_cast<std::ptrdiff_t>(threads));

        const std::size_t block = (n + threads - 1) / threads;

        std::vector<std::jthread> workers;
        workers.reserve(threads);

        for (unsigned int t = 0; t < threads; ++t)
        {
            workers.emplace_back([&, t]
                {
                    const std::size_t start = t * block;
                    const std::size_t end = std::min(start + block, n);

                    for (std::size_t iter = 0; iter < max_iter; ++iter)
                    {
                        if (converged.load(std::memory_order_relaxed))
                            break;

                        for (int color = 0; color < 2; ++color)
                        {
                            for (std::size_t i = start; i < end; ++i)
                            {
                                if ((i & 1) != static_cast<std::size_t>(color))
                                    continue;

                                const double* row = &A[i * n];

                                double sum = 0.0;
                                for (std::size_t j = 0; j < i; ++j)
                                    sum += row[j] * x[j];
                                for (std::size_t j = i + 1; j < n; ++j)
                                    sum += row[j] * x[j];

                                const double diag = row[i];
                                if (!is_diag_safe(diag))
                                    continue;

                                const double new_val = (b[i] - sum) / diag;
                                x[i] = (1.0 - kOmega) * x[i] + kOmega * new_val;
                            }
                            sync_point.arrive_and_wait();
                        }

                        if (t == 0)
                        {
                            global_iter.store(iter + 1,
                                std::memory_order_relaxed);

                            if ((iter % residual_check_period) == 0)
                            {
                                const double res =
                                    compute_residual_norm(A, x, b);

                                if (res < epsilon)
                                    converged.store(true,
                                        std::memory_order_relaxed);
                            }
                        }

                        sync_point.arrive_and_wait();
                    }
                });
        }

        for (auto& w : workers)
            w.join();

        return { global_iter.load(), converged.load() };
    }

public:
    static std::vector<double> solve(
        const std::vector<std::vector<double>>& A,
        const std::vector<double>& b,
        double epsilon,
        std::size_t max_iter,
        unsigned int threads,
        SeidelRunMetrics& metrics)
    {
        const std::size_t n = A.size();

        metrics = SeidelRunMetrics{};
        metrics.threads = threads == 0 ? 1u : threads;

        if (n == 0 || b.size() != n)
            return {};

        std::vector<double> A_flat = flatten_matrix(A);
        std::vector<double> x(n, 0.0);

        const auto start = std::chrono::high_resolution_clock::now();

        auto [iters, conv] =
            solve_parallel(A_flat, x, b, n,
                epsilon, max_iter,
                metrics.threads);

        const auto end = std::chrono::high_resolution_clock::now();

        metrics.iterations = iters;
        metrics.converged = conv;
        metrics.time_ms =
            std::chrono::duration<double, std::milli>(
                end - start).count();

        metrics.residual_norm =
            compute_residual_norm(A_flat, x, b);

        return x;
    }
};
