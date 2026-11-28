#pragma once
#include <array>
#include <bit>
#include <cstdint>
#include <string>
#include <vector>

using Bits = std::uint64_t;
inline constexpr Bits bed = 0x3f3f3f3f3f3fULL;
inline constexpr std::array<int, 4> axes{1, 7, 8, 9};
inline constexpr Bits bit(int i) {
    return Bits{1} << i;
}
inline int count(Bits b) {
    return std::popcount(b);
}
inline int square(int i) {
    return i / 6 * 8 + i % 6;
}
inline int cell(int i) {
    return i / 8 * 6 + i % 8;
}
inline int take(Bits &b) {
    int i = std::countr_zero(b);
    b &= b - 1;
    return i;
}

struct Side {
    Bits kittens{}, cats{};
    int hand{}; // Adult cats in reserve. Each side always owns eight pieces.
    Bits pieces() const { return kittens | cats; }
    int kitten_hand() const { return 8 - hand - count(pieces()); }
    bool operator==(const Side &) const = default;
};
struct Board {
    Side me{}, them{}; // Relative to the player to move.
    bool operator==(const Board &) const = default;
};
struct Move {
    int pos{};
    bool adult{};
    Bits removed{};
    bool win{};
    bool operator==(const Move &) const = default;
    std::string key() const {
        std::string s = std::to_string(cell(pos)) + "/" + (adult ? "1/" : "0/");
        for (Bits b = removed; b;) {
            s += std::to_string(cell(take(b)));
            if (b)
                s += ",";
        }
        return s;
    }
};
struct Child {
    Move move;
    Board next;
};

struct Ray {
    Bits from, to;
};
struct Geometry {
    std::array<std::vector<Ray>, 48> rays;
    std::array<Bits, 48> adjacent{};
    Geometry() {
        for (Bits b = bed; b;) {
            int p = take(b);
            for (int dr = -1; dr <= 1; ++dr)
                for (int dc = -1; dc <= 1; ++dc) {
                    if (!dr && !dc)
                        continue;
                    int r = p / 8 + dr, c = p % 8 + dc;
                    if (r < 0 || r >= 6 || c < 0 || c >= 6)
                        continue;
                    Bits from = bit(8 * r + c);
                    adjacent[p] |= from;
                    r += dr;
                    c += dc;
                    Bits to = r < 0 || r >= 6 || c < 0 || c >= 6 ? 0 : bit(8 * r + c);
                    rays[p].push_back({from, to});
                }
        }
    }
};
inline const Geometry geometry;
inline bool triple(Bits b) {
    for (int d : axes)
        if (b & (b >> d) & (b >> (2 * d)))
            return true;
    return false;
}
inline void push(Side &side, Bits from, Bits to) {
    if (side.kittens & from)
        side.kittens ^= from | to;
    else if (side.cats & from) {
        side.cats ^= from | to;
        if (!to)
            ++side.hand;
    }
}
inline Board place(const Board &s, int p, bool adult, Bits occupied) {
    Board t = s;
    if (adult) {
        t.me.cats |= bit(p);
        --t.me.hand;
    } else
        t.me.kittens |= bit(p);
    Bits movable = adult ? occupied : s.me.kittens | s.them.kittens;
    if (geometry.adjacent[p] & movable)
        for (auto [from, to] : geometry.rays[p])
            if ((from & movable) && !(to & occupied)) {
                if (from & s.me.pieces())
                    push(t.me, from, to);
                else
                    push(t.them, from, to);
            }
    return t;
}
inline bool won(const Side &s) {
    return triple(s.cats) || count(s.cats) == 8;
}

// A compound move includes the mover's choice of which pieces to graduate.
// Returning false from the visitor ends enumeration early.
template <class Visit> bool children(const Board &s, Visit visit) {
    Bits occupied = s.me.pieces() | s.them.pieces();
    bool kitten = s.me.kitten_hand() > 0;
    const int last_type = s.me.hand > 0 ? 1 : 0;
    for (Bits empty = bed & ~occupied; empty;) {
        int p = take(empty);
        for (int a = kitten ? 0 : 1; a <= last_type; ++a) {
            Board t = place(s, p, a != 0, occupied);
            auto emit = [&](Bits removed, bool win = false) {
                Side mover = t.me;
                mover.kittens &= ~removed;
                mover.cats &= ~removed;
                mover.hand += count(removed);
                return visit(Child{{p, a != 0, removed, win}, {t.them, mover}});
            };
            if (won(t.me)) {
                if (!emit(0, true))
                    return false;
                continue;
            }
            Bits pieces = t.me.pieces();
            bool choice = false;
            for (int d : axes) {
                Bits starts = pieces & (pieces >> d) & (pieces >> (2 * d));
                while (starts) {
                    int i = take(starts);
                    choice = true;
                    if (!emit(bit(i) | bit(i + d) | bit(i + 2 * d)))
                        return false;
                }
            }
            if (count(pieces) == 8) {
                choice = true;
                while (pieces)
                    if (!emit(bit(take(pieces))))
                        return false;
            }
            if (!choice && !emit(0))
                return false;
        }
    }
    return true;
}

// At a search frontier we only need to try placements capable of winning.
inline bool win_in_one(const Board &s) {
    Bits cats = s.me.cats;
    Bits occupied = s.me.pieces() | s.them.pieces();
    bool line = triple(cats);
    if (line && s.me.kitten_hand())
        return true;
    if (!s.me.hand || count(cats) < 2)
        return false;
    Bits near = 0;
    for (int d : axes)
        near |= (cats << d) | (cats >> d) | (cats << (2 * d)) | (cats >> (2 * d));
    Bits empty = bed & ~occupied & (line || count(cats) == 7 ? bed : near);
    while (empty) {
        int p = take(empty);
        Bits after = cats | bit(p);
        if (geometry.adjacent[p] & cats)
            for (auto [from, to] : geometry.rays[p])
                if ((from & cats) && !(to & occupied))
                    after ^= from | to;
        if (triple(after) || count(after) == 8)
            return true;
    }
    return false;
}
