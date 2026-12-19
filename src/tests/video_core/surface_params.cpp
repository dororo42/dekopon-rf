// Copyright 2026 Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv3 or any later version
// Refer to the LICENSE.txt file included.

#include <limits>

#include <catch2/catch_test_macros.hpp>
#include "video_core/rasterizer_cache/surface_params.h"

using VideoCore::PixelFormat;
using VideoCore::SurfaceParams;
using VideoCore::SurfaceType;

namespace {

SurfaceParams MakeTiledSurface(PAddr addr, u32 width, u32 height, PixelFormat format,
                               u32 levels = 1) {
    SurfaceParams params{};
    params.addr = addr;
    params.width = width;
    params.stride = width;
    params.height = height;
    params.levels = levels;
    params.is_tiled = true;
    params.pixel_format = format;
    params.UpdateParams();
    return params;
}

} // namespace

TEST_CASE("SurfaceParams::TrySplitTiledTexCopy decomposes tile-aligned row-unaligned copies",
          "[video_core]") {
    // Mario Kart 7 Neo Bowser City: RGB565 256x416 tiled @ 0x180F8000, copy 131072
    // bytes (256x256) from 0x18102F80 (+0xAF80 = 10 tile rows + 31 tiles).
    const SurfaceParams src = MakeTiledSurface(0x180F8000, 256, 416, PixelFormat::RGB565);

    const auto split = src.TrySplitTiledTexCopy(0x18102F80, 131072);
    REQUIRE(split.has_value());
    CHECK(split->level == 0);
    CHECK(split->copy_width == 256);
    CHECK(split->copy_height == 256);
    CHECK(split->dst_left_width == 8);
    CHECK(split->src_left_strip == Common::Rectangle<u32>{248, 336, 256, 80});
    CHECK(split->src_right_strip == Common::Rectangle<u32>{0, 328, 248, 72});

    // Exhaustive tile-by-tile bijection for every (dx, dy) in the 32x32 destination tiles.
    constexpr u32 STRIDE_TILES = 32;
    constexpr u32 COPY_ROWS = 32;
    constexpr u32 START_TILE = (0x18102F80 - 0x180F8000) / 128; // 351 = 10*32 + 31
    for (u32 dy = 0; dy < COPY_ROWS; ++dy) {
        for (u32 dx = 0; dx < STRIDE_TILES; ++dx) {
            const u32 expected_src_tile = START_TILE + dy * STRIDE_TILES + dx;
            const u32 dst_x = dx * 8;
            u32 src_x = 0;
            u32 src_y_top_down = 0;
            if (dst_x < split->dst_left_width) {
                src_x = split->src_left_strip.left + dst_x;
                src_y_top_down = (src.height - split->src_left_strip.top) + dy * 8;
            } else {
                src_x = split->src_right_strip.left + (dst_x - split->dst_left_width);
                src_y_top_down = (src.height - split->src_right_strip.top) + dy * 8;
            }
            const u32 actual_src_tile = (src_y_top_down / 8) * STRIDE_TILES + (src_x / 8);
            REQUIRE(actual_src_tile == expected_src_tile);
        }
    }

    // Strips must tile the destination without overlap or gap.
    CHECK(split->src_left_strip.GetWidth() + split->src_right_strip.GetWidth() ==
          split->copy_width);
    CHECK(split->src_left_strip.GetHeight() == split->copy_height);
    CHECK(split->src_right_strip.GetHeight() == split->copy_height);
}

TEST_CASE("SurfaceParams::TrySplitTiledTexCopy handles RGBA8 mid-row split", "[video_core]") {
    const SurfaceParams rgba = MakeTiledSurface(0x18000000, 256, 256, PixelFormat::RGBA8);
    constexpr u32 RGBA_TILE = 256;
    constexpr u32 RGBA_ROW = 32 * RGBA_TILE;
    const auto mid = rgba.TrySplitTiledTexCopy(rgba.addr + 3 * RGBA_ROW + 12 * RGBA_TILE,
                                                8 * RGBA_ROW);
    REQUIRE(mid.has_value());
    CHECK(mid->dst_left_width == (32 - 12) * 8);
    CHECK(mid->src_left_strip == Common::Rectangle<u32>{96, 256 - 24, 256, 256 - 88});
    CHECK(mid->src_right_strip == Common::Rectangle<u32>{0, 256 - 32, 96, 256 - 96});
}

TEST_CASE("SurfaceParams::TrySplitTiledTexCopy rejects unsupported copies", "[video_core]") {
    const SurfaceParams src = MakeTiledSurface(0x180F8000, 256, 416, PixelFormat::RGB565);

    // Already tile-row aligned: normal CanTexCopy path handles it.
    CHECK_FALSE(src.TrySplitTiledTexCopy(0x18102000, 131072).has_value());
    // Not 8x8-tile aligned (+16 bytes).
    CHECK_FALSE(src.TrySplitTiledTexCopy(0x18102F90, 131072).has_value());
    // Size not a whole multiple of tile rows.
    CHECK_FALSE(src.TrySplitTiledTexCopy(0x18102F80, 131072 - 128).has_value());
    // Out of bounds.
    CHECK_FALSE(src.TrySplitTiledTexCopy(0x18102F80, 200000).has_value());
    // Zero size.
    CHECK_FALSE(src.TrySplitTiledTexCopy(0x18102F80, 0).has_value());
    // Copy starts before the surface.
    CHECK_FALSE(src.TrySplitTiledTexCopy(0x180F7F80, 131072).has_value());
    // Address/length near integer limits must be rejected without wrapping.
    CHECK_FALSE(src.TrySplitTiledTexCopy(src.end - 128, std::numeric_limits<u32>::max())
                    .has_value());

    SurfaceParams linear = src;
    linear.is_tiled = false;
    linear.UpdateParams();
    CHECK_FALSE(linear.TrySplitTiledTexCopy(0x18102F80, 131072).has_value());

    SurfaceParams fill = src;
    fill.type = SurfaceType::Fill;
    CHECK_FALSE(fill.TrySplitTiledTexCopy(0x18102F80, 131072).has_value());

    SurfaceParams invalid_format = src;
    invalid_format.pixel_format = PixelFormat::Invalid;
    CHECK_FALSE(invalid_format.TrySplitTiledTexCopy(0x18102F80, 131072).has_value());

    SurfaceParams wrong_stride = src;
    wrong_stride.stride = 512;
    CHECK_FALSE(wrong_stride.TrySplitTiledTexCopy(0x18102F80, 131072).has_value());

    // Below the minimum 16x16 mip size.
    const SurfaceParams tiny = MakeTiledSurface(0x18000000, 8, 16, PixelFormat::RGB565);
    CHECK_FALSE(tiny.TrySplitTiledTexCopy(tiny.addr + 128, 1024).has_value());
}

TEST_CASE("SurfaceParams::TrySplitTiledTexCopy rejects intervals crossing mip levels",
          "[video_core]") {
    // Level 0 is 256x256 RGB565 tiled = 131072 bytes; level 1 starts at addr+131072.
    const SurfaceParams mip = MakeTiledSurface(0x18000000, 256, 256, PixelFormat::RGB565, 2);
    const PAddr crossing = mip.addr + 31 * 4096 + 128;
    CHECK(mip.TrySplitTiledTexCopy(crossing, 8192).has_value() == false);
}
