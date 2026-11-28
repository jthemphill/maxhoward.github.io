// Report fatal libc++ errors as a WebAssembly trap. This browser module has no stderr.
#define _LIBCPP_VERBOSE_ABORT(...) __builtin_trap()
#include "puct.hpp"
#include <cstdlib>

// The browser module is built without exception support. Failed allocations
// trap at the JS boundary instead of pulling in the C++ exception runtime.
void *operator new(std::size_t size) {
    if (void *p = std::malloc(size ? size : 1))
        return p;
    __builtin_trap();
}
void operator delete(void *p) noexcept { std::free(p); }
void operator delete(void *p, std::size_t) noexcept { std::free(p); }

namespace {
std::array<std::int8_t, 36> cells;
Net::Weights weights;
}

extern "C" {
[[clang::export_name("board_data")]] std::int8_t *board_data() { return cells.data(); }
[[clang::export_name("weight_data")]] float *weight_data() { return weights.data(); }

// Encode the placed square, piece type and up to three graduated squares in one word.
[[clang::export_name("choose_move")]]
int choose_move(int turn, int orange_cats, int gray_cats, int simulations) {
    if ((turn != 0 && turn != 1) || simulations <= 0)
        return -1;
    Board board;
    board.me.hand = turn ? gray_cats : orange_cats;
    board.them.hand = turn ? orange_cats : gray_cats;
    for (int i = 0; i < 36; ++i) {
        const int piece = turn ? -cells[i] : cells[i];
        const auto sq = bit(square(i));
        switch (piece) {
        case 1: board.me.kittens |= sq; break;
        case 2: board.me.cats |= sq; break;
        case -1: board.them.kittens |= sq; break;
        case -2: board.them.cats |= sq; break;
        case 0: break;
        default: return -1;
        }
    }
    for (const auto &side : {board.me, board.them})
        if (side.hand < 0 || side.kitten_hand() < 0 || (!side.hand && !side.kitten_hand()))
            return -1;
    const Net net(weights);
    const auto edges = Puct(net).run(board, simulations);
    const Move move = std::max_element(edges.begin(), edges.end(), [](const auto &a, const auto &b) {
        return a.visits < b.visits;
    })->child.move;
    int code = cell(move.pos) | (int(move.adult) << 6);
    Bits removed = move.removed;
    for (int shift = 7; removed; shift += 6)
        code |= (1 + cell(take(removed))) << shift;
    return code;
}
}
