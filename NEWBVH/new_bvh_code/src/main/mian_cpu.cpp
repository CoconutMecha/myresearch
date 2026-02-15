// ============================================================
// main_cpu.cpp
// 带 CPU & 内存监控的跨平台渲染入口
// Linux / Windows / macOS 自动适配
// ============================================================

#include <iostream>
#include <chrono>
#include <fstream>
#include <cstdlib>
#include <cmath>

// ----------------------
//   Platform headers
// ----------------------

// Linux / macOS
#if defined(__linux__) || defined(__APPLE__)
#include <sys/resource.h>
#include <unistd.h>
#include <string>
#include <fstream>
#endif

// Windows
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#endif


// ============================================================
// 工具方法：跨平台 CPU & 内存信息
// ============================================================

// 获取进程 CPU 使用时间（秒）: user + system
double get_process_cpu_seconds() {

#if defined(__linux__) || defined(__APPLE__)
    struct rusage ru;
    getrusage(RUSAGE_SELF, &ru);
    double ut = ru.ru_utime.tv_sec + ru.ru_utime.tv_usec * 1e-6;
    double st = ru.ru_stime.tv_sec + ru.ru_stime.tv_usec * 1e-6;
    return ut + st;
#endif

#ifdef _WIN32
    FILETIME create, exit, kernel, user;
    if (GetProcessTimes(GetCurrentProcess(), &create, &exit, &kernel, &user)) {
        ULARGE_INTEGER k, u;
        k.LowPart = kernel.dwLowDateTime;
        k.HighPart = kernel.dwHighDateTime;
        u.LowPart = user.dwLowDateTime;
        u.HighPart = user.dwHighDateTime;
        return (k.QuadPart + u.QuadPart) * 1e-7; // 100ns → 秒
    }
    return 0.0;
#endif
}


// 获取当前 RSS（MB）
double get_current_rss_mb() {

#if defined(__linux__)
    std::ifstream f("/proc/self/status");
    std::string key;
    while (f >> key) {
        if (key == "VmRSS:") {
            long kb;
            f >> kb;
            return kb / 1024.0;
        }
        std::string rest;
        std::getline(f, rest);
    }
    return 0.0;
#endif

#ifdef __APPLE__
    mach_task_basic_info info;
    mach_msg_type_number_t count = MACH_TASK_BASIC_INFO_COUNT;
    task_info(mach_task_self(), MACH_TASK_BASIC_INFO, 
              (task_info_t)&info, &count);
    return info.resident_size / 1024.0 / 1024.0;
#endif

#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(),
                             &pmc, sizeof(pmc))) {
        return pmc.WorkingSetSize / 1024.0 / 1024.0;
    }
    return 0.0;
#endif
}


// 获取峰值 RSS（MB）
double get_peak_rss_mb() {

#if defined(__linux__)
    struct rusage ru;
    getrusage(RUSAGE_SELF, &ru);
    return ru.ru_maxrss / 1024.0;
#endif

#ifdef __APPLE__
    // macOS: 最大 RSS 不直接提供
    return get_current_rss_mb();
#endif

#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
        return pmc.PeakWorkingSetSize / 1024.0 / 1024.0;
    }
    return 0.0;
#endif
}



// ============================================================
// ============ 你的原始渲染代码放在这里 =======================
// ============================================================

// 你只需把你的 main() 里面“渲染相关代码”粘贴到下面指定位置。
// CPU/内存监控逻辑我们帮你包好了。

int real_main();   // forward

int main() {
    // ---- 记录开始 wall time、CPU、RSS ----
    auto wall_start = std::chrono::high_resolution_clock::now();
    double cpu_start = get_process_cpu_seconds();
    double rss_start = get_current_rss_mb();

    // =============================
    // 执行你的真实渲染 main()
    // =============================
    int ret = real_main();

    // ---- 记录结束 ----
    auto wall_end = std::chrono::high_resolution_clock::now();
    double cpu_end = get_process_cpu_seconds();
    double rss_end = get_current_rss_mb();
    double rss_peak = get_peak_rss_mb();

    // ---- 输出 ----
    double wall = std::chrono::duration<double>(wall_end - wall_start).count();
    double cpu_used = cpu_end - cpu_start;
    double cpu_percent =
        wall > 0 ? (cpu_used / wall * 100.0) : 0.0;

    std::cout << "\n===== 性能监控结果 =====\n";
    std::cout << "Wall Time           : " << wall << " s\n";
    std::cout << "CPU Time            : " << cpu_used << " s\n";
    std::cout << "CPU Usage Rate      : " << cpu_percent << " %\n";
    std::cout << "RSS Start           : " << rss_start << " MB\n";
    std::cout << "RSS End             : " << rss_end   << " MB\n";
    std::cout << "Peak RSS            : " << rss_peak  << " MB\n";
    std::cout << "=========================\n\n";

    return ret;
}



// ============================================================
//              real_main() = 你的原始 main()
// ============================================================

int real_main() {

    // --------------------------------------------------------
    // <<< 把你的原 main() 内容完整复制到这里即可 >>>
    // 不需要 main() 的外壳，只要填内部内容
    // --------------------------------------------------------

    std::cout << "这里放你原来的 main() 逻辑" << std::endl;

    // TODO: 请把你的渲染代码粘贴进来

    return 0;
}
