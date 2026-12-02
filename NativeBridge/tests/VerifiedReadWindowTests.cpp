#include "../src/VerifiedReadWindow.h"

#include <cassert>
#include <cstdint>
#include <limits>
#include <vector>

using namespace tryagi::torrent;

int main() {
    // A file starting inside a shared piece must not expose adjacent file bytes.
    const auto window = read_window(3, 20, 2, 14, 8, 4);
    assert(window && window->first_piece == 0 && window->last_piece == 2);
    const auto partial = inspect_read_window(*window, [](int piece) { return piece != 1; });
    assert(partial.verified_prefix == 3);
    assert(partial.missing == std::vector<int>{1});
    const auto complete = inspect_read_window(*window, [](int) { return true; });
    assert(complete.verified_prefix == 14 && complete.missing.empty());
    const auto hole = inspect_read_window(*window, [](int piece) { return piece != 0; });
    assert(hole.verified_prefix == 0 && hole.missing == std::vector<int>{0});

    // Tail and unaligned seek offsets remain file-relative.
    const auto tail = read_window(3, 20, 19, 1, 8, 4);
    assert(tail && tail->first_piece == 2 && tail->last_piece == 2);
    assert(inspect_read_window(*tail, [](int) { return true; }).verified_prefix == 1);
    const auto seek = read_window(0, 32, 9, 12, 8, 4);
    assert(seek && seek->first_piece == 1 && seek->last_piece == 2);
    assert(inspect_read_window(*seek, [](int piece) { return piece == 1; }).verified_prefix == 7);

    assert(!read_window(0, 20, -1, 2, 8, 4));
    assert(!read_window(0, 20, 20, 1, 8, 4));
    assert(!read_window(0, 20, 19, 2, 8, 4));
    assert(!read_window(0, 20, 0, 0, 8, 4));
    assert(!read_window(0, 20, 0, 20, 0, 4));
    assert(!read_window(0, 20, 0, 20, 8, 2));
    assert(!read_window(0, maximum_read_window_bytes + 1, 0, maximum_read_window_bytes + 1, 16384, 128));
    assert(!read_window(0, 1024, 0, 1024, 1, 1024));
    assert(!read_window(std::numeric_limits<std::int64_t>::max() - 5, 20, 0, 1, 8, 4));
}
