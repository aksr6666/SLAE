#include <exception>
#include <iostream>

#include "core/AutoTuner.hpp"
#include "core/GaussSolver.hpp"
#include "core/MatrixGenerator.hpp"
#include "core/SeidelSolver.hpp"
#include "core/SystemInfoProvider.hpp"
#include "server/HttpServer.hpp"

int main()
{
    try
    {
        constexpr int port = 8081;

        std::cout << "Starting SLAE server on port " << port << "...\n";

        SystemInfoProvider systemInfoProvider;
        HttpServer server(systemInfoProvider);

        if (!server.start(port))
        {
            std::cerr << "Failed to start HTTP server on port " << port << "\n";
            return 1;
        }

        std::cout << "Server is running. Press Enter to stop.\n";
        std::cin.get();

        server.stop();
    }
    catch (const std::exception& ex)
    {
        std::cerr << "Fatal error: " << ex.what() << "\n";
        return 1;
    }
    catch (...)
    {
        std::cerr << "Unknown fatal error.\n";
        return 1;
    }

    return 0;
}
