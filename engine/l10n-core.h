/**
 * @file
 * @brief DCSS-Korean: output-side message localisation core.
 *
 * Pure C++ (no crawl dependencies) so it can be unit-tested on its own.
 *
 * Catalog format (same container format as the dat/descript text files):
 *
 *     %%%%
 *     You hit {0}.
 *
 *     {0:을} 공격했다.
 *     %%%%
 *
 * Key   : the English message. {N} is a placeholder that captures any
 *         non-empty text. Literal text must match exactly (case-sensitive).
 *         {N:verb} only matches an entry of the verb table (verbs*.txt);
 *         this lets "{0} {1:verb} {2}." split "The orc hits the goblin."
 *         correctly. Verb values carry the object particle themselves,
 *         e.g. "bites" -> "{을} 물었다", so templates read "{0:이} {2}{1}.".
 * Value : the Korean template. {N} inserts capture N (itself translated
 *         through the noun table when possible). {N:josa} appends the
 *         correct Korean particle for the captured word, e.g. {0:을}
 *         becomes "오크를" or "고블린을".
 *
 * Supported particles (either form may be written):
 *     을/를  이/가  은/는  과/와  으로/로  아/야  이랑/랑  이나/나  이다/다
 *     이여/여  이라/라  이라고/라고  이란/란
 *
 * Punctuation: a message ending in a run of '!' (damage intensity) that
 * has no entry of its own is retried with the run replaced by '.', and the
 * original run is put back on the result. One key covers every intensity.
 *
 * Only the text the player sees is changed; nothing here is consulted by
 * game logic.
 */
#pragma once

#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

namespace l10n
{

// Does the last syllable of `word` have a final consonant (받침)?
// Handles Hangul, digits, and Latin letters; ignores trailing
// punctuation, closing parentheses/quotes and <colour> tags.
// Sets *rieul when the final consonant is ㄹ (needed for 으로/로).
bool has_batchim(const std::string &word, bool *rieul = nullptr);

// Return `word` followed by the right form of `particle`.
// `particle` may be either form of a pair ("을" or "를").
std::string attach_josa(const std::string &word, const std::string &particle);

// Resolve inline particle markers left in already-composed text:
// "오크을(를)" style markers written as "{을}" right after a word:
//   "오크{을} 공격했다" -> "오크를 공격했다"
std::string resolve_inline_josa(const std::string &text);

// True if the text holds at least one Hangul syllable. DCSS-Korean
bool has_hangul(const std::string &text);

struct Pattern
{
    std::vector<std::string> literals; // n+1 literal pieces around n holes
    std::vector<int> holes;            // placeholder index of each hole
    std::vector<bool> verb_hole;       // hole must be a verb-table entry
    std::vector<bool> noun_hole;       // hole must translate ({N:noun})
    std::string tmpl;                  // Korean template
    int specificity = 0;               // total literal bytes; higher first
};

class Catalog
{
public:
    // Parse one catalog file's text. Returns number of entries added.
    // `nouns` selects the noun table (exact, case-insensitive lookups used
    // to translate captured fragments) instead of the message table.
    // creatures: nouns counted with 마리 instead of 개
    enum class table { messages, nouns, verbs, creatures };
    int load(const std::string &text, table t = table::messages);
    // Back-compat: nouns=true loads the noun table.
    int load(const std::string &text, bool nouns)
    { return load(text, nouns ? table::nouns : table::messages); }

    // Translate a full message. Returns the input unchanged on no match.
    std::string translate(const std::string &msg) const;

    // Translate a fragment captured from a pattern (a noun phrase such as
    // "the orc" or "a +0 dagger"). Returns the input unchanged on no match.
    std::string translate_fragment(const std::string &frag, int depth = 0) const;
    bool nouns_translate(const Pattern &p, const std::vector<std::string> &caps,
                         int depth) const;
    bool noun_ok(const Pattern &p, size_t hole, const std::string &cap) const;
    // Item names built by item-name.cc ("a +1 dagger of electrocution",
    // "3 bubbling white potions", "+0 robe (worn)"); unchanged when a part
    // is not in the noun tables.
    std::string translate_item(const std::string &frag) const;
    // DCSS-Korean: a random spellbook title made of Korean words with the
    // English glue of randbook.cc ("Boris' 서 of 불꽃 and 얼음" ->
    // "Boris의 불꽃과 얼음의 서"); empty when it has no Korean.
    std::string hangul_title(const std::string &title) const;
    // DCSS-Korean: a message that is already Korean (from the translated
    // speech database) but still holds English names substituted at run time
    // ("The orc{이} 외친다!"): each run of ASCII words is replaced by its
    // translation when translate_fragment knows it. Inline josa markers are
    // resolved by the caller.
    std::string localise_mixed(const std::string &msg) const;
    // DCSS-Korean: property abbreviations ("rF+ Will+ Slay+3") token by
    // token from the "abbrev:<name>" keys; sign/number tails are kept.
    std::string abbrevs(const std::string &text) const;

    size_t size() const { return exact.size() + patterns.size(); }
    size_t noun_count() const { return nouns_.size(); }
    size_t verb_count() const { return verbs_.size(); }
    bool is_verb(const std::string &s) const;
    void clear();

private:
    bool match(const Pattern &p, const std::string &s,
               std::vector<std::string> &caps) const;
    bool match_from(const Pattern &p, const std::string &s, size_t pos,
                    size_t hole, std::vector<std::string> &caps) const;
    std::string expand(const Pattern &p,
                       const std::vector<std::string> &caps, int depth) const;
    std::string translate_impl(const std::string &msg, int depth,
                               int *spec = nullptr) const;

    std::unordered_map<std::string, std::string> exact;
    std::vector<Pattern> patterns;
    // first literal byte -> indices into patterns (for patterns whose first
    // literal is non-empty); patterns starting with a hole go to `leading`.
    std::map<unsigned char, std::vector<size_t>> by_first;
    std::vector<size_t> leading;
    std::unordered_map<std::string, std::string> nouns_; // lowercased key
    std::set<std::string> creatures_;                    // lowercased key
    std::unordered_map<std::string, std::string> verbs_; // exact key
    bool sorted = true;
    void reindex();
};

} // namespace l10n
