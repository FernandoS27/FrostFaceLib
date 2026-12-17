// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Fernando Sahmkow. All rights reserved.

#pragma once

/**
 * @file validate.h
 * @brief The rules between a document's records (docs/WFD_DESIGN.md §2.5).
 *
 * An error is a rule a reader refuses a document for: Parser and Writer both
 * refuse a document with one. A warning is something that still plays, such
 * as a curve that reaches no control.
 */

#include <string>
#include <vector>

#include <frostface/common_types.h>
#include <frostface/wfd/document.h>

namespace frostface::wfd {

enum class Severity : u8 {
    Error,   ///< A reader refuses the document
    Warning, ///< The face still plays
};

struct Finding {
    Severity severity = Severity::Error;
    std::string message;

    bool operator==(const Finding&) const = default;
};

/// Check @p document against §2.5.
/// @param rig The rig to check the lines against for the warnings that need
///            one, when the document has no rig of its own. May be null.
std::vector<Finding> validate(const Document& document, const Rig* rig = nullptr);

/// Whether @p findings hold an error.
bool hasErrors(const std::vector<Finding>& findings);

} // namespace frostface::wfd
