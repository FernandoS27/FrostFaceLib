// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Fernando Sahmkow. All rights reserved.

#pragma once

/**
 * @file parser.h
 * @brief WFD document reader, binary (`.wfd`) and JSON (`.wfd.json`)
 *
 * A reader refuses a document that breaks a rule of docs/WFD_DESIGN.md §2.5.
 *
 * Parsing is non-throwing. Issues are collected and can be queried via
 * `hasIssues()` / `getIssues()`; on failure the parse methods return
 * `std::nullopt`. Recoverable findings, such as a chunk newer than this
 * library, are reported as issues while the parse still succeeds.
 */

#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include <frostface/common_types.h>
#include <frostface/wfd/document.h>
#include <frostface/wfd/types.h>

namespace frostface::wfd {

// ============================================================================
// Parser
// ============================================================================

/// Reads a WFD file or byte buffer into a Document.
class Parser {
public:
    Parser();
    ~Parser();

    Parser(const Parser&) = delete;
    Parser& operator=(const Parser&) = delete;

    /// Parse a WFD file from disk. @p filePath is UTF-8; a name ending in
    /// `.json` is read as JSON, any other as binary.
    std::optional<Document> parse(const std::string& filePath);

    /// Parse a WFD byte buffer in @p encoding.
    std::optional<Document> parse(std::span<const u8> buffer, Encoding encoding = Encoding::Binary);

    /// @return true if the last parse produced any issues.
    bool hasIssues() const;

    /// @return accumulated issues from the last parse call.
    const std::vector<std::string>& getIssues() const;

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

} // namespace frostface::wfd
