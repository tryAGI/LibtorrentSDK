#pragma once

#include <cstdint>
#include <limits>
#include <optional>
#include <vector>

namespace tryagi::torrent {

// The window is file-relative; first/last pieces are torrent-relative.
struct ReadWindow {
    std::int64_t start;
    std::int64_t end;
    int first_piece;
    int last_piece;
    std::int64_t piece_size;
};

constexpr std::int64_t maximum_read_window_bytes = 1024 * 1024;
constexpr int maximum_read_window_pieces = 128;

inline std::optional<ReadWindow> read_window(
    std::int64_t file_start, std::int64_t file_size,
    std::int64_t offset, std::int64_t length,
    std::int64_t piece_size, int piece_count
) {
    if (file_start < 0 || file_size <= 0 || offset < 0 || offset >= file_size
        || length <= 0 || length > maximum_read_window_bytes
        || length > file_size - offset || piece_size <= 0 || piece_count <= 0
        || file_start > std::numeric_limits<std::int64_t>::max() - file_size) {
        return std::nullopt;
    }
    const auto start = file_start + offset;
    const auto end = start + length;
    const auto first = start / piece_size;
    const auto last = (end - 1) / piece_size;
    if (last >= piece_count || last - first + 1 > maximum_read_window_pieces) {
        return std::nullopt;
    }
    return ReadWindow{start, end, static_cast<int>(first), static_cast<int>(last), piece_size};
}

struct ReadAvailability {
    std::int64_t verified_prefix = 0;
    std::vector<int> missing;
};

// A later verified piece never bridges an earlier hole in the response.
template <typename HavePiece>
ReadAvailability inspect_read_window(const ReadWindow &window, HavePiece have_piece) {
    ReadAvailability result;
    bool contiguous = true;
    auto cursor = window.start;
    for (int piece = window.first_piece; piece <= window.last_piece; ++piece) {
        const bool available = have_piece(piece);
        if (!available) {
            result.missing.push_back(piece);
            contiguous = false;
        }
        const auto remaining_in_piece = window.piece_size - cursor % window.piece_size;
        const auto length = remaining_in_piece < window.end - cursor
            ? remaining_in_piece : window.end - cursor;
        if (contiguous) result.verified_prefix += length;
        cursor += length;
    }
    return result;
}

} // namespace tryagi::torrent
