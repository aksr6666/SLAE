#pragma once

#include <cstddef>
#include <string>
#include <vector>

// Automatic matrix and RHS generation.
// Used when problem.type == "autogenerate".

class MatrixGenerator
{
public:
    struct GeneratedSystem
    {
        std::vector<std::vector<double>> A;
        std::vector<double> b;
    };

    // Generation of matrices with specific properties
    // (e.g. diagonal dominance) suitable for Gauss–Seidel convergence analysis.
    //
    // Parameters:
    //  - size : number of unknowns
    //  - matrix_type : e.g. "diagonal_dominant"
    static GeneratedSystem generate(std::size_t size, const std::string& matrix_type)
    {
        GeneratedSystem sys;
        if (size == 0)
            return sys;

        sys.A.assign(size, std::vector<double>(size, 0.0));
        sys.b.assign(size, 0.0);

        if (matrix_type == "diagonal_dominant")
        {
            constexpr double off_diag = 1.0;
            const double diag = static_cast<double>(size) * 4.0;

            for (std::size_t i = 0; i < size; ++i)
            {
                double row_sum = 0.0;
                for (std::size_t j = 0; j < size; ++j)
                {
                    sys.A[i][j] = (i == j) ? diag : off_diag;
                    row_sum += std::abs(sys.A[i][j]);
                }
                sys.b[i] = row_sum;
            }
        }
        else
        {
            for (std::size_t i = 0; i < size; ++i)
            {
                for (std::size_t j = 0; j < size; ++j)
                    sys.A[i][j] = (i == j) ? 1.0 : 0.0;
                sys.b[i] = 1.0;
            }
        }

        return sys;
    }
};
