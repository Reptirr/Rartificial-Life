#pragma once

#include <algorithm>
#include <cmath>
#include <chrono>
#include <cstdint>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cwchar>
#include <psapi.h>
#include <pdh.h>
#include <pdhmsg.h>
#include <dxgi1_4.h>
#endif

struct ProcessMetrics {
    double cpu = -1.0;
    double ram = -1.0;
    double gpu = -1.0;
    double vram = -1.0;
};

class ProcessMonitor {
#ifdef _WIN32
    PDH_HQUERY gpu_query_{};
    PDH_HCOUNTER gpu_counter_{};
    std::vector<IDXGIAdapter3 *> adapters_;

    std::chrono::steady_clock::time_point cpu_last_sample_{};
    ULONGLONG previous_cpu_time_{};
    bool has_cpu_sample_ = false;

    static ULONGLONG fileTimeValue(const FILETIME &time) {
        ULARGE_INTEGER value{};
        value.LowPart = time.dwLowDateTime;
        value.HighPart = time.dwHighDateTime;
        return value.QuadPart;
    }

    bool readCpuTime(ULONGLONG &value) const {
        FILETIME creation{}, exit{}, kernel{}, user{};
        if (!GetProcessTimes(GetCurrentProcess(), &creation, &exit, &kernel, &user))
            return false;

        value = fileTimeValue(kernel) + fileTimeValue(user);
        return true;
    }

    void initGpuCounter() {
        if (PdhOpenQueryW(nullptr, 0, &gpu_query_) != ERROR_SUCCESS)
            return;

        if (PdhAddEnglishCounterW(
                gpu_query_,
                L"\\GPU Engine(*)\\Utilization Percentage",
                0,
                &gpu_counter_) != ERROR_SUCCESS) {
            PdhCloseQuery(gpu_query_);
            gpu_query_ = nullptr;
            gpu_counter_ = nullptr;
            return;
        }

        PdhCollectQueryData(gpu_query_);
    }

    void initAdapters() {
        IDXGIFactory1 *factory = nullptr;
        if (FAILED(CreateDXGIFactory1(
                __uuidof(IDXGIFactory1),
                reinterpret_cast<void **>(&factory))))
            return;

        for (UINT i = 0;; i++) {
            IDXGIAdapter1 *adapter = nullptr;
            const HRESULT result = factory->EnumAdapters1(i, &adapter);
            if (result == DXGI_ERROR_NOT_FOUND)
                break;
            if (FAILED(result) || !adapter)
                continue;

            IDXGIAdapter3 *adapter3 = nullptr;
            if (SUCCEEDED(adapter->QueryInterface(
                    __uuidof(IDXGIAdapter3),
                    reinterpret_cast<void **>(&adapter3)))) {
                adapters_.push_back(adapter3);
            }

            adapter->Release();
        }

        factory->Release();
    }

    double readCpu() {
        ULONGLONG current_cpu_time{};
        const auto now = std::chrono::steady_clock::now();
        const double elapsed_ms = std::chrono::duration<double, std::milli>(
            now - cpu_last_sample_).count();
        cpu_last_sample_ = now;

        if (!readCpuTime(current_cpu_time))
            return -1.0;

        if (!has_cpu_sample_) {
            previous_cpu_time_ = current_cpu_time;
            has_cpu_sample_ = true;
            return -1.0;
        }

        const ULONGLONG delta = current_cpu_time - previous_cpu_time_;
        previous_cpu_time_ = current_cpu_time;

        if (elapsed_ms <= 0)
            return -1.0;

        const DWORD processor_count = GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
        if (processor_count == 0)
            return -1.0;

        const double elapsed_100ns = static_cast<double>(elapsed_ms) * 10000.0;
        const double value = static_cast<double>(delta) * 100.0 /
                             (elapsed_100ns * static_cast<double>(processor_count));
        return std::clamp(value, 0.0, 100.0);
    }

    double readRam() const {
        PROCESS_MEMORY_COUNTERS_EX memory{};
        memory.cb = sizeof(memory);

        if (!GetProcessMemoryInfo(
                GetCurrentProcess(),
                reinterpret_cast<PPROCESS_MEMORY_COUNTERS>(&memory),
                sizeof(memory)))
            return -1.0;

        return static_cast<double>(memory.WorkingSetSize) / (1024.0 * 1024.0);
    }

    static bool isCurrentProcessInstance(const wchar_t *name, DWORD pid) {
        if (!name || std::wcsncmp(name, L"pid_", 4) != 0)
            return false;

        wchar_t *end = nullptr;
        const unsigned long instance_pid = std::wcstoul(name + 4, &end, 10);
        return end != name + 4 && *end == L'_' && instance_pid == pid;
    }

    double readGpu() {
        if (!gpu_query_ || !gpu_counter_ || PdhCollectQueryData(gpu_query_) != ERROR_SUCCESS)
            return -1.0;

        DWORD buffer_size = 0;
        DWORD item_count = 0;
        const PDH_STATUS size_result = PdhGetFormattedCounterArrayW(
            gpu_counter_, PDH_FMT_DOUBLE, &buffer_size, &item_count, nullptr);
        if (size_result != PDH_MORE_DATA || buffer_size == 0)
            return -1.0;

        std::vector<unsigned char> buffer(buffer_size);
        auto *items = reinterpret_cast<PDH_FMT_COUNTERVALUE_ITEM_W *>(buffer.data());
        if (PdhGetFormattedCounterArrayW(
                gpu_counter_, PDH_FMT_DOUBLE, &buffer_size, &item_count, items) != ERROR_SUCCESS)
            return -1.0;

        const DWORD pid = GetCurrentProcessId();
        double result = -1.0;
        for (DWORD i = 0; i < item_count; i++) {
            if (!isCurrentProcessInstance(items[i].szName, pid))
                continue;

            const auto &value = items[i].FmtValue;
            if (value.CStatus != PDH_CSTATUS_VALID_DATA &&
                value.CStatus != PDH_CSTATUS_NEW_DATA)
                continue;

            if (std::isfinite(value.doubleValue))
                result = std::max(result, value.doubleValue);
        }

        if (result < 0.0)
            return -1.0;
        return std::clamp(result, 0.0, 100.0);
    }

    double readVram() const {
        double usage = 0.0;
        bool available = false;

        for (auto *adapter : adapters_) {
            DXGI_QUERY_VIDEO_MEMORY_INFO info{};
            if (SUCCEEDED(adapter->QueryVideoMemoryInfo(
                    0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &info))) {
                usage += static_cast<double>(info.CurrentUsage);
                available = true;
            }
        }

        if (!available)
            return -1.0;
        return usage / (1024.0 * 1024.0);
    }
#endif

public:
    ProcessMonitor() {
#ifdef _WIN32
        cpu_last_sample_ = std::chrono::steady_clock::now();
        has_cpu_sample_ = readCpuTime(previous_cpu_time_);
        initGpuCounter();
        initAdapters();
#endif
    }

    ~ProcessMonitor() {
#ifdef _WIN32
        for (auto *adapter : adapters_)
            adapter->Release();

        if (gpu_query_)
            PdhCloseQuery(gpu_query_);
#endif
    }

    ProcessMonitor(const ProcessMonitor &) = delete;
    ProcessMonitor &operator=(const ProcessMonitor &) = delete;

    ProcessMetrics sample() {
        ProcessMetrics result;
#ifdef _WIN32
        result.cpu = readCpu();
        result.ram = readRam();
        result.gpu = readGpu();
        result.vram = readVram();
#endif
        return result;
    }
};
