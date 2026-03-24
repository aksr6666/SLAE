#pragma once

#include <limits>
#include <optional>
#include <vector>

#include "core/SeidelSolver.hpp"

// Automatic tuning of the Gauss–Seidel configuration.
// Explores different thread counts and records performance metrics.

class AutoTuner
{
public:
    struct TuningResult
    {
        std::vector<SeidelRunMetrics> runs;
        std::optional<unsigned int> best_threads;
    };

    // Explore thread counts in [1, max_threads] and select the configuration
    // with the minimum execution time (preferring converged runs).
    static TuningResult auto_tune(
        const std::vector<std::vector<double>>& A,
        const std::vector<double>& b,
        double epsilon,
        std::size_t max_iterations,
        unsigned int max_threads)
    {
        TuningResult result;

        if (A.empty() || A.size() != b.size())
            return result;

        if (max_threads == 0)
            max_threads = 1;

        SeidelRunMetrics baseline_metrics;
        auto x_baseline = SeidelSolver::solve(A, b, epsilon, max_iterations, 1, baseline_metrics);
        if (!x_baseline.empty())
        {
            baseline_metrics.speedup = 1.0;
            baseline_metrics.efficiency = 1.0;
            result.runs.push_back(baseline_metrics);
        }

        const double base_time = (baseline_metrics.time_ms > 0.0) ? baseline_metrics.time_ms : 1.0;

        for (unsigned int t = 2; t <= max_threads; ++t)
        {
            SeidelRunMetrics m;
            auto x = SeidelSolver::solve(A, b, epsilon, max_iterations, t, m);
            if (x.empty() || m.time_ms <= 0.0)
                continue;
            m.speedup = base_time / m.time_ms;
            m.efficiency = m.speedup / static_cast<double>(t);
            result.runs.push_back(m);
        }

        double best_time = (std::numeric_limits<double>::max)();
        bool prefer_converged = false;

        for (const auto& r : result.runs)
        {
            if (r.time_ms <= 0.0)
                continue;
            if (r.converged)
            {
                if (!prefer_converged || r.time_ms < best_time)
                {
                    best_time = r.time_ms;
                    result.best_threads = r.threads;
                    prefer_converged = true;
                }
            }
            else if (!prefer_converged && r.time_ms < best_time)
            {
                best_time = r.time_ms;
                result.best_threads = r.threads;
            }
        }

        return result;
    }
};
