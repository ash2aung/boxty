#pragma once
#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>

// TimeStamp, currently work for log
inline std::mutex g_timestamp_mtx;

inline std::string TimeStamp() {
    using clock = std::chrono::system_clock;
    auto tp = clock::now();
    auto t  = clock::to_time_t(tp);
    std::tm tm = *std::localtime(&t);

    std::ostringstream oss;
    oss << "[" << std::put_time(&tm, "%H:%M:%S") << "]";
    return oss.str();
}

#define TIMESTAMP_OUT(msg_stream) \
    do { \
        std::lock_guard<std::mutex> _lk(g_timestamp_mtx); \
        std::cout << TimeStamp() << " " << msg_stream << std::endl; \
    } while (0)
