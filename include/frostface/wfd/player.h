// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Fernando Sahmkow. All rights reserved.

#pragma once

/**
 * @file player.h
 * @brief Playing a face in real time (docs/WFD_DESIGN.md §3): a line on a rig,
 * its overlays, the ramp, the bones' blend factors and the layers, tick by
 * tick, at the times a host gives.
 *
 * The host owns the clock, the voice, the body's animation and the model's
 * bones. Each tick it gives the line's time, and the player writes into
 * buffers the host owns what the face gives:
 * - each control's value;
 * - each bone's local transform, and the factor g that blends it over the
 *   body's (§3.8), which the host applies with blendTrs() or blendMatrix()
 *   by the rig's `playback.space`, and then recomposes its hierarchy as
 *   `playback.descendants` says;
 * - each layer's weight, and whether it plays (§3.11).
 *
 * How it divides the work:
 * - A FaceRig is a rig made ready once. It is read-only: actors and threads
 *   share one.
 * - A FacePlayer plays one line at a time for one actor. Starting a line
 *   finds its overlays and does every piece of work that depends only on the
 *   rig and the lines. tick() allocates nothing.
 *
 * In a rig whose playback `keepsHeldValues`, Warcraft III's, what one line
 * leaves a control at stays for the lines that follow on the same FacePlayer
 * (§3.7): one kept for as long as its actor shows the face plays a set of
 * lines as the game does. Tick each line at or past its end() once, so that it
 * ends by itself; one that is replaced, cleared or stopped before its end
 * leaves nothing of its own. A new FacePlayer holds nothing.
 *
 * It computes in `f32`. A test checks it against the library's `f64`
 * reference over every shipped rig and line (README.md states the
 * tolerances).
 *
 * @code
 * wfd::FaceRig rig(*document.rig);
 * wfd::FacePlayer player(rig);
 * const wfd::Document* documents[] = {&sets, &document}; // the rig's document last
 * if (player.start("Default", "Hello", {documents})) {
 *     // Start the voice when the line reaches player.voiceStart().
 *     std::vector<wfd::BoneFrame> bones(rig.boneCount());
 *     wfd::TickStatus status = player.tick(t, {.bones = bones});
 * }
 * @endcode
 */

#include <memory>
#include <span>
#include <string_view>

#include <frostface/common_types.h>
#include <frostface/wfd/document.h>
#include <frostface/wfd/types.h>

namespace frostface::wfd {

// ============================================================================
// Finding a Line (§3.9)
// ============================================================================

/// The documents a player finds lines in.
struct Library {
    /// Line documents in the host's order, then the rig's document last. The
    /// first group of a name is the one; a line is looked for in it only.
    std::span<const Document* const> documents;
    /// When no group has the name asked for, look in the group named
    /// `Default` instead: StarCraft II's rule (§8.1). Warcraft III has none.
    bool defaultFallback = false;
};

/// The line @p line of group @p group (§3.9), or null when there is none.
const Line* findLine(const Library& library, std::string_view group, std::string_view line);

// ============================================================================
// Blending a Bone (§3.8)
// ============================================================================

/// @p transform as a matrix, in WFD's order: scaled along the bone's axes,
/// then turned, then moved.
Matrix34 toMatrix(const Transform& transform);

/// The `trs` blend: position and scale lerped, the rotation by a normalised
/// lerp along the shorter arc. At @p g ≤ 0 it is @p body; at g ≥ 1, @p face.
Transform blendTrs(const Transform& body, const Transform& face, f32 g);

/// The `matrix` blend: each element lerped. At @p g ≤ 0 it is @p body; at
/// g ≥ 1, @p face.
///
/// Warcraft III takes the body's local against the parent's frame as the face
/// already left it, writing parents first: G_body[X] · G[parent]⁻¹ with row
/// vectors, where G_body[X] is the body's world matrix of X and G[parent]
/// the parent's world matrix after the face wrote it (§3.8).
Matrix34 blendMatrix(const Matrix34& body, const Matrix34& face, f32 g);

// ============================================================================
// A Rig Made Ready
// ============================================================================

/// A rig made ready to play. It keeps a copy of what it needs, so the Rig it
/// was made from may go. Copies share the prepared data, which never
/// changes: actors and threads share one.
///
/// A rig whose records name missing ones, which validate() reports, plays
/// with those names skipped.
class FaceRig {
public:
    explicit FaceRig(const Rig& rig);

    /// The rig it was made from.
    const Rig& rig() const;

    std::size_t controlCount() const;
    std::size_t boneCount() const;
    std::size_t layerCount() const;

    struct Data;

private:
    friend class FacePlayer;
    std::shared_ptr<const Data> data_;
};

// ============================================================================
// A Player
// ============================================================================

/// A bone as the face leaves it at one tick.
struct BoneFrame {
    /// The face's local transform: relative to the bone's parent in the
    /// model, in the model's axes and units (§3.1).
    Transform local;
    /// g: how far to blend the body's local toward it, in [0, 1]. It is the
    /// bone's weight, times the ramp, times 1 − the model mix, then shaped
    /// (§3.8). 0 leaves the body's.
    f32 blend = 0.0f;
};

/// A layer at one tick (§3.11).
struct LayerFrame {
    /// v: its control's value, times the ramp, times 1 − the model mix.
    f32 weight = 0.0f;
    /// Whether the layer's animation plays: v is above the layer's threshold
    /// and the line has not ended. When it turns off because the line ended,
    /// the animation stops with its own blend out; otherwise at once.
    bool on = false;
};

/// The buffers a tick writes, owned by the caller. Each is empty, when it is
/// not wanted, or holds exactly one entry per record of the rig, in the
/// rig's order.
struct FaceFrame {
    std::span<f32> controls;
    std::span<BoneFrame> bones;
    std::span<LayerFrame> layers;
};

/// What a tick did.
enum class TickStatus : u8 {
    /// The frame holds the face.
    Playing,
    /// The line has ended: the frame holds its last face, with every blend 0
    /// and every layer off.
    Ended,
    /// No line is playing: nothing was written.
    NoLine,
    /// A buffer is neither empty nor the rig's size: nothing was written.
    WrongBuffers,
};

/// Plays one line at a time on a rig, for one actor. The host gives each
/// tick's line time, taken from the voice's position once the voice plays:
/// line time = voiceStart() + the voice's position.
///
/// The line, and the documents its overlays were found in, are borrowed:
/// they must outlive its play.
class FacePlayer {
public:
    explicit FacePlayer(const FaceRig& rig);
    ~FacePlayer();
    FacePlayer(FacePlayer&&) noexcept;
    FacePlayer& operator=(FacePlayer&&) noexcept;
    FacePlayer(const FacePlayer&) = delete;
    FacePlayer& operator=(const FacePlayer&) = delete;

    /// Start @p line. Its overlays are found in @p library now, once (§3.7,
    /// §3.9); one that is not found plays nothing. The stop and the voice's
    /// length are cleared. What the lines before it left held stays, when the
    /// rig's playback `keepsHeldValues`.
    void start(const Line& line, const Library& library = {});

    /// Start the line @p line of group @p group, found in @p library (§3.9).
    /// @return false, with no line playing, when the library has none.
    bool start(std::string_view group, std::string_view line, const Library& library);

    /// Stop playing: tick() then writes nothing. What is held stays for the
    /// next line.
    void clear();

    /// Whether a line is playing, ended or not.
    bool playing() const;

    /// The line's start (§3.10): never after 0.
    f32 lineStart() const;
    /// The line's end (§3.10), before the voice or a stop ends it.
    f32 lineEnd() const;
    /// The line time at which the host starts the voice (§3.12): 0, or the
    /// line's start when the rig's playback says `lineStart`.
    f32 voiceStart() const;
    /// The time at which the line ends (§3.8): the line's end, or earlier by
    /// the voice's end or a stop.
    f32 end() const;

    /// The voice's length in seconds, when the host knows it. 0 is unknown:
    /// the line's `audioLength` serves (§3.12).
    void setVoiceLength(f32 seconds);

    /// Stop the line at line time @p t (§3.8): it fades out over the fade
    /// out from @p t, or ends at once, as the rig's `stopFade` says. The
    /// earliest stop holds.
    void stop(f32 t);

    /// The face at line time @p t, written into @p frame.
    TickStatus tick(f32 t, const FaceFrame& frame);

    struct State;

private:
    std::unique_ptr<State> state_;
};

} // namespace frostface::wfd
