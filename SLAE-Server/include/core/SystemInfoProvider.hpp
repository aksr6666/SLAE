#pragma once

#include <cstring>
#include <string>
#include <thread>
#include <vector>

#if defined(_WIN32) || defined(_WIN64)
#   ifndef WIN32_LEAN_AND_MEAN
#       define WIN32_LEAN_AND_MEAN
#   endif
#   include <windows.h>
#   include <intrin.h>
#endif

// Provider of basic CPU/system information used by the UI
// (e.g. for thread count dropdowns).

struct SystemInfo
{
    std::string cpu_model;
    unsigned int logical_threads = 0;
    unsigned int physical_cores = 0;
    unsigned int max_threads = 0;
    std::vector<unsigned int> recommended_threads;
};

class SystemInfoProvider
{
public:
    [[nodiscard]] SystemInfo get_system_info() const
    {
        const unsigned int logical = query_logical_threads();
        SystemInfo info;
        info.logical_threads = logical;
        info.physical_cores = estimate_physical_cores(logical);
        info.cpu_model = query_cpu_model();
        info.max_threads = logical;
        info.recommended_threads = compute_recommended_threads(logical);
        return info;
    }

private:
    static unsigned int query_logical_threads()
    {
        const unsigned int hc = std::thread::hardware_concurrency();
        return (hc != 0) ? hc : 1u;
    }

    static unsigned int estimate_physical_cores(unsigned int logical_threads)
    {
        if (logical_threads <= 1)
            return logical_threads;
        return (logical_threads + 1) / 2;
    }

    static std::vector<unsigned int> compute_recommended_threads(unsigned int logical_threads)
    {
        if (logical_threads == 0)
            return { 1u };

        unsigned int half = logical_threads / 2;
        if (half == 0)
            half = 1;

        std::vector<unsigned int> result;
        if (half != logical_threads)
            result.push_back(half);
        result.push_back(logical_threads);
        return result;
    }

    static std::string query_cpu_model()
    {
#if defined(_WIN32) || defined(_WIN64)
        if (std::string s = query_cpu_model_cpuid(); !s.empty())
            return s;
        if (std::string s = query_cpu_model_registry(); !s.empty())
            return s;
#endif
        return "Unknown CPU";
    }

#if defined(_WIN32) || defined(_WIN64)
    static std::string query_cpu_model_cpuid()
    {
        int regs[4];
        __cpuid(regs, 0x80000000);
        const unsigned int max_ext = static_cast<unsigned int>(regs[0]);
        if (max_ext < 0x80000004u)
            return {};

        char brand[49] = { 0 };
        __cpuid(regs, 0x80000002);
        std::memcpy(brand + 0, regs, 16);
        __cpuid(regs, 0x80000003);
        std::memcpy(brand + 16, regs, 16);
        __cpuid(regs, 0x80000004);
        std::memcpy(brand + 32, regs, 16);

        std::string s(brand);
        const char* ws = " \t\r\n";
        const auto start = s.find_first_not_of(ws);
        if (start == std::string::npos)
            return {};
        const auto end = s.find_last_not_of(ws);
        return s.substr(start, end - start + 1);
    }

    static std::string query_cpu_model_registry()
    {
        HKEY hKey = nullptr;
        if (RegOpenKeyExW(HKEY_LOCAL_MACHINE,
            L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0",
            0, KEY_READ, &hKey) != ERROR_SUCCESS)
            return {};

        wchar_t buf[256] = { 0 };
        DWORD type = 0, size = sizeof(buf);
        if (RegQueryValueExW(hKey, L"ProcessorNameString", nullptr, &type,
            reinterpret_cast<LPBYTE>(buf), &size) != ERROR_SUCCESS)
        {
            RegCloseKey(hKey);
            return {};
        }
        RegCloseKey(hKey);
        if (type != REG_SZ || buf[0] == L'\0')
            return {};

        const int need = WideCharToMultiByte(CP_UTF8, 0, buf, -1, nullptr, 0, nullptr, nullptr);
        if (need <= 0)
            return {};
        std::string result(static_cast<std::size_t>(need), '\0');
        WideCharToMultiByte(CP_UTF8, 0, buf, -1, &result[0], need, nullptr, nullptr);
        result.resize(static_cast<std::size_t>(need - 1));
        const char* ws = " \t\r\n";
        const auto start = result.find_first_not_of(ws);
        if (start == std::string::npos)
            return {};
        const auto end = result.find_last_not_of(ws);
        return result.substr(start, end - start + 1);
    }
#endif
};
