// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Fernando Sahmkow. All rights reserved.

#pragma once

/**
 * @file wfd.h
 * @brief Main header for FrostFace: the Whiteout Face Descriptor
 *
 * WFD is the library's whole interface: a document model (document.h), its
 * binary and JSON encodings (parser.h, writer.h), the rules between its
 * records (validate.h), phonemes and their alias tables (phonemes.h),
 * conversion to and from the games' face files (convert.h), and a real-time
 * player (player.h). The games' own formats stay inside the library. The
 * format is specified in docs/WFD_DESIGN.md.
 *
 * @example Basic Usage
 * @code
 * #include <frostface/wfd/wfd.h>
 *
 * using namespace frostface;
 *
 * auto imported = wfd::importGameFile("RaynorPortrait.fxa");
 * for (const auto& entry : imported.report.entries) {
 *     std::cerr << entry.record << ": " << entry.message << std::endl;
 * }
 *
 * wfd::Writer writer;
 * writer.write("Raynor.wfd", *imported.document);
 *
 * auto exported = wfd::exportToGame(*imported.document, wfd::Game::Warcraft3);
 * @endcode
 */

#include "convert.h"
#include "document.h"
#include "parser.h"
#include "phonemes.h"
#include "player.h"
#include "types.h"
#include "validate.h"
#include "writer.h"
