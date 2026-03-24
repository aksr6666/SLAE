#pragma once

#include <algorithm>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include "httplib.h"
#include "nlohmann/json.hpp"
#include "core/AutoTuner.hpp"
#include "core/GaussSolver.hpp"
#include "core/MatrixGenerator.hpp"
#include "core/SeidelSolver.hpp"
#include "core/SystemInfoProvider.hpp"

// Minimal HTTP server wrapper around cpp-httplib.
// Responsibilities:
//  - Register REST endpoints
//  - Perform high-level JSON request/response handling
//  - Delegate computational work to separate modules (solvers, generators, auto-tuner)

class HttpServer
{
public:
    explicit HttpServer(SystemInfoProvider& systemInfoProvider)
        : systemInfoProvider_(systemInfoProvider)
    {
        register_routes();
    }

    bool start(int port)
    {
        // For coursework, we bind on all interfaces (IPv4).
        return server_.listen("0.0.0.0", port);
    }

    void stop()
    {
        server_.stop();
    }

private:
    using json = nlohmann::json;

    SystemInfoProvider& systemInfoProvider_;
    httplib::Server server_;

    // ========= Routing =========
    void register_routes()
    {
        server_.Get("/api/system-info", [this](const httplib::Request& req, httplib::Response& res) {
            handle_system_info(req, res);
            });

        server_.Post("/api/solve", [this](const httplib::Request& req, httplib::Response& res) {
            handle_solve(req, res);
            });
    }

    // ========= /api/system-info =========
    void handle_system_info(const httplib::Request&, httplib::Response& res)
    {
        try
        {
            const auto info = systemInfoProvider_.get_system_info();
            json j;
            j["cpu_model"] = info.cpu_model;
            j["logical_threads"] = static_cast<double>(info.logical_threads);
            j["physical_cores"] = static_cast<double>(info.physical_cores);
            j["max_threads"] = static_cast<double>(info.max_threads);
            j["recommended_threads"] = json::array();
            for (const auto& v : info.recommended_threads)
                j["recommended_threads"].push_back(static_cast<double>(v));

            res.set_content(j.dump(2), "application/json");
            res.status = 200;
        }
        catch (const std::exception& ex)
        {
            json err;
            err["error"] = "Failed to query system information";
            err["details"] = ex.what();
            res.set_content(err.dump(2), "application/json");
            res.status = 500;
        }
    }

    // ========= /api/solve request structures =========
    struct ProblemSpec
    {
        std::string type; // "autogenerate" | "explicit"

        // autogenerate
        std::optional<std::size_t> size;
        std::optional<std::string> matrix_type;

        // explicit
        std::optional<std::vector<std::vector<double>>> A;
        std::optional<std::vector<double>> b;
    };

    struct SolveRequest
    {
        std::string method;                   // currently only "seidel" is expected
        std::optional<unsigned int> threads;  // if present -> manual mode
        double epsilon;
        std::size_t max_iterations;
        ProblemSpec problem;
    };

    static ProblemSpec parse_problem(const json& j)
    {
        ProblemSpec p;

        if (!j.contains("type") || !j["type"].is_string())
        {
            throw std::runtime_error("problem.type must be a string");
        }
        p.type = j["type"].get<std::string>();

        if (p.type == "autogenerate")
        {
            if (!j.contains("size") || !j["size"].is_number_unsigned())
            {
                throw std::runtime_error("problem.size (unsigned integer) is required for autogenerate");
            }
            p.size = j["size"].get<std::size_t>();

            if (!j.contains("matrix_type") || !j["matrix_type"].is_string())
            {
                throw std::runtime_error("problem.matrix_type (string) is required for autogenerate");
            }
            p.matrix_type = j["matrix_type"].get<std::string>();
        }
        else if (p.type == "explicit")
        {
            if (!j.contains("A") || !j["A"].is_array())
            {
                throw std::runtime_error("problem.A (2D array) is required for explicit");
            }
            if (!j.contains("b") || !j["b"].is_array())
            {
                throw std::runtime_error("problem.b (1D array) is required for explicit");
            }

            std::vector<std::vector<double>> A;
            for (const auto& row : j["A"])
            {
                if (!row.is_array())
                {
                    throw std::runtime_error("problem.A must be a 2D array");
                }
                std::vector<double> r;
                for (const auto& v : row)
                {
                    if (!v.is_number())
                    {
                        throw std::runtime_error("problem.A elements must be numeric");
                    }
                    r.push_back(v.get<double>());
                }
                A.push_back(std::move(r));
            }

            std::vector<double> b;
            for (const auto& v : j["b"])
            {
                if (!v.is_number())
                {
                    throw std::runtime_error("problem.b elements must be numeric");
                }
                b.push_back(v.get<double>());
            }

            if (!A.empty() && A.size() != b.size())
            {
                throw std::runtime_error("Dimension mismatch: rows(A) must equal size(b)");
            }
            p.A = std::move(A);
            p.b = std::move(b);
        }
        else
        {
            throw std::runtime_error("Unsupported problem.type: " + p.type);
        }

        return p;
    }

