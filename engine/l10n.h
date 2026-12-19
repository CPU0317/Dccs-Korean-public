/**
 * @file
 * @brief DCSS-Korean: game-side glue for output localisation.
 *
 * Catalogs live in dat/strings/<lang>/ :
 *     nouns.txt       exact noun/phrase table (monster, item, place names)
 *     messages*.txt   message patterns (see l10n-core.h for the format)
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

// Drop loaded catalogs (e.g. after the language option changes).
void reset();
}
