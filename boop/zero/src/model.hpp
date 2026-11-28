#pragma once
#include "board.hpp"
#include <algorithm>
#include <cmath>
#include <random>
#include <stdexcept>

// Rotation/reflection-invariant inputs keep small self-play runs sample efficient.
inline constexpr int inputs = 12, hidden = 10;
using Features = std::array<float, inputs>;
inline Features features(const Board &b) {
    constexpr Bits inner = 0x1e1e1e1e00ULL, center = 0x0c0c0000ULL;
    Bits free = bed & ~(b.me.pieces() | b.them.pieces());
    Features f{};
    auto add = [&](const Side &s, int sign) {
        int cp = count(s.cats);
        f[0] += float(sign * (s.hand + cp));
        f[1] += float(sign * cp);
        f[2] += float(sign * count(s.cats & inner));
        f[3] += float(sign * count(s.cats & center));
        f[4] += float(sign * count(s.kittens));
        f[5] += float(sign * count(s.kittens & inner));
        f[6] += float(sign * count(s.kittens & center));
        for (int d : axes) {
            Bits usable = bed & (bed >> d) & (bed >> (2 * d));
            auto pairs = [&](Bits pieces) {
                Bits adjacent = pieces & (pieces >> d);
                return count(usable & ((adjacent & (free >> (2 * d))) | (free & (adjacent >> d))));
            };
            auto gaps = [&](Bits pieces) {
                return count(usable & (pieces & (free >> d) & (pieces >> (2 * d))));
            };
            int cat_pairs = pairs(s.cats), cat_gaps = gaps(s.cats);
            f[7] += float(sign * cat_pairs);
            f[8] += float(sign * cat_gaps);
            f[9] += float(sign * (pairs(s.pieces()) - cat_pairs));
            f[10] += float(sign * (gaps(s.pieces()) - cat_gaps));
        }
        f[11] += float(sign * (s.hand > 0 && cp >= 2));
    };
    add(b.me, 1);
    add(b.them, -1);
    return f;
}
// A material and pattern prior supplies the starting point for both heads.
inline float positional(const Features &f) {
    constexpr Features weights{.52f, .07f, .17f, .15f, .10f, .17f,
                               .12f, .20f, .18f, .08f, .08f, .12f};
    float v = 0;
    for (int i = 0; i < inputs; ++i)
        v += f[i] * weights[i];
    return v;
}
struct Activation {
    std::array<float, hidden> h;
    float value, policy;
};
struct Net {
    using Weights = std::array<float, inputs * hidden + 3 * hidden + 2>;
    std::array<Features, hidden> w{};
    std::array<float, hidden> bias{}, value_w{}, policy_w{};
    float value_b{}, policy_b{};
    explicit Net(const Weights &weights) {
        auto it = weights.begin();
        each([&](float &x) { x = *it++; });
    }
    explicit Net(unsigned seed = 1) {
        std::mt19937 rng(seed);
        std::normal_distribution<float> norm(0, .21f);
        for (auto &row : w)
            for (float &x : row)
                x = norm(rng);
        for (int j = 0; j < hidden; ++j) {
            bias[j] = norm(rng);
            value_w[j] = .03f * norm(rng);
            policy_w[j] = .03f * norm(rng);
        }
    }
    Activation predict(const Features &f) const {
        float base = positional(f);
        Activation a{{}, base + value_b, -2.25f * base + policy_b};
        for (int j = 0; j < hidden; ++j) {
            float z = bias[j];
            for (int i = 0; i < inputs; ++i)
                z += w[j][i] * f[i] * .35f;
            a.h[j] = std::max(0.f, z);
            a.value += value_w[j] * a.h[j];
            a.policy += policy_w[j] * a.h[j];
        }
        return a;
    }
    void update(const Features &f, const Activation &a, float dv, float dp, float lr) {
        for (int j = 0; j < hidden; ++j) {
            float dz = a.h[j] > 0 ? (dv * value_w[j] + dp * policy_w[j]) : 0;
            for (int i = 0; i < inputs; ++i)
                w[j][i] -= lr * dz * f[i] * .35f;
            bias[j] -= lr * dz;
            value_w[j] -= lr * dv * a.h[j];
            policy_w[j] -= lr * dp * a.h[j];
        }
        value_b -= lr * dv;
        policy_b -= lr * dp;
    }
    template <class F> void each(F use) {
        for (auto &r : w)
            for (auto &x : r)
                use(x);
        for (auto &x : bias)
            use(x);
        for (auto &x : value_w)
            use(x);
        for (auto &x : policy_w)
            use(x);
        use(value_b);
        use(policy_b);
    }
    void save(const std::string &path);
    void load(const std::string &path);
};