    static SolveRequest parse_solve_request(const json& j)
    {
        SolveRequest r;

        if (!j.contains("method") || !j["method"].is_string())
        {
            throw std::runtime_error("method must be a string");
        }
        r.method = j["method"].get<std::string>();

        if (j.contains("threads") && !j["threads"].is_null())
        {
            if (!j["threads"].is_number_unsigned())
            {
                throw std::runtime_error("threads must be an unsigned integer when present");
            }
            r.threads = j["threads"].get<unsigned int>();
        }

        if (!j.contains("epsilon") || !j["epsilon"].is_number())
        {
            throw std::runtime_error("epsilon (number) is required");
        }
        r.epsilon = j["epsilon"].get<double>();
        if (r.epsilon <= 0.0)
        {
            throw std::runtime_error("epsilon must be positive");
        }

        if (!j.contains("max_iterations") || !j["max_iterations"].is_number_unsigned())
        {
            throw std::runtime_error("max_iterations (unsigned integer) is required");
        }
        r.max_iterations = j["max_iterations"].get<std::size_t>();
        if (r.max_iterations == 0)
        {
            throw std::runtime_error("max_iterations must be > 0");
        }

        if (!j.contains("problem") || !j["problem"].is_object())
        {
            throw std::runtime_error("problem (object) is required");
        }
        r.problem = parse_problem(j["problem"]);

        return r;
    }

    // ========= /api/solve handler =========
    void handle_solve(const httplib::Request& req, httplib::Response& res)
    {
        try
        {
            if (req.body.empty())
            {
                throw std::runtime_error("Empty request body");
            }

            json j = json::parse(req.body);
            SolveRequest request = parse_solve_request(j);

            // --- Mode detection ---
            const bool manual_mode = request.threads.has_value();

            // 1) Prepare matrix A and vector b
            std::vector<std::vector<double>> A;
            std::vector<double> b;

            if (request.problem.type == "autogenerate")
            {
                if (!request.problem.size.has_value() ||
                    !request.problem.matrix_type.has_value())
                {
                    throw std::runtime_error("Missing autogenerate parameters (size/matrix_type)");
                }

                MatrixGenerator::GeneratedSystem sys =
                    MatrixGenerator::generate(*request.problem.size, *request.problem.matrix_type);
                A = std::move(sys.A);
                b = std::move(sys.b);
            }
            else // "explicit"
            {
                if (!request.problem.A.has_value() || !request.problem.b.has_value())
                {
                    throw std::runtime_error("Explicit problem requires A and b");
                }
                A = *request.problem.A;
                b = *request.problem.b;
            }

            if (A.empty() || A.size() != b.size())
            {
                throw std::runtime_error("Invalid system dimensions in /api/solve");
            }

            // 2) Run GaussSolver once (sequential) as reference solution.
            GaussMetrics gauss_metrics;
            std::vector<double> x_gauss = GaussSolver::solve(A, b, gauss_metrics);

            // 3) Run SeidelSolver (manual or automatic via AutoTuner)
            std::vector<SeidelRunMetrics> seidel_runs;
            std::optional<unsigned int> best_threads;
            std::vector<double> x_seidel;

            if (manual_mode)
            {
                SeidelRunMetrics m;
                const unsigned int threads = *request.threads;
                x_seidel = SeidelSolver::solve(A, b, request.epsilon, request.max_iterations, threads, m);

                // With only one run, this is the baseline.
                m.speedup = 1.0;
                m.efficiency = 1.0;
                seidel_runs.push_back(m);
                best_threads = threads;
            }
            else
            {
                // Automatic mode: explore thread counts via AutoTuner.
                auto info = systemInfoProvider_.get_system_info();
                unsigned int max_threads = info.logical_threads > 0 ? info.logical_threads : 1u;

                AutoTuner::TuningResult tuning =
                    AutoTuner::auto_tune(A, b, request.epsilon, request.max_iterations, max_threads);

                seidel_runs = tuning.runs;
                best_threads = tuning.best_threads;

                // Run once more with the selected configuration to obtain the solution.
                unsigned int threads_for_solution =
                    best_threads.has_value() ? *best_threads : 1u;

                SeidelRunMetrics best_metrics;
                x_seidel = SeidelSolver::solve(
                    A, b, request.epsilon, request.max_iterations, threads_for_solution, best_metrics);

                const bool found = std::ranges::any_of(seidel_runs,
                    [threads_for_solution](const SeidelRunMetrics& r) {
                        return r.threads == threads_for_solution;
                    });
                if (!found)
                    seidel_runs.push_back(best_metrics);
            }

            // ========= ИСПРАВЛЕННАЯ ВАЛИДАЦИЯ =========

            // 4) Определяем, сошелся ли Seidel для используемого решения
            bool seidel_converged = false;
            double seidel_residual = 0.0;
            unsigned int used_threads = 0;

            if (manual_mode) {
                // В ручном режиме берем переданное число потоков
                used_threads = *request.threads;
                for (const auto& run : seidel_runs) {
                    if (run.threads == used_threads) {
                        seidel_converged = run.converged;
                        seidel_residual = run.residual_norm;
                        break;
                    }
                }
            }
            else {
                // В автоматическом режиме берем best_threads
                if (best_threads.has_value()) {
                    used_threads = *best_threads;
                    for (const auto& run : seidel_runs) {
                        if (run.threads == used_threads) {
                            seidel_converged = run.converged;
                            seidel_residual = run.residual_norm;
                            break;
                        }
                    }
                }
            }

            // 5) Compute validation metrics
            double max_difference = 0.0;
            bool solution_valid = false;

            if (!x_gauss.empty() && !x_seidel.empty() && x_gauss.size() == x_seidel.size())
            {
                const std::size_t N = x_gauss.size();
                const std::span<const double> xg(x_gauss);
                const std::span<const double> xs(x_seidel);

                // Вычисляем максимальную поэлементную разницу
                for (std::size_t i = 0; i < N; ++i)
                {
                    const double d = std::abs(xg[i] - xs[i]);
                    if (d > max_difference)
                        max_difference = d;
                }

                // Машинный эпсилон
                const double eps_machine = std::numeric_limits<double>::epsilon(); // ~2.22e-16

                // Допустимый residual для Гаусса с учётом размера системы
                const double tol_gauss = std::max<double>(request.epsilon,
                    100.0 * eps_machine * static_cast<double>(N));

                // Допустимая разница между решениями
                const double tol_diff = std::max<double>(request.epsilon * 10.0, 1e-12);

                // ВАЖНО: решение валидно только если:
                // 1. Seidel СОШЕЛСЯ (converged = true)
                // 2. Невязка Seidel меньше требуемой точности
                // 3. Невязка Gauss приемлема (он всегда точен, но проверяем)
                // 4. Разница решений мала
                solution_valid = seidel_converged &&
                    (seidel_residual <= request.epsilon) &&
                    (gauss_metrics.residual_norm <= tol_gauss) &&
                    (max_difference <= tol_diff);
            }

            // 6) Structure the response JSON as described in the assignment.
            json response;

            // seidel.runs
            json runs_json = json::array();
            for (const auto& r : seidel_runs)
            {
                json jr;
                jr["threads"] = static_cast<double>(r.threads);
                jr["iterations"] = static_cast<double>(r.iterations);
                jr["time_ms"] = r.time_ms;
                jr["converged"] = r.converged ? 1.0 : 0.0;
                jr["speedup"] = r.speedup;
                jr["efficiency"] = r.efficiency;
                jr["residual_norm"] = r.residual_norm;
                runs_json.push_back(jr);
            }

            json seidel_json;
            seidel_json["runs"] = runs_json;
            if (best_threads.has_value())
            {
                seidel_json["best_threads"] = static_cast<double>(*best_threads);
            }
            else
            {
                seidel_json["best_threads"] = json();
            }

            response["seidel"] = seidel_json;

            // gauss
            json gauss_json;
            gauss_json["time_ms"] = gauss_metrics.time_ms;
            gauss_json["residual_norm"] = gauss_metrics.residual_norm;
            response["gauss"] = gauss_json;

            // comparison
            json comp_json;
            comp_json["max_difference"] = max_difference;
            comp_json["solution_valid"] = solution_valid ? 1.0 : 0.0;
            response["comparison"] = comp_json;

            res.set_content(response.dump(2), "application/json");
            res.status = 200;
        }
        catch (const std::exception& ex)
        {
            json err;
            err["error"] = "Invalid or unsupported /api/solve request";
            err["details"] = ex.what();
            res.set_content(err.dump(2), "application/json");
            res.status = 400;
        }
    }
};