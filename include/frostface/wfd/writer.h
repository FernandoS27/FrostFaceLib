// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Fernando Sahmkow. All rights reserved.

#pragma once

/**
 * @file writer.h
 * @brief WFD document writer, binary (`.wfd`) and JSON (`.wfd.json`)
 *
 * The same document always gives the same bytes (docs/WFD_DESIGN.md §5.4, §6).
 *
 * jsonSchema() gives the JSON encoding's schema, for editors.
 *
 * Writing is non-throwing. Issues are collected and can be queried via
 * `hasIssues()` / `getIssues()`; on failure the buffer overload returns an
 * empty vector and the file overload returns false.
 */

#include <memory>
#include <string>
#include <vector>

#include <frostface/common_types.h>
#include <frostface/wfd/document.h>
#include <frostface/wfd/types.h>

namespace frostface::wfd {

// ============================================================================
// Writer
// ============================================================================

/// Encodes a Document as WFD.
class Writer {
public:
    Writer();
    ~Writer();

    Writer(const Writer&) = delete;
    Writer& operator=(const Writer&) = delete;

    /// Serialize the document to a file on disk. @p filePath is UTF-8; a name
    /// ending in `.json` is written as JSON, any other as binary.
    /// @return true on success.
    bool write(const std::string& filePath, const Document& document);

    /// Serialize the document to a byte buffer in @p encoding. Empty on failure.
    std::vector<u8> write(const Document& document, Encoding encoding = Encoding::Binary);

    /// @return true if the last write produced any issues.
    bool hasIssues() const;

    /// @return accumulated issues from the last write call.
    const std::vector<std::string>& getIssues() const;

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

// ============================================================================
// Schema
// ============================================================================

/// The JSON encoding's schema, `wfd.schema.json` (§6): JSON Schema, draft
/// 2020-12, written from the declarations the JSON reader and writer use. It
/// checks each field's name, type and values, so that a text editor can
/// check and complete a document written by hand; a document names it in
/// its `"$schema"` field. The rules between records (§2.5) are validate()'s.
/// UTF-8, in the layout of §6.
std::string jsonSchema();

} // namespace frostface::wfd
