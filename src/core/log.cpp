#include "log.h"

#include <windows.h>
#include <chrono>
#include <ctime>
#include <fstream>
#include <mutex>

namespace lit::core::log {

namespace {
    constexpr const char* kPath = R"(C:\Users\Administrator\Desktop\Externals\Roblox\lit\diag.log)";
    std::mutex g_mtx;
}

void line(const std::string& text) {
    std::lock_guard lk(g_mtx);
    std::ofstream f(kPath, std::ios::app);
    if (!f.good()) return;

    const auto now = std::chrono::system_clock::now();
    const auto t = std::chrono::system_clock::to_time_t(now);
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;
    tm tmv{};
    localtime_s(&tmv, &t);
    char ts[32];
    strftime(ts, sizeof(ts), "%H:%M:%S", &tmv);

    f << ts << "." << (ms.count() < 100 ? "0" : "") << (ms.count() < 10 ? "0" : "") << ms.count()
      << " " << text << "\n";
}

}
