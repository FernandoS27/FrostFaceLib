// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Fernando Sahmkow. All rights reserved.

#pragma once

/**
 * @file phonemes.h
 * @brief Phonemes: their one spelling, and the alias tables that map other
 * phoneme sets to IPA (docs/WFD_DESIGN.md §4.1, Appendix A).
 *
 * A WFD phoneme is an IPA string, or `<sil>` for silence. Tools spell one
 * sound in different ways, and phonemes compare exactly, so WFD has one
 * spelling per sound. normalizePhoneme() gives it. The Parser reads phonemes
 * into it, and the Writer writes them in it. That covers a line's phonemes,
 * the rows of the `ipa` map and curves in the `ipa` vocabulary.
 *
 * An alias table gives each name of a phoneme set one IPA string. On export
 * it may also accept other strings. Converting from one set to another goes
 * through IPA. A function here returns none for a symbol its table does not
 * accept, and the caller reports it.
 */

#include <optional>
#include <string>
#include <string_view>

#include <frostface/common_types.h>

namespace frostface::wfd {

/// The phoneme sets with an alias table to IPA (Appendix A).
enum class PhonemeSet : u8 {
    Ipa,     ///< IPA itself, in the one spelling of §4.1, plus `<sil>`
    Arpabet, ///< ARPAbet, which English aligners and OpenFaceFX speak
    Mfa,     ///< The Montreal Forced Aligner's IPA set (its English models)
};

/// Silence: the one phoneme outside IPA.
inline constexpr std::string_view SILENCE = "<sil>";

/// @p symbol in §4.1's one spelling:
/// - Unicode NFC;
/// - no tie bar: `tʃ`, not `t͡ʃ`;
/// - `ɡ` (U+0261) for the letter g;
/// - no stress or syllable marks (`ˈ`, `ˌ`, `.`).
///
/// Every other mark is kept, since it can tell two sounds apart. `<sil>`
/// stays as it is. Text that is not UTF-8 comes back unchanged.
std::string normalizePhoneme(std::string_view symbol);

/// Whether @p symbol is already in §4.1's one spelling.
bool isNormalizedPhoneme(std::string_view symbol);

/// The IPA string, in §4.1's spelling, that @p symbol of @p set stands for.
/// - ARPAbet: case ignored. Stress digits are dropped, except that `AH0` is
///   `ə` and `ER0` is `ɚ`.
/// - MFA: its five diphthongs (`aj`, `aw`, `ej`, `ow`, `ɔj`) are IPA's; every
///   other symbol is IPA already.
/// - IPA: normalizePhoneme().
///
/// @return none when the table has no such name, or @p symbol is empty.
std::optional<std::string> phonemeToIpa(PhonemeSet set, std::string_view symbol);

/// The name in @p set that stands for the IPA phoneme @p phoneme. Looked up
/// as the phoneme itself, then among the other strings the table accepts on
/// export, then without the phoneme's marks, as §4.1's lookup does. So for
/// ARPAbet, `ɚ` gives `ER` and `pʰ` gives `P`.
/// @return none when the table accepts nothing for it. `<sil>` has a name
/// only in IPA.
std::optional<std::string> phonemeFromIpa(PhonemeSet set, std::string_view phoneme);

/// @p symbol of @p from as a name of @p to, through IPA.
std::optional<std::string> convertPhoneme(PhonemeSet from, PhonemeSet to, std::string_view symbol);

} // namespace frostface::wfd
