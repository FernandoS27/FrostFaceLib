// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Fernando Sahmkow. All rights reserved.

#pragma once

/**
 * @file types.h
 * @brief Enums of the WFD document (docs/WFD_DESIGN.md §2).
 *
 * Each enum's values are its order in the design, from 0: they are what the
 * binary encoding stores (§5.6). A reader keeps a value a newer version added
 * as its number, so a value past an enum's last named one is legal.
 */

#include <frostface/common_types.h>

namespace frostface::wfd {

// ============================================================================
// Games and Encodings
// ============================================================================

/// A game whose face files convert to and from WFD.
enum class Game : u8 {
    Warcraft3,  ///< Warcraft III Reforged
    StarCraft2, ///< StarCraft II
};

/// The two encodings of a WFD document. Either converts to the other with
/// nothing lost (§6).
enum class Encoding : u8 {
    Binary, ///< `.wfd` (§5)
    Json,   ///< `.wfd.json` (§6)
};

// ============================================================================
// Controls and Inputs (§2.2, §3.3)
// ============================================================================

/// How a control folds its inputs.
enum class Combine : u8 {
    Sum,
    Product,
    Max,
    Min,
};

/// How what the lines give a control meets the fold of its inputs.
enum class CurveMode : u8 {
    Add,
    Max,
};

/// What an input does with the value of the control it reads. A function a
/// newer version added is kept, gives 0, and is reported.
enum class Function : u8 {
    Linear,     ///< scale·x + offset
    Power,      ///< scale·sign(x)·|x|^exponent, or scale·|x|^exponent when even
    Reciprocal, ///< 1 / max(x, floor)
    Remap,      ///< A curve read at x
    Suppress,   ///< Not folded: scales the control down (§3.3 step 3)
};

// ============================================================================
// Curves (§2.4, §3.2)
// ============================================================================

/// How a curve, or a `Remap` input, runs between two keys.
enum class Interpolation : u8 {
    Hermite,
    Linear,
};

/// Who made a curve. A generator may replace only its own curves.
enum class Owner : u8 {
    Authored,
    Generated,
};

// ============================================================================
// Playback (§2.3, §3.8)
// ============================================================================

/// Which bones the model must have for the face to play.
enum class Binding : u8 {
    AllBones,       ///< The face plays only if the model has every bone the rig names
    AvailableBones, ///< A missing bone is skipped
};

/// How the fade factor shapes the blend toward the face.
enum class Shape : u8 {
    Linear, ///< g = f
    Smooth, ///< g = 3f² − 2f³
};

/// How the face's transform is blended with the body's.
enum class Space : u8 {
    Matrix, ///< Each element of the two 3×4 local matrices
    Trs,    ///< Position and scale linearly, rotation by a normalised lerp
};

/// When a player starts the voice (§3.12).
enum class AudioStart : u8 {
    Zero,      ///< At line time 0, after the face's pre-roll
    LineStart, ///< With the face, at the line's start
};

/// Where the fade in counts from.
enum class FadeInFrom : u8 {
    Start,    ///< The line's start
    FirstKey, ///< The line's first key
};

/// What the model's other nodes do under a bone the face moves (§3.8).
enum class Descendants : u8 {
    Follow, ///< Every descendant of a bound bone moves with it, bound or not
    Stay,   ///< A node the face does not bind keeps where the body put it
};

} // namespace frostface::wfd
