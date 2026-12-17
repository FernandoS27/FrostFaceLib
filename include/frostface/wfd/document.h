// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Fernando Sahmkow. All rights reserved.

#pragma once

/**
 * @file document.h
 * @brief The WFD document: a rig, line groups, or both (docs/WFD_DESIGN.md §2).
 *
 * Conventions (§2):
 * - Names are UTF-8 and compare exactly, case included. No string holds a 0 byte.
 * - Records in the rig name each other by their index in the rig's lists.
 *   Lines name what they drive by name, because a line lives in a different
 *   file from its rig.
 * - Times are seconds. A line's time 0 is the start of its audio.
 * - Every field's initializer is its default in the design.
 */

#include <array>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <frostface/common_types.h>
#include <frostface/wfd/types.h>

namespace frostface::wfd {

// ============================================================================
// Native Blocks (§7)
// ============================================================================

/// What the game a record came from stores that the common layer does not
/// model, so that the game file comes back byte for byte. Defined inside the
/// library: only its game readers and writers look inside.
struct NativeBlock;

/// A record's native block, or none. Opaque: copies share the block, which
/// never changes once made. Editing a record's common data is noticed on
/// export, so a stale block is never written over the edit (§7).
class Native {
public:
    Native() = default;

    /// Whether the record carries a block.
    bool has() const noexcept {
        return block_ != nullptr;
    }
    explicit operator bool() const noexcept {
        return has();
    }

    /// Drop the block, as a conversion to the other game does.
    void reset() noexcept {
        block_.reset();
    }

    /// Blocks compare by what they hold, not by identity.
    bool operator==(const Native& other) const noexcept;

private:
    friend struct NativeAccess;
    std::shared_ptr<const NativeBlock> block_;
};

// ============================================================================
// Curves (§2.4, §3.2)
// ============================================================================

/// One key of a curve. Slopes are per second.
struct Key {
    f32 time = 0.0f;
    f32 value = 0.0f;
    f32 slopeIn = 0.0f;
    f32 slopeOut = 0.0f;

    bool operator==(const Key&) const = default;
};

// ============================================================================
// Rig (§2.2)
// ============================================================================

/// A bone's transform relative to its parent in the model, in the model's axes
/// and units (§3.1).
struct Transform {
    Vec3 position;
    Quat rotation;
    Vec3 scale{1.0f, 1.0f, 1.0f};

    bool operator==(const Transform&) const = default;
};

/// A frame as a matrix: the images of its own x, y and z axes, and its
/// position, in the frame it lies in: its parent's, or the model's space. A
/// point p of the frame is at p.x · x + p.y · y + p.z · z + position there.
///
/// With row vectors, as Warcraft III multiplies, its rows are x, y, z and
/// position; with column vectors, its columns.
struct Matrix34 {
    Vec3 x{1.0f, 0.0f, 0.0f};
    Vec3 y{0.0f, 1.0f, 0.0f};
    Vec3 z{0.0f, 0.0f, 1.0f};
    Vec3 position;

    bool operator==(const Matrix34&) const = default;
};

/// A bone of the model that the face moves.
struct Bone {
    std::string name;                 ///< The model bone it binds to
    Transform rest;                   ///< What the face writes when no pose is on
    f32 weight = 1.0f;                ///< The face's share of this bone's final transform
    std::optional<u32> weightControl; ///< When set, that control's value is the weight
    Native native;

    bool operator==(const Bone&) const = default;
};

/// The stored flags and parameter slots of an input whose function this
/// version does not know (§3.3, §5.6), kept so that a rewrite gives them back.
struct RawParameters {
    u8 flags = 0;
    std::array<f32, 4> slots{};

    bool operator==(const RawParameters&) const = default;
};

/// A value read from an earlier control through a function (§3.3). Each
/// function reads only its own parameters; the others keep their defaults.
struct Input {
    u32 from = 0; ///< Index of the control read: always an earlier one
    Function function = Function::Linear;

