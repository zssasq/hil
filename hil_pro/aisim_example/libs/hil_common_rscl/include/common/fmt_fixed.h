#pragma once

#include <fmt/core.h>
#include <atomic>

template <typename T>
struct fmt::formatter<std::atomic<T>> : fmt::formatter<T> {
    template <typename FormatContext>
    auto format(const std::atomic<T>& atomic_val, FormatContext& ctx) const {
        return fmt::formatter<T>::format(atomic_val.load(), ctx);
    }
};
