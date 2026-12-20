/**
 * @file
 * @brief DCSS-Korean: game-side glue for output localisation.
 *
 * Catalogs live in dat/strings/<lang>/ :
 *     nouns.txt       exact noun/phrase table (monster, item, place names)
 *     messages*.txt   message patterns (see l10n-core.h for the format)
 *     ui*.txt         screen text outside the message window (status
 *                     panel, menus, character creation); kept apart from
 *                     the message patterns so a message key never matches
 *                     a menu line
 *
 * Only display text passes through here; game logic, option matching,
 * Lua message hooks and save files keep seeing the original English.
 */
#pragma once

#include <string>

namespace l10n
{
// Translate one complete message-window line (may start with colour tags).
std::string localise_message(const std::string &msg);

// Translate a short UI fragment (noun phrase, menu label); unchanged if
// there is no translation.
std::string localise_fragment(const std::string &frag);

// Translate one piece of screen text (a cprintf() call, a formatted_string
// being parsed). Leading/trailing spaces are kept, so fixed-width layouts
// keep their padding. Unchanged if there is no translation.
// If the environment variable DCSS_L10N_UI_LOG names a file, every
// untranslated piece that contains letters is appended to it (for finding
// text that still needs a key).
std::string localise_ui(const std::string &text);

// DCSS-Korean: translate property abbreviations ("rF+", "Will++",
// "Slay+3", "rC+ rF+") one space-separated token at a time, using the
// "abbrev:<name>" keys of shared-abbrev.txt. The sign/number tail is kept.
// Unchanged if there is no translation.
std::string localise_abbrevs(const std::string &text);

// Drop loaded catalogs (e.g. after the language option changes).
void reset();
}
