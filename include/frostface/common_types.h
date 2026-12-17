// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Fernando Sahmkow. All rights reserved.

#pragma once

/**
 * @file common_types.h
 * @brief Fixed-width numeric aliases, small vector types and FourCC helpers
 * shared by every module.
 */

#include <cstdint>

namespace frostface {

// ============================================================================
// Basic Types
// ============================================================================

using u8 = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;

using i8 = std::int8_t;
using i16 = std::int16_t;
using i32 = std::int32_t;
using i64 = std::int64_t;

using f32 = float;
using f64 = double;

// ============================================================================
// Vector Types
// ============================================================================

/// Three `f32`: a position, a scale or an offset.
struct Vec3 {
    f32 x = 0.0f;
    f32 y = 0.0f;
    f32 z = 0.0f;

    bool operator==(const Vec3&) const = default;
};

/// A unit quaternion, stored x, y, z, w. Defaults to the identity.
struct Quat {
    f32 x = 0.0f;
    f32 y = 0.0f;
    f32 z = 0.0f;
    f32 w = 1.0f;

    bool operator==(const Quat&) const = default;
};

// ============================================================================
// FourCC Tags
// ============================================================================

/// Build a little-endian FourCC tag from a 4-character literal, e.g. `makeTag("WOFD")`.
/// The first character lands in the lowest byte, so the tag reads in order in a hex dump.
constexpr u32 makeTag(const char (&tag)[5]) {
    return static_cast<u32>(static_cast<u8>(tag[0])) |
           (static_cast<u32>(static_cast<u8>(tag[1])) << 8) |
           (static_cast<u32>(static_cast<u8>(tag[2])) << 16) |
           (static_cast<u32>(static_cast<u8>(tag[3])) << 24);
}

} // namespace frostface