    f32 scale = 1.0f;                                     ///< Linear, Power
    f32 offset = 0.0f;                                    ///< Linear
    f32 exponent = 2.0f;                                  ///< Power
    bool even = false;                                    ///< Power
    f32 floor = -std::numeric_limits<f32>::infinity();    ///< Reciprocal
    f32 factor = 1.0f;                                    ///< Suppress
    Interpolation interpolation = Interpolation::Hermite; ///< Remap
    std::vector<Key> keys; ///< Remap: a curve whose times are values of the input

    /// Only for a function past Suppress, which a newer version added.
    RawParameters raw;

    bool operator==(const Input&) const = default;
};

/// A named value, one per tick, animated by curves, driven by inputs, or both.
struct Control {
    std::string name; ///< What curves and maps name
    f32 min = 0.0f;   ///< The value is clamped to [min, max]
    f32 max = 1.0f;
    Combine combine = Combine::Sum;
    CurveMode curveMode = CurveMode::Add;
    std::vector<Input> inputs;
    Native native;

    bool operator==(const Control&) const = default;
};

/// One bone of a pose. The offsets add to the rest; the rotation is relative to
/// it, so the posed rotation is rest ⊗ rotation.
struct PoseBone {
    u32 bone = 0; ///< Index into the rig's bones
    Vec3 position;
    Quat rotation;
    Vec3 scale;

    bool operator==(const PoseBone&) const = default;
};

/// What a control does to the bones at full value. At most one pose per
/// control; a pose may list no bones.
struct Pose {
    u32 control = 0; ///< Index into the rig's controls
    std::vector<PoseBone> bones;

    bool operator==(const Pose&) const = default;
};

/// One of the model's own animations, played while a control is on and
/// weighted by it (§3.11).
struct Layer {
    u32 control = 0; ///< Index into the rig's controls
    f32 threshold = 0.01f;
    std::string animation; ///< The model animation; empty is the control's own name

    bool operator==(const Layer&) const = default;
};

/// One row of a map: a vocabulary key reaching a control, scaled by an amount.
struct MapRow {
    std::string key;
    u32 control = 0; ///< Index into the rig's controls
    f32 amount = 1.0f;

    bool operator==(const MapRow&) const = default;
};

/// How one vocabulary reaches the controls (§4).
struct Map {
    std::string vocabulary; ///< `ipa`, `face`, or any other name. Not empty.
    std::vector<MapRow> rows;

    bool operator==(const Map&) const = default;
};

/// How the face's output meets the body's own animation (§2.3, §3.8). The
/// defaults are StarCraft II's values but for modelMix, which names a control.
struct Playback {
    Binding binding = Binding::AvailableBones;
    f32 fadeIn = 0.2f;  ///< Seconds
    f32 fadeOut = 0.2f; ///< Seconds
    Shape shape = Shape::Smooth;
    Space space = Space::Trs;
    bool endsWithAudio = true;
    AudioStart audioStart = AudioStart::Zero;
    FadeInFrom fadeInFrom = FadeInFrom::FirstKey;
    bool stopFade = true;
    std::optional<u32> modelMix; ///< Index of the control that mixes the face out
    Descendants descendants = Descendants::Follow;
    /// What a line leaves its controls at stays for the lines that follow on
    /// the same face (§3.7).
    bool keepsHeldValues = false;

    bool operator==(const Playback&) const = default;

    /// The playback @p game uses, whatever a file says. modelMix is left
    /// unset: it names a control of a particular rig.
    static Playback forGame(Game game);
};

/// The rig that moves a model's face bones. Always for one model (§3.1).
struct Rig {
    std::string name;  ///< The character
    std::string model; ///< The model file the rig is for. Informative.
    std::vector<Bone> bones;
    std::vector<Control> controls; ///< In evaluation order (§3.3)
    std::vector<Pose> poses;       ///< In composition order (§3.4)
    std::vector<Layer> layers;
    std::vector<Map> maps; ///< At most one per vocabulary
    Playback playback;
    Native native;

    bool operator==(const Rig&) const = default;
};

// ============================================================================
// Line Groups (§2.4)
// ============================================================================

/// Per-line fades, overriding the rig's playback fades.
struct Fades {
    f32 fadeIn = 0.0f;
    f32 fadeOut = 0.0f;

    bool operator==(const Fades&) const = default;
};

/// A curve: one control's animation, or one vocabulary key's.
struct Curve {
    std::string target;     ///< A control's name, or a key of `vocabulary`
    std::string vocabulary; ///< Empty for a rig control (§4)
    Interpolation interpolation = Interpolation::Hermite;
    Owner owner = Owner::Authored;
    std::vector<Key> keys; ///< In time order; keys sharing a time make a step

    bool operator==(const Curve&) const = default;
};

/// Overrides a bone's weight while a line plays.
struct BoneWeight {
    std::string bone;
    f32 weight = 1.0f;

    bool operator==(const BoneWeight&) const = default;
};

/// Another line, played over this one (§3.7).
struct Overlay {
    std::string group;
    std::string line;
    f32 start = 0.0f;    ///< When, in this line's time
    f32 strength = 1.0f; ///< Scales what its curves give
    f32 speed = 1.0f;    ///< Its time runs this many times as fast
    f32 blendIn = 0.0f;  ///< Seconds of its own time
    f32 blendOut = 0.0f; ///< Seconds of its own time
    bool hold = false;   ///< At its end, the controls it reaches keep its last values
    Native native;

    bool operator==(const Overlay&) const = default;
};

/// A phoneme confidence that is not known.
constexpr u8 CONFIDENCE_UNKNOWN = 255;

/// What was said, and when. Phonemes are in time order and do not overlap.
struct Phoneme {
    std::string symbol; ///< IPA, in the one spelling of §4.1, or `<sil>`
    f32 start = 0.0f;
    f32 end = 0.0f;
    u8 confidence = CONFIDENCE_UNKNOWN; ///< A percentage, 0 to 100

    bool operator==(const Phoneme&) const = default;
};

/// A word, spanning phonemes first to last, so its times are theirs.
struct Word {
    std::string text;
    u32 first = 0; ///< Index into the line's phonemes
    u32 last = 0;  ///< Index into the line's phonemes

    bool operator==(const Word&) const = default;
};

/// A voice line's animation.
struct Line {
    std::string name;
    std::string audio;      ///< The voice line's audio file. Informative.
    f32 audioLength = 0.0f; ///< Seconds; 0 is unknown (§3.12)
    std::string language;   ///< BCP 47 tag (`en-US`). Informative.
    f32 frameRate = 0.0f;   ///< A hint for editors; 0 is none
    std::optional<Fades> fades;
    std::vector<Curve> curves;
    std::vector<BoneWeight> boneWeights;
    std::vector<Overlay> overlays;
    std::vector<Phoneme> phonemes;
    std::vector<Word> words;
    std::string generator; ///< What made the generated curves
    Native native;

    bool operator==(const Line&) const = default;
};

/// A named set of lines. A player finds a line by its group's name and its own.
struct Group {
    std::string name;
    std::vector<Line> lines;
    Native native;

    bool operator==(const Group&) const = default;
};

// ============================================================================
// Document (§2.1)
// ============================================================================

/// A chunk of a `.wfd` file whose tag this library does not know, kept so a
/// rewrite puts it back in its own slot (§5.9).
struct UnknownChunk {
    u32 slot = 0;
    u32 tag = 0;
    u16 version = 0;
    u16 stride = 0;
    u32 count = 0;
    std::vector<u8> bytes;

    bool operator==(const UnknownChunk&) const = default;
};

/// A WFD document: a rig, line groups, or both.
struct Document {
    std::string generator; ///< The tool that wrote the file. Informative.
    std::optional<Rig> rig;
    std::vector<Group> groups;
    std::string rigName; ///< Without a rig: the rig its lines were made for. Informative.
    Native native;

    /// Chunks read and not understood (§5.9).
    std::vector<UnknownChunk> unknownChunks;
    /// The text chunk as read, kept while unknownChunks hold offsets into it (§5.7).
    std::vector<u8> text;

    bool operator==(const Document&) const = default;
};

} // namespace frostface::wfd
