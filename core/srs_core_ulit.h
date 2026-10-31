#pragma once

#include <string>
#include <chrono>
#include <ctime>
#include <cstdio>
#include <cstring>
#include <random>

inline const char* now_time()
{
    thread_local char buf[32];
    thread_local std::time_t cached_sec = (std::time_t)-1;

    auto tp = std::chrono::system_clock::now();
    auto sec = std::chrono::time_point_cast<std::chrono::seconds>(tp);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(tp - sec);

    std::time_t t = std::chrono::system_clock::to_time_t(sec);
    if (t != cached_sec) {
        std::tm tm{};
        localtime_r(&t, &tm);
        std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tm);
        cached_sec = t;
    }

    snprintf(buf + 19, sizeof(buf) - 19, ".%03lld", (long long)ms.count());
    return buf;
}

inline std::string generate_id(size_t len = 8)
{
    static const char charset[] =
        "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";

    thread_local std::mt19937_64 rng(std::random_device{}());
    std::uniform_int_distribution<size_t> dist(0, sizeof(charset) - 2);

    std::string id;
    id.reserve(len);
    for (size_t i = 0; i < len; i++) {
        id += charset[dist(rng)];
    }
    return id;
}

inline void generate_random_bytes(char* bytes, size_t size)
{
    for (size_t i = 0; i < size; ++i) {
        bytes[i] = static_cast<char>(rand() % 256);
    }
}