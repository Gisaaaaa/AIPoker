#pragma once

#include <bit>
#include <cstdint>
#include <random>

class PCG32 {

public:

    using result_type = std::uint32_t;

    PCG32() {
        std::random_device rd;

        const auto seed = random64(rd);
        const auto stream = random64(rd);

        initialize(seed, stream);
    }

    PCG32(std::uint64_t seed, std::uint64_t stream) noexcept {
        initialize(seed, stream);
    }

    static constexpr result_type(min)() noexcept {
        return 0;
    }

    static constexpr result_type(max)() noexcept {
        return UINT32_MAX;
    }

    result_type operator()() noexcept {

        const std::uint64_t old = state;

        state = old * 6364136223846793005ULL + increment;

        const auto x = static_cast<result_type>(
            ((old >> 18) ^ old) >> 27
            );

        return std::rotr(
            x,
            static_cast<int>(old >> 59)
        );
    }

private:

    std::uint64_t state = 0;
    std::uint64_t increment = 1;

    static std::uint64_t random64(std::random_device& rd) {

        const auto high = static_cast<std::uint64_t>(rd());

        return (high << 32) |
            static_cast<std::uint64_t>(rd());
    }

    void initialize(
        std::uint64_t seed,
        std::uint64_t stream
    ) noexcept {

        state = 0;
        increment = (stream << 1) | 1ULL;

        (*this)();

        state += seed;

        (*this)();
    }
};