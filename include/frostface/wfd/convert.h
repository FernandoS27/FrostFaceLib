// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Fernando Sahmkow. All rights reserved.

#pragma once

/**
 * @file convert.h
 * @brief Conversion between the games' face files and WFD (docs/WFD_DESIGN.md §9).
 *
 * The games' files are opaque: they go in and come out as bytes, and WFD is the
 * only model a caller sees. What a game file holds that WFD does not model
 * rides along in the records' native blocks, so an import exported back to
 * the same game comes out byte for byte.
 *
 * Conversions are non-throwing. Each returns a report (§8.2) of what it
 * refused, lost, or wrote to play differently.
 */

#include <optional>
#include <span>
#include <string>
#include <vector>

#include <frostface/common_types.h>
#include <frostface/wfd/document.h>
#include <frostface/wfd/types.h>

namespace frostface::wfd {

// ============================================================================
// Game Files (§1)
// ============================================================================

/// The game files a face converts from and to.
enum class GameFile : u8 {
    Warcraft3Actor,    ///< `.facefx`, `.facefx_ingame`: a rig
    Warcraft3AnimSet,  ///< `.animset`, `.animset_ingame`: one group of lines
    StarCraft2Actor,   ///< `.fxa`: a rig, with its own lines as groups
    StarCraft2AnimSet, ///< `.fxe`: one group holding one line
};

/// Tell a game file's kind from its name's extension, case ignored.
/// @return std::nullopt for a name that is not a game face file.
std::optional<GameFile> gameFileFromPath(const std::string& path);

// ============================================================================
// Reports (§8.2)
// ============================================================================

enum class ReportKind : u8 {
    Refused,          ///< Nothing is written (or read)
    Lost,             ///< Dropped: the target has nowhere to keep it
    PlaysDifferently, ///< Written, but the game plays it otherwise
    KeptNotPlayed,    ///< Stored, and ignored by the game
};

struct ReportEntry {
    ReportKind kind = ReportKind::Refused;
    std::string record;  ///< The record it concerns, e.g. `rig/controls/open`; empty for the file
    std::string message; ///< What happened, in words
};

struct Report {
    std::vector<ReportEntry> entries;

    void add(ReportKind kind, std::string record, std::string message);

    /// @return true if any entry refused the conversion.
    bool refused() const;
};

// ============================================================================
// Into WFD (§9.1)
// ============================================================================

struct ImportResult {
    std::optional<Document> document; ///< None when the file was refused
    Report report;
};

/// Read a game face file into a WFD document.
ImportResult importGameFile(std::span<const u8> bytes, GameFile kind);

/// Read a game face file from disk. @p path is UTF-8; its extension gives its kind.
ImportResult importGameFile(const std::string& path);

/// A group's name and its lines' names.
struct GroupNames {
    std::string name;
    std::vector<std::string> lines; ///< In the group's order

    bool operator==(const GroupNames&) const = default;
};

/// The names a game file holds, as an import of it gives them.
struct GameFileNames {
    GameFile kind = GameFile::Warcraft3Actor;
    /// An actor: its rig's name (`Rig::name`). An animation set: the rig its
    /// lines were made for (`Document::rigName`).
    std::string rigName;
    std::vector<GroupNames> groups; ///< As `Document::groups`, in its order

    bool operator==(const GameFileNames&) const = default;
};

struct PeekResult {
    std::optional<GameFileNames> names; ///< None when the file was refused
    Report report;
};

/// Read only the names a game file holds: its rig's name and its groups' and
/// lines' names, for an index over many files (§9.1). The file is read
/// through as an import reads it, but its keys are skipped and nothing is
/// converted: an animation set takes about a twelfth of an import's time.
/// A file the peek refuses, an import refuses. An import can still refuse a
/// file the peek reads, for its curves or for the rules between records
/// (§2.5); no shipped file is refused.
PeekResult peekGameFile(std::span<const u8> bytes, GameFile kind);

/// Peek at a game face file on disk. @p path is UTF-8; its extension gives its kind.
PeekResult peekGameFile(const std::string& path);

// ============================================================================
// Out of WFD (§9.2)
// ============================================================================

struct ExportOptions {
    /// The rig the document's lines play on, when the document holds no rig of
    /// its own. Portable curves are baked through its maps (§9.2).
    const Rig* rig = nullptr;

    /// Warcraft III: write a rig's groups as animation sets beside its actor,
    /// one file per group, since the game plays only the lines of sets
    /// (§8.1). Each bone a line weights gets its weight control in the actor,
    /// so lines gathered from sets into the rig's document keep their bone
    /// weights. The group `Default` also stays in the actor: a set of that
    /// name is not mounted, and asking for it plays the actor's own (§9.2).
    /// Its set is written only when it holds lines. StarCraft II plays a
    /// rig's groups, and ignores this.
    bool groupsAsSets = false;
};

/// One game file an export wrote.
struct ExportedFile {
    std::string name; ///< File name with its extension, e.g. `Raynor.fxa`
    GameFile kind = GameFile::Warcraft3Actor;
    std::vector<u8> bytes;
};

struct ExportResult {
    std::vector<ExportedFile> files; ///< Empty when the export was refused
    Report report;
};

/// Write a document as @p game's files, split as that game needs: the rig as
/// one actor, and its lines as the game's animation sets (§9.2).
ExportResult exportToGame(const Document& document, Game game, const ExportOptions& options = {});

// ============================================================================
// Another Model (§9.3)
// ============================================================================

/// One bone of the model a rig is for, as it goes into another model: the
/// model another game reads, or the same one after an edit. The model's own
/// conversion gives it, or mapBones() works it out from both models' bones.
/// What a mapping leaves at its default does not change.
struct BoneMapping {
    std::string from; ///< The bone's name in the rig's model
    std::string to;   ///< Its name in the other model
    /// s: what a length in its parent's frame multiplies by: the other
    /// model's over the rig's model's. Below 0 when one of the two frames
    /// mirrors the other.
    f32 unit = 1.0f;
    /// F: the turn from the bone's frame in the rig's model to its frame in
    /// the other model.
    Quat frame;
    /// F_p: the same turn for the bone's parent. For a bone with no parent,
    /// the turn from the one model's axes to the other's. When the bone has
    /// another parent in the other model, it goes from the old parent's
    /// frame to the new one's.
    Quat parentFrame;
    /// o: where the bone's frame in the other model has its origin, in its
    /// frame in the rig's model, for a bone whose own frame moved.
    Vec3 origin{};
    /// o_p: where the old parent's frame has its origin, in the new parent's
    /// frame, for a bone whose parent changed or moved.
    Vec3 parentOrigin{};
    /// k: what the bone's scales multiply by: s over the same factor of the
    /// bone's own frame. 1 when both change alike.
    f32 scale = 1.0f;
    /// False when a frame changed by more than a turn and one scale, so that
    /// the mapping only comes near it.
    bool exact = true;
    /// The bones it hangs from in the rig's model and no longer in the other,
    /// and those it hangs from there and did not before, directly or through
    /// others, by their names in the rig's model. A face that moves one of
    /// them plays differently on this bone.
    std::vector<std::string> left{};
    std::vector<std::string> joined{};

    bool operator==(const BoneMapping&) const = default;
};

/// What a model's conversion tells a rig for that model.
struct BoneMap {
    std::vector<BoneMapping> bones; ///< The other model's bones; at most one per name on each side
    std::string model; ///< The other model's file, for the rig's `model`. Empty keeps it.
};

struct CarryResult {
    std::optional<Document> document; ///< None when the map was refused
    Report report;
};

/// @p document carried to another model through its bone map (§9.3). Each
/// bone takes its name in the other model, and its rest and its poses are
/// turned into that bone's frame: rest′ = F_p⁻¹ · rest · F, with positions
/// times s and then moved by o_p; D′ = F⁻¹ ⊗ D ⊗ F; a position
/// offset′ = s · F_p⁻¹(offset).
///
/// What a game's bone cannot follow exactly is reported as playing
/// differently:
/// - Scales follow F's quarter turns exactly, and otherwise as nearly as one
///   scale per axis can.
/// - A bone whose frame's origin moved (o) is in its place at rest and at
///   each pose's full weight, and near it between, where a pose turns it.
///
/// A rig bone the map does not name is not in the other model: it is
/// dropped, with its place in poses and its weights in lines, and reported
/// lost. Lines' bone weights follow their bones' names. Controls, curves,
/// maps and phonemes do not change. A bone its mapping does not change keeps
/// what its game stored with it, so a document whose model did not change
/// exports to the same bytes.
CarryResult carryToModel(const Document& document, const BoneMap& map);

/// A bone of a model, or another node that bones hang from.
struct ModelNode {
    std::string name;
    std::optional<u32> parent{}; ///< Index into the model's nodes; none at the root
    /// Its frame at rest, in the model's space: the frame the rig's
    /// transforms are in (§3.1), so for Warcraft III the bind pose's.
    Matrix34 frame{};
    /// Its name in the model before the change, when it was renamed since.
    std::string was{};
};

/// What becomes of the face on a bone whose frame at rest moved.
enum class MovedFrames : u8 {
    /// The face stays where it is on the model, and the rig follows the
    /// frames: for a rig made for this model.
    KeepFace,
    /// The rig stays as it is, so the face turns with the bone. Only bones
    /// with another parent are carried.
    KeepRig,
};

/// The bone map from a model as it was, @p before, to the model as it is,
/// @p after, both in one space. A node is the same one when it has its name,
/// or had it (ModelNode::was); where a name occurs twice, the first node has
/// it. A node only @p before has gets no mapping. One only @p after has maps
/// to itself, so a rig that already names it keeps it.
BoneMap mapBones(std::span<const ModelNode> before, std::span<const ModelNode> after,
                 MovedFrames moved = MovedFrames::KeepFace);

} // namespace frostface::wfd
