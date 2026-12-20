/**
 * @file
 * @brief DCSS-Korean: output-side message localisation core.
 */
#include "l10n-core.h"

#include <cstring>
#include <functional>

#include <algorithm>
#include <cctype>

namespace l10n
{

namespace
{

// --------------------------------------------------------------------------
// UTF-8 helpers

// Decode the code point that ends at s[end-1]; sets *start to its first byte.
char32_t last_codepoint(const std::string &s, size_t end, size_t *start)
{
    size_t i = end;
    while (i > 0)
    {
        --i;
        if ((static_cast<unsigned char>(s[i]) & 0xC0) != 0x80)
            break;
    }
    *start = i;
    const unsigned char c0 = s[i];
    char32_t cp;
    int extra;
    if (c0 < 0x80) { cp = c0; extra = 0; }
    else if ((c0 & 0xE0) == 0xC0) { cp = c0 & 0x1F; extra = 1; }
    else if ((c0 & 0xF0) == 0xE0) { cp = c0 & 0x0F; extra = 2; }
    else { cp = c0 & 0x07; extra = 3; }
    for (int k = 1; k <= extra && i + k < end; ++k)
        cp = (cp << 6) | (static_cast<unsigned char>(s[i + k]) & 0x3F);
    return cp;
}

bool is_trailing_noise(char32_t c)
{
    switch (c)
    {
    case ' ': case '.': case ',': case '!': case '?': case ')': case ']':
    case '"': case '\'': case ':': case ';': case 0x2019: case 0x201D:
        return true;
    default:
        return false;
    }
}

enum class final_kind { none, batchim, rieul, unknown };

final_kind classify(const std::string &word)
{
    size_t end = word.size();
    while (end > 0)
    {
        // skip a trailing <tag>
        if (word[end - 1] == '>')
        {
            const size_t lt = word.rfind('<', end - 1);
            if (lt != std::string::npos)
            {
                end = lt;
                continue;
            }
        }
        // DCSS-Korean: artefact properties ("부적 \"Nano\" {Slay+3}") do not
        // decide the particle either.
        if (word[end - 1] == '}')
        {
            const size_t lb = word.rfind('{', end - 1);
            if (lb != std::string::npos && lb > 0)
            {
                end = lb;
                while (end > 0 && word[end - 1] == ' ')
                    --end;
                continue;
            }
        }
        // DCSS-Korean: a trailing parenthetical ("아치 (빈 곳)") does not
        // decide the particle; the word before it does.
        if (word[end - 1] == ')')
        {
            const size_t lp = word.rfind('(', end - 1);
            if (lp != std::string::npos && lp > 0)
            {
                end = lp;
                while (end > 0 && word[end - 1] == ' ')
                    --end;
                continue;
            }
        }
        size_t start;
        const char32_t c = last_codepoint(word, end, &start);
        if (is_trailing_noise(c))
        {
            end = start;
            continue;
        }
        if (c >= 0xAC00 && c <= 0xD7A3)
        {
            const int jong = (c - 0xAC00) % 28;
            if (jong == 0)
                return final_kind::none;
            return jong == 8 ? final_kind::rieul : final_kind::batchim;
        }
        if (c >= '0' && c <= '9')
        {
            // 영 일 이 삼 사 오 육 칠 팔 구
            static const final_kind digit[10] = {
                final_kind::batchim, final_kind::rieul, final_kind::none,
                final_kind::batchim, final_kind::none, final_kind::none,
                final_kind::batchim, final_kind::rieul, final_kind::rieul,
                final_kind::none };
            return digit[c - '0'];
        }
        if (c < 0x80 && isalpha(static_cast<int>(c)))
        {
            switch (tolower(static_cast<int>(c)))
            {
            case 'l': case 'r': return final_kind::rieul;   // 엘, 알
            case 'm': case 'n': return final_kind::batchim; // 엠, 엔
            default:  return final_kind::none;
            }
        }
        return final_kind::unknown;
    }
    return final_kind::unknown;
}

struct josa_pair
{
    const char *with;    // after a final consonant
    const char *without; // after a vowel
    bool rieul_as_vowel; // 으로/로: ㄹ takes the vowel form
};

const josa_pair JOSA[] = {
    { "을", "를", false },
    { "이", "가", false },
    { "은", "는", false },
    { "과", "와", false },
    { "으로", "로", true },
    { "아", "야", false },
    { "이랑", "랑", false },
    { "이나", "나", false },
    { "이다", "다", false },
    { "이여", "여", false },
    { "이라고", "라고", false },
    { "이라", "라", false },
    { "이란", "란", false },
};

const josa_pair *find_josa(const std::string &p)
{
    for (const josa_pair &j : JOSA)
        if (p == j.with || p == j.without)
            return &j;
    return nullptr;
}

std::string lower(std::string s)
{
    for (char &c : s)
        c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
    return s;
}

// Parse "{N}" / "{N:josa}" at s[i] ('{'). On success sets idx, particle,
// and returns the index after '}'; otherwise returns npos.
size_t parse_hole(const std::string &s, size_t i, int *idx, std::string *particle)
{
    size_t j = i + 1;
    if (j >= s.size() || !isdigit(static_cast<unsigned char>(s[j])))
        return std::string::npos;
    int n = 0;
    while (j < s.size() && isdigit(static_cast<unsigned char>(s[j])))
        n = n * 10 + (s[j++] - '0');
    particle->clear();
    if (j < s.size() && s[j] == ':')
    {
        const size_t close = s.find('}', j);
        if (close == std::string::npos)
            return std::string::npos;
        *particle = s.substr(j + 1, close - j - 1);
        j = close;
    }
    if (j >= s.size() || s[j] != '}')
        return std::string::npos;
    *idx = n;
    return j + 1;
}

// Shared container parser for "%%%%" catalogs (matches database.cc rules).
template <class F>
int parse_catalog(const std::string &text, F add)
{
    int added = 0;
    std::string key, value;
    bool in_entry = false, have_key = false;
    auto flush = [&]() {
        if (have_key && !key.empty())
        {
            size_t b = value.find_first_not_of('\n');
            std::string v = b == std::string::npos ? "" : value.substr(b);
            while (!v.empty() && v.back() == '\n')
                v.pop_back();
            if (!v.empty())
            {
                add(key, v);
                ++added;
            }
        }
        key.clear();
        value.clear();
        have_key = false;
    };
    size_t pos = 0;
    while (pos <= text.size())
    {
        size_t nl = text.find('\n', pos);
        if (nl == std::string::npos)
            nl = text.size();
        std::string line = text.substr(pos, nl - pos);
        pos = nl + 1;
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (!line.empty() && line[0] == '#')
            continue;
        if (line.compare(0, 4, "%%%%") == 0)
        {
            flush();
            in_entry = true;
            continue;
        }
        if (!in_entry)
            continue;
        if (!have_key)
        {
            const size_t a = line.find_first_not_of(" \t");
            const size_t b = line.find_last_not_of(" \t");
            key = a == std::string::npos ? "" : line.substr(a, b - a + 1);
            have_key = true;
        }
        else
        {
            const size_t b = line.find_last_not_of(" \t");
            value += (b == std::string::npos ? "" : line.substr(0, b + 1)) + "\n";
        }
        if (nl == text.size())
            break;
    }
    flush();
    return added;
}

} // anonymous namespace

// --------------------------------------------------------------------------

bool has_batchim(const std::string &word, bool *rieul)
{
    const final_kind k = classify(word);
    if (rieul)
        *rieul = k == final_kind::rieul;
    return k == final_kind::batchim || k == final_kind::rieul;
}

std::string attach_josa(const std::string &word, const std::string &particle)
{
    const josa_pair *j = find_josa(particle);
    if (!j)
        return word + particle;
    const final_kind k = classify(word);
    if (k == final_kind::unknown)   // e.g. a symbol: use "을(를)" form
        return word + j->with + "(" + j->without + ")";
    const bool vowel_form = k == final_kind::none
                      || (k == final_kind::rieul && j->rieul_as_vowel);
    return word + (vowel_form ? j->without : j->with);
}

std::string resolve_inline_josa(const std::string &text)
{
    std::string out;
    out.reserve(text.size());
    size_t i = 0;
    while (i < text.size())
    {
        if (text[i] == '{')
        {
            const size_t close = text.find('}', i);
            if (close != std::string::npos)
            {
                const std::string p = text.substr(i + 1, close - i - 1);
                if (find_josa(p))
                {
                    out = attach_josa(out, p);
                    i = close + 1;
                    continue;
                }
            }
        }
        out += text[i++];
    }
    return out;
}

bool has_hangul(const std::string &text)
{
    // U+AC00..U+D7A3 is EA B0 80 .. ED 9E A3 in UTF-8.
    for (size_t i = 0; i + 2 < text.size(); i++)
    {
        const unsigned char c = static_cast<unsigned char>(text[i]);
        if (c >= 0xEA && c <= 0xED)
        {
            const unsigned char d = static_cast<unsigned char>(text[i + 1]);
            if ((c == 0xEA && d >= 0xB0) || (c > 0xEA && c < 0xED)
                || (c == 0xED && d <= 0x9E))
            {
                return true;
            }
        }
    }
    return false;
}

void Catalog::clear()
{
    exact.clear();
    patterns.clear();
    by_first.clear();
    leading.clear();
    nouns_.clear();
    creatures_.clear();
    verbs_.clear();
}

bool Catalog::is_verb(const std::string &s) const
{
    return verbs_.count(s) > 0;
}

int Catalog::load(const std::string &text, table t)
{
    const int n = parse_catalog(text, [&](const std::string &k,
                                          const std::string &v) {
        if (t == table::nouns || t == table::creatures)
        {
            nouns_[lower(k)] = v;
            if (t == table::creatures)
                creatures_.insert(lower(k));
            return;
        }
        if (t == table::verbs)
        {
            verbs_[k] = v;
            return;
        }
        if (k.find('{') == std::string::npos)
        {
            exact[k] = v;
            return;
        }
        Pattern p;
        std::string lit;
        for (size_t i = 0; i < k.size();)
        {
            int idx;
            std::string part;
            const size_t after = k[i] == '{' ? parse_hole(k, i, &idx, &part)
                                             : std::string::npos;
            if (after != std::string::npos)
            {
                p.literals.push_back(lit);
                p.holes.push_back(idx);
                p.verb_hole.push_back(part == "verb");
                p.noun_hole.push_back(part == "noun");
                p.specificity += static_cast<int>(lit.size());
                lit.clear();
                i = after;
            }
            else
                lit += k[i++];
        }
        p.literals.push_back(lit);
        p.specificity += static_cast<int>(lit.size());
        p.tmpl = v;
        if (p.holes.empty())
            exact[k] = v;
        else
            patterns.push_back(std::move(p));
    });
    reindex();
    return n;
}

void Catalog::reindex()
{
    // More specific (more literal text) patterns win.
    std::stable_sort(patterns.begin(), patterns.end(),
                     [](const Pattern &a, const Pattern &b) {
                         return a.specificity > b.specificity;
                     });
    by_first.clear();
    leading.clear();
    for (size_t i = 0; i < patterns.size(); ++i)
    {
        const std::string &first = patterns[i].literals[0];
        if (first.empty())
            leading.push_back(i);
        else
        {
            const unsigned char c = first[0];
            by_first[static_cast<unsigned char>(tolower(c))].push_back(i);
        }
    }
}

// DCSS-Korean: a capture with a run of spaces between words spans two
// columns of a screen table ("D.      Exploring"), not one phrase.
static bool spans_columns(const std::string &cap)
{
    const size_t a = cap.find_first_not_of(' ');
    if (a == std::string::npos)
        return false;
    const size_t b = cap.find_last_not_of(' ');
    return cap.substr(a, b - a + 1).find("  ") != std::string::npos;
}

// DCSS-Korean: a {N:noun} hole is checked while matching, so that the
// backtracking can try a shorter capture ("Jewellery" before "Jewellery   ").
bool Catalog::noun_ok(const Pattern &p, size_t hole,
                      const std::string &cap) const
{
    if (!p.noun_hole[hole])
        return true;
    if (cap.empty() || cap.front() == ' ' || cap.back() == ' ')
        return false;
    // cheap checks only: this runs for every candidate split
    auto one = [this](const std::string &w) {
        return nouns_.count(lower(w)) > 0 || has_hangul(translate_item(w));
    };
    if (one(cap))
        return true;
    // "constriction, wandering", "a bat and a rat"
    if (cap.find(", ") == std::string::npos
        && cap.find(" and ") == std::string::npos)
    {
        return false;
    }
    std::string rest = cap;
    for (size_t at; (at = rest.find(" and ")) != std::string::npos;)
        rest.replace(at, 5, ", ");
    size_t at = 0;
    while (true)
    {
        const size_t c = rest.find(", ", at);
        if (!one(rest.substr(at, c == std::string::npos ? std::string::npos
                                                        : c - at)))
        {
            return false;
        }
        if (c == std::string::npos)
            return true;
        at = c + 2;
    }
}

// Backtracking match of literal/hole sequence; holes are non-empty except
// for glued suffix holes (see may_be_empty).
bool Catalog::match_from(const Pattern &p, const std::string &s, size_t pos,
                         size_t hole, std::vector<std::string> &caps) const
{
    if (hole == p.holes.size())
        return pos == s.size();
    const std::string &next = p.literals[hole + 1];
    const bool last = hole + 1 == p.holes.size();
    // DCSS-Korean: a hole glued to the end of a word and followed by a
    // space or punctuation ("meld{1} into", "riposte{1}.") is an English
    // verb/plural suffix that the source leaves empty for the player
    // ("You riposte." / "The orc ripostes."). Only such holes may be empty.
    const std::string &prev = p.literals[hole];
    const bool may_be_empty = !prev.empty()
        && isalpha(static_cast<unsigned char>(prev.back()))
        && !next.empty() && !isalnum(static_cast<unsigned char>(next[0]));
    if (last)
    {
        // final literal must be a suffix
        if (s.size() < pos + (may_be_empty ? 0 : 1) + next.size())
            return false;
        if (s.compare(s.size() - next.size(), next.size(), next) != 0)
            return false;
        caps[p.holes[hole]] = s.substr(pos, s.size() - next.size() - pos);
        return !spans_columns(caps[p.holes[hole]])
               && (!p.verb_hole[hole] || is_verb(caps[p.holes[hole]]))
               && noun_ok(p, hole, caps[p.holes[hole]]);
    }
    // DCSS-Korean: two holes with nothing or a single space between them
    // ("{0}{1}", "{0} {1} knocked back") are ambiguous. The later hole is
    // usually short (punctuation, a conjugated verb such as "is"/"collides"),
    // while a leading hole is a noun phrase ("the orc wizard"), so try the
    // longest capture first in those two cases; otherwise shortest first.
    const bool longest_first = next.empty()
                               || (next == " " && hole == 0
                                   && p.literals[0].empty());
    std::vector<size_t> cands;
    if (may_be_empty && s.compare(pos, next.size(), next) == 0)
        cands.push_back(pos);
    for (size_t at = pos + 1; (at = s.find(next, at)) != std::string::npos;
         ++at)
    {
        if (at >= s.size())
            break;
        cands.push_back(at);
    }
    if (longest_first)
        std::reverse(cands.begin(), cands.end());
    for (size_t at : cands)
    {
        caps[p.holes[hole]] = s.substr(pos, at - pos);
        if (!spans_columns(caps[p.holes[hole]])
            && (!p.verb_hole[hole] || is_verb(caps[p.holes[hole]]))
            && noun_ok(p, hole, caps[p.holes[hole]])
            && match_from(p, s, at + next.size(), hole + 1, caps))
        {
            return true;
        }
    }
    return false;
}

bool Catalog::match(const Pattern &p, const std::string &s,
                    std::vector<std::string> &caps) const
{
    const std::string &first = p.literals[0];
    // DCSS-Korean: the game capitalises the first letter after our hook,
    // so "you hit ..." must still find the "You {0:verb} ..." key before a
    // leading-hole key does.
    if (!first.empty())
    {
        if (s.size() < first.size()
            || tolower(static_cast<unsigned char>(s[0]))
               != tolower(static_cast<unsigned char>(first[0]))
            || s.compare(1, first.size() - 1, first, 1, first.size() - 1) != 0)
        {
            return false;
        }
    }
    int maxidx = 0;
    for (int h : p.holes)
        maxidx = std::max(maxidx, h);
    caps.assign(maxidx + 1, std::string());
    return match_from(p, s, first.size(), 0, caps);
}

std::string Catalog::expand(const Pattern &p,
                            const std::vector<std::string> &caps,
                            int depth) const
{
    // screen columns (Hangul is two wide)
    auto cols = [](const std::string &x) {
        int w = 0;
        for (size_t k = 0; k < x.size();)
        {
            const unsigned char ch = static_cast<unsigned char>(x[k]);
            const int len = ch < 0x80 ? 1 : ch < 0xE0 ? 2 : ch < 0xF0 ? 3 : 4;
            w += len == 3 && ch >= 0xEA && ch <= 0xED ? 2 : 1;
            k += len;
        }
        return w;
    };
    std::string out;
    const std::string &t = p.tmpl;
    // DCSS-Korean: padding hole right after a translated hole ("{0}{1}(...")
    // keeps the column where the next text starts.
    int width_change = 0;
    bool prev_was_hole = false;
    for (size_t i = 0; i < t.size();)
    {
        int idx;
        std::string particle;
        const size_t after = t[i] == '{' ? parse_hole(t, i, &idx, &particle)
                                         : std::string::npos;
        if (after == std::string::npos)
        {
            out += t[i++];
            prev_was_hole = false;
            continue;
        }
        if (prev_was_hole && idx < static_cast<int>(caps.size())
            && !caps[idx].empty()
            && caps[idx].find_first_not_of(' ') == std::string::npos)
        {
            const int n = std::max(1, static_cast<int>(caps[idx].size())
                                      + width_change);
            out.append(n, ' ');
            prev_was_hole = false;
            i = after;
            continue;
        }
        std::string val;
        if (idx < static_cast<int>(caps.size()))
        {
            auto v = verbs_.find(caps[idx]);
            if (v != verbs_.end())
                val = v->second;
            else
            {
                // DCSS-Korean: keep column padding around a captured name
                // ("Armour         ") and translate the name inside it.
                const std::string &c = caps[idx];
                const size_t a = c.find_first_not_of(' ');
                const size_t b = c.find_last_not_of(' ');
                if (a == std::string::npos || (a == 0 && b + 1 == c.size()))
                    val = translate_fragment(c, depth + 1);
                else
                {
                    val = c.substr(0, a)
                          + translate_fragment(c.substr(a, b - a + 1), depth + 1)
                          + c.substr(b + 1);
                }
            }
        }
        out += particle.empty() ? val : attach_josa(val, particle);
        if (idx < static_cast<int>(caps.size()))
            width_change = cols(caps[idx]) - cols(val);
        prev_was_hole = true;
        i = after;
    }
    return out;
}

// DCSS-Korean: a {N:noun} hole only matches text the catalog can translate,
// so a reordering key ("{0} the {1:noun}") never scrambles plain English.
bool Catalog::nouns_translate(const Pattern &p,
                              const std::vector<std::string> &caps,
                              int depth) const
{
    for (size_t h = 0; h < p.holes.size(); ++h)
    {
        if (!p.noun_hole[h])
            continue;
        const std::string &c = caps[p.holes[h]];
        if (!has_hangul(translate_fragment(c, depth + 1)))
            return false;
    }
    return true;
}

std::string Catalog::translate_impl(const std::string &msg, int depth,
                                   int *spec_out) const
{
    if (msg.empty() || depth > 4)
        return msg;
    auto it = exact.find(msg);
    if (it != exact.end())
    {
        if (spec_out)
            *spec_out = static_cast<int>(msg.size());
        return it->second;
    }

    std::vector<std::string> caps;
    // DCSS-Korean: a hole never spans a sentence break ("a kobold. It is
    // wielding a dagger"); such messages are translated sentence by sentence.
    auto spans_sentences = [](const std::vector<std::string> &cs) {
        for (const std::string &c : cs)
            for (size_t k = 0; k + 2 < c.size(); ++k)
                if ((c[k] == '.' || c[k] == '!' || c[k] == '?')
                    && c[k + 1] == ' '
                    && isupper(static_cast<unsigned char>(c[k + 2])))
                {
                    return true;
                }
        return false;
    };
    // DCSS-Korean: min_spec lets a more specific leading-hole key
    // ("{0} barely misses you.") beat an anchored one ("The {0} misses you.").
    auto try_list = [&](const std::vector<size_t> &list, std::string &out,
                        int min_spec, int &got_spec) {
        for (size_t i : list)
            if (patterns[i].specificity <= min_spec && min_spec)
                break;
            else if (match(patterns[i], msg, caps) && !spans_sentences(caps)
                && nouns_translate(patterns[i], caps, depth))
            {
                // DCSS-Korean: a key that ends in a hole ("Found {0}") swallows
                // the sentence's full stop into the noun phrase. Move it back
                // to the end of the Korean sentence.
                const Pattern &pt = patterns[i];
                bool stop = false;
                if (pt.literals.back().empty() && !pt.holes.empty())
                {
                    std::string &last = caps[pt.holes.back()];
                    if (last.size() > 1 && last.back() == '.'
                        && last[last.size() - 2] != '.')
                    {
                        last.pop_back();
                        stop = true;
                    }
                }
                got_spec = pt.specificity;
                out = expand(pt, caps, depth);
                if (stop && !out.empty() && out.back() != '.'
                    && out.back() != '!' && out.back() != '?')
                {
                    out += '.';
                }
                return true;
            }
        return false;
    };
    std::string out;
    auto bf = by_first.find(
        static_cast<unsigned char>(tolower(static_cast<unsigned char>(msg[0]))));
    // Both buckets are specificity-sorted; check the literal-prefixed one
    // first since its patterns are anchored.
    int spec = 0, lspec = 0;
    const bool anchored = bf != by_first.end()
                          && try_list(bf->second, out, 0, spec);
    std::string lout;
    if (try_list(leading, lout, anchored ? spec : 0, lspec))
    {
        if (spec_out)
            *spec_out = lspec;
        return lout;
    }
    if (anchored)
    {
        if (spec_out)
            *spec_out = spec;
        return out;
    }
    return msg;
}

std::string Catalog::translate(const std::string &msg) const
{
    if (msg.empty())
        return msg;
    // DCSS-Korean: prompts often end in a space ("...dexterity? ").
    const size_t last = msg.find_last_not_of(' ');
    if (last != std::string::npos && last + 1 < msg.size())
    {
        const std::string trimmed = msg.substr(0, last + 1);
        const std::string t = translate(trimmed);
        return t == trimmed ? msg : t + msg.substr(last + 1);
    }
    // An exact key always wins, before any of the reshaping below.
    {
        auto it = exact.find(msg);
        if (it != exact.end())
            return it->second;
    }
    // "...!!!" -> try "...." first and put the original run back, so a
    // trailing punctuation hole ("{2}{3}") captures the '.' and not part of
    // the '!' run. DCSS-Korean
    const size_t bang = msg.find_last_not_of('!');
    if (bang != std::string::npos && bang + 1 < msg.size())
    {
        const std::string run = msg.substr(bang + 1);
        const std::string dotted = msg.substr(0, bang + 1) + ".";
        // DCSS-Korean: a more specific key that keeps the '!' ("{0} throws
        // {1} at you!") beats a shorter '.' key ("{0} throws {1}.").
        if (run.size() == 1)
        {
            int sb = -1, sd = -1;
            const std::string rb = translate_impl(msg, 0, &sb);
            translate_impl(dotted, 0, &sd);
            if (rb != msg && sb > sd)
                return rb;
        }
        const std::string t = translate(dotted);
        if (t != dotted)
        {
            if (!t.empty() && t.back() == '.')
                return t.substr(0, t.size() - 1) + run;
            return t;
        }
    }
    std::string r = translate_impl(msg, 0);
    if (r != msg)
        return r;
    // The engine capitalises messages after our hook; accept either case
    // of the first letter.
    if (isalpha(static_cast<unsigned char>(msg[0])))
    {
        std::string alt = msg;
        alt[0] = static_cast<char>(isupper(static_cast<unsigned char>(alt[0]))
                                   ? tolower(alt[0]) : toupper(alt[0]));
        r = translate_impl(alt, 0);
        if (r != alt)
            return r;
    }
    // DCSS-Korean: messages assembled from several sentences ("You
    // encounter a kobold. It is wielding a dagger.") have no key of their
    // own. Translate each sentence on its own; untranslated ones stay as
    // they were.
    std::vector<std::string> parts;
    size_t start = 0;
    for (size_t k = 0; k + 2 < msg.size(); ++k)
    {
        if ((msg[k] == '.' || msg[k] == '!' || msg[k] == '?')
            && msg[k + 1] == ' '
            && isupper(static_cast<unsigned char>(msg[k + 2]))
            && !(k > 0 && msg[k - 1] == '.'))
        {
            parts.push_back(msg.substr(start, k + 1 - start));
            start = k + 2;
        }
    }
    if (parts.empty())
        return msg;
    parts.push_back(msg.substr(start));
    std::string joined;
    bool changed = false;
    for (const std::string &part : parts)
    {
        const std::string t = translate(part);
        changed |= t != part;
        if (!joined.empty())
            joined += ' ';
        joined += t;
    }
    return changed ? joined : msg;
}

std::string Catalog::translate_fragment(const std::string &frag, int depth) const
{
    if (frag.empty() || depth > 4)
        return frag;
    auto n = nouns_.find(lower(frag));
    if (n != nouns_.end())
        return n->second;
    // DCSS-Korean: the player as a slot value ("you", "your" from
    // name(DESC_THE) / name(DESC_ITS)).
    if (frag == "you" || frag == "You")
        return "당신";
    if (frag == "your" || frag == "Your")
        return "당신의";
    // DCSS-Korean: an item name with an inscription tail
    // ("the +3 ring mail {rF+ Will+}"): name and abbreviations apart.
    if (frag.size() > 3 && frag.back() == '}')
    {
        const size_t ob = frag.rfind(" {");
        if (ob != std::string::npos && frag.find('}', ob) == frag.size() - 1)
        {
            const std::string head = frag.substr(0, ob);
            const std::string inner = frag.substr(ob + 2, frag.size() - ob - 3);
            const std::string ht = translate_fragment(head, depth + 1);
            const std::string it = abbrevs(inner);
            if (ht != head || it != inner)
                return ht + " {" + it + "}";
        }
    }
    // Item names first: "+0 robe (worn)" must not reach a generic
    // "{0} ({1})" key.
    {
        const std::string it = translate_item(frag);
        if (it != frag)
            return it;
    }
    // A fragment may itself be a composed phrase ("{0} of {1}").
    std::string r = translate_impl(frag, depth);
    if (r != frag)
        return r;
    // DCSS-Korean: a list cut at the end of a screen line keeps its comma
    // ("fleshless physiology, stone body,").
    if (frag.size() > 2 && frag.back() == ','
        && frag.find(", ") != std::string::npos)
    {
        const std::string head = frag.substr(0, frag.size() - 1);
        const std::string t = translate_fragment(head, depth + 1);
        if (t != head)
            return t + ",";
    }
    // a mutation level after its name ("tough skin 2")
    {
        size_t k = frag.size();
        while (k > 0 && isdigit(static_cast<unsigned char>(frag[k - 1])))
            --k;
        if (k > 1 && k < frag.size() && frag[k - 1] == ' ')
        {
            auto nn = nouns_.find(lower(frag.substr(0, k - 1)));
            if (nn != nouns_.end())
                return nn->second + frag.substr(k - 1);
        }
    }
    // DCSS-Korean: "a bat and a rat", "a bat, a rat and a goblin"
    // or a plain comma list ("constriction, wandering")
    const size_t and_at = frag.rfind(" and ");
    const bool has_and = and_at != std::string::npos;
    if (has_and || frag.find(", ") != std::string::npos)
    {
        std::vector<std::string> parts;
        const std::string left = has_and ? frag.substr(0, and_at) : frag;
        size_t at = 0;
        while (true)
        {
            const size_t c = left.find(", ", at);
            parts.push_back(left.substr(at, c == std::string::npos
                                            ? std::string::npos : c - at));
            if (c == std::string::npos)
                break;
            at = c + 2;
        }
        if (has_and)
            parts.push_back(frag.substr(and_at + 5));
        std::vector<std::string> ko;
        for (const std::string &part : parts)
        {
            const std::string t = translate_fragment(part, depth + 1);
            if (t == part || !has_hangul(t))
                break;
            ko.push_back(t);
        }
        if (ko.size() == parts.size())
        {
            std::string out;
            for (size_t i = 0; i + 1 < ko.size(); ++i)
            {
                out += has_and && i + 2 == ko.size()
                       ? attach_josa(ko[i], "와") + " " : ko[i] + ", ";
            }
            return out + ko.back();
        }
    }
    static const char *const articles[] = { "the ", "a ", "an ", "The ",
                                            "A ", "An " };
    for (const char *a : articles)
    {
        const std::string art(a);
        if (frag.compare(0, art.size(), art) == 0 && frag.size() > art.size())
            return translate_fragment(frag.substr(art.size()), depth + 1);
    }
    // DCSS-Korean: possessive "Lugonu's" / "the orc's" -> "루고누의" / "오크의".
    if (frag.size() > 2 && frag.compare(frag.size() - 2, 2, "'s") == 0)
    {
        const std::string stem = frag.substr(0, frag.size() - 2);
        const std::string t = translate_fragment(stem, depth + 1);
        if (t != stem)
            return t + "의";
    }
    if (frag.compare(0, 5, "your ") == 0 || frag.compare(0, 5, "Your ") == 0)
    {
        const std::string rest = translate_fragment(frag.substr(5), depth + 1);
        if (rest != frag.substr(5))
            return "당신의 " + rest;
    }
    return frag;
}

// DCSS-Korean: see the header.
std::string Catalog::hangul_title(const std::string &title) const
{
    std::string p = title;
    // owner: "Boris' X", "Sif Muna's X", "보리스's X"
    std::string owner;
    for (const char *mark : { "'s ", "' " })
    {
        const size_t at = p.find(mark);
        if (at != std::string::npos && at > 0
            && p.find(" of ") > at && p.find(" on ") > at)
        {
            owner = p.substr(0, at);
            p = p.substr(at + strlen(mark));
            break;
        }
    }
    // "A and B" -> "A와 B"
    auto join = [](std::string x) {
        for (size_t at; (at = x.find(" and ")) != std::string::npos;)
            x = attach_josa(x.substr(0, at), "와") + " " + x.substr(at + 5);
        if (x.compare(0, 4, "the ") == 0)
            x = x.substr(4);
        return x;
    };
    std::string core;
    const size_t of = p.find(" of ");
    const size_t on = p.find(" on ");
    if (of != std::string::npos && (on == std::string::npos || of < on))
        core = join(p.substr(of + 4)) + "의 " + p.substr(0, of);
    else if (on != std::string::npos)
        core = join(p.substr(on + 4)) + "에 관한 " + p.substr(0, on);
    else
        core = join(p);
    // "제Four권" -> "제4권" (@level@ is filled with an English number word)
    static const char *const nums[] = { "Zero", "One", "Two", "Three", "Four",
                                        "Five", "Six", "Seven", "Eight",
                                        "Nine" };
    for (int d = 0; d < 10; ++d)
        for (size_t at; (at = core.find(nums[d])) != std::string::npos;)
            core.replace(at, strlen(nums[d]), std::to_string(d));
    if (!has_hangul(core))
        return "";
    if (owner.empty())
        return core;
    if (!has_hangul(owner))
    {
        auto n = nouns_.find(lower(owner));
        if (n != nouns_.end())
            owner = n->second;
    }
    return owner + "의 " + core;
}

// DCSS-Korean: see the header.
std::string Catalog::translate_item(const std::string &frag) const
{
    auto noun = [this](const std::string &w) -> std::string {
        auto n = nouns_.find(lower(w));
        return n == nouns_.end() ? std::string() : n->second;
    };
    // singular forms to try for an English plural word
    auto singulars = [](const std::string &w) {
        std::vector<std::string> v;
        if (w.size() > 3 && w.compare(w.size() - 3, 3, "ves") == 0)
        {
            v.push_back(w.substr(0, w.size() - 3) + "f");
            v.push_back(w.substr(0, w.size() - 3) + "ff");   // staves
        }
        if (w.size() > 2 && w.compare(w.size() - 2, 2, "es") == 0)
            v.push_back(w.substr(0, w.size() - 2));
        if (w.size() > 1 && w.back() == 's')
            v.push_back(w.substr(0, w.size() - 1));
        return v;
    };
    // a phrase: whole lookup, "X of Y", "Y-ed X labelled Z", or
    // adjective words + a final noun ("bubbling white potion")
    std::function<std::string(const std::string &, bool)> phrase;
    phrase = [&](const std::string &p, bool plural) -> std::string {
        std::string t = noun(p);
        if (!t.empty())
            return t;
        if (plural)
        {
            // "potions of curing" / "scrolls labelled X": first word
            const size_t sp = p.find(' ');
            const std::string first = p.substr(0, sp);
            for (const std::string &s1 : singulars(first))
            {
                const std::string q = s1 + (sp == std::string::npos
                                            ? "" : p.substr(sp));
                t = phrase(q, false);
                if (!t.empty())
                    return t;
            }
            // "large rocks": last word
            const size_t lsp = p.rfind(' ');
            if (lsp != std::string::npos)
                for (const std::string &s1 : singulars(p.substr(lsp + 1)))
                {
                    t = phrase(p.substr(0, lsp + 1) + s1, false);
                    if (!t.empty())
                        return t;
                }
        }
        // DCSS-Korean: random spellbook titles built from Korean word
        // lists with English glue ("Boris' 서 of 불꽃 and 얼음"); the part
        // before " of " is Korean, unlike a randart "long sword of 영광".
        if (has_hangul(p.substr(0, p.find(" of "))))
        {
            const std::string t = hangul_title(p);
            if (!t.empty())
                return t;
        }
        const size_t lab = p.find(" labelled ");
        if (lab != std::string::npos)
        {
            const std::string base = noun(p.substr(0, lab));
            if (!base.empty())
                return "'" + p.substr(lab + 10) + "' " + base;
            return "";
        }
        const size_t of = p.rfind(" of ");
        if (of != std::string::npos)
        {
            const std::string base = phrase(p.substr(0, of), false);
            std::string egs = p.substr(of + 4);
            if (egs.compare(0, 4, "the ") == 0)
                egs = egs.substr(4);
            std::string ego = noun(egs);
            // artefact names: a Korean name from the randart word lists, or
            // a made-up proper name ("long sword of Zitusche")
            if (ego.empty() && !egs.empty()
                && (has_hangul(egs) || isupper(static_cast<unsigned char>(egs[0]))))
            {
                ego = egs;
            }
            if (!base.empty() && !ego.empty())
                return ego + "의 " + base;
        }
        // artefact with a quoted name: long sword "Zitusche"
        const size_t q = p.find(" \"");
        if (q != std::string::npos && p.back() == '"')
        {
            const std::string base = phrase(p.substr(0, q), false);
            if (!base.empty())
                return base + p.substr(q);
        }
        // known words and phrases in a row: "bubbling white potion",
        // "ball python corpse" (longest known phrase first)
        std::vector<std::string> words;
        for (size_t i = 0; i <= p.size();)
        {
            size_t j = p.find(' ', i);
            if (j == std::string::npos)
                j = p.size();
            words.push_back(p.substr(i, j - i));
            i = j + 1;
        }
        if (words.size() < 2)
            return "";
        std::string out;
        size_t i = 0;
        while (i < words.size())
        {
            std::string hit;
            size_t next = i;
            for (size_t j = words.size(); j > i; --j)
            {
                if (i == 0 && j == words.size())
                    continue;   // the whole phrase was tried above
                std::string span = words[i];
                for (size_t k = i + 1; k < j; ++k)
                    span += " " + words[k];
                hit = noun(span);
                if (!hit.empty())
                {
                    next = j;
                    break;
                }
            }
            if (hit.empty())
                return "";
            out += (out.empty() ? "" : " ") + hit;
            i = next;
        }
        return out;
    };

    // "a +0 short sword; 4 stones" (items here)
    if (frag.find("; ") != std::string::npos)
    {
        std::string out;
        size_t at = 0;
        while (true)
        {
            const size_t semi = frag.find("; ", at);
            const std::string part = frag.substr(at, semi == std::string::npos
                                                     ? std::string::npos
                                                     : semi - at);
            const std::string t = part.find_first_not_of(' ')
                                  == std::string::npos
                                  ? part : translate_item(part);
            if (t == part && !t.empty() && t.find_first_not_of(' ')
                                           != std::string::npos)
            {
                return frag;
            }
            out += t;
            if (semi == std::string::npos)
                break;
            out += "; ";
            at = semi + 2;
        }
        return out;
    }
    std::string s = frag;
    // trailing status: " (worn)", " (weapon)"
    std::string status;
    if (s.size() > 3 && s.back() == ')')
    {
        const size_t lp = s.rfind(" (");
        if (lp != std::string::npos)
        {
            const std::string inner = s.substr(lp + 2, s.size() - lp - 3);
            std::string st = noun(s.substr(lp + 1));
            // a place in parentheses: "rune of Zot (the Swamp)"
            if (st.empty() && !inner.empty())
            {
                std::string in = inner;
                if (in.compare(0, 4, "the ") == 0)
                    in = in.substr(4);
                const std::string place = noun(in);
                if (!place.empty())
                    st = "(" + place + ")";
            }
            // wand charges "(5)" stay as they are
            if (st.empty() && !inner.empty()
                && inner.find_first_not_of("0123456789") == std::string::npos)
            {
                st = s.substr(lp + 1);
            }
            if (!st.empty())
            {
                status = " " + st;
                s = s.substr(0, lp);
            }
        }
    }
    // DCSS-Korean: artefact properties or an inscription in braces stay at
    // the end ("+11 Y의 메이스 {speed, rF++}").
    std::string braces;
    if (s.size() > 3 && s.back() == '}')
    {
        const size_t lb = s.rfind(" {");
        if (lb != std::string::npos)
        {
            braces = s.substr(lb);
            s = s.substr(0, lb);
        }
    }
    status = braces + status;
    // article or count
    long count = 1;
    static const char *const arts[] = { "a ", "an ", "the ", "A ", "An ",
                                        "The " };
    bool stripped = false;
    for (const char *a : arts)
    {
        const size_t n = strlen(a);
        if (s.compare(0, n, a) == 0 && s.size() > n)
        {
            s = s.substr(n);
            stripped = true;
            break;
        }
    }
    if (!stripped && !s.empty() && isdigit(static_cast<unsigned char>(s[0])))
    {
        size_t k = 0;
        while (k < s.size() && isdigit(static_cast<unsigned char>(s[k])))
            ++k;
        if (k < s.size() && s[k] == ' ')
        {
            count = strtol(s.substr(0, k).c_str(), nullptr, 10);
            s = s.substr(k + 1);
        }
    }
    // enchantment
    std::string ench;
    if (s.size() > 2 && (s[0] == '+' || s[0] == '-')
        && isdigit(static_cast<unsigned char>(s[1])))
    {
        const size_t sp = s.find(' ');
        if (sp != std::string::npos)
        {
            ench = s.substr(0, sp + 1);
            s = s.substr(sp + 1);
        }
    }
    // "pair of gloves": the Korean noun is already the pair
    if (s.compare(0, 8, "pair of ") == 0 || s.compare(0, 9, "pairs of ") == 0)
        s = s.substr(s.find(" of ") + 4);
    if (s.empty())
        return frag;
    // bare plural without a count ("quivering stones", "magical staves"):
    // try the singular first so "staves" is not the skill name
    const bool bare_plural = count == 1 && !stripped && s.size() > 1
                             && s.back() == 's';
    std::string core = phrase(s, count != 1 || bare_plural);
    if (core.empty() && bare_plural)
        core = phrase(s, false);
    if (core.empty() || (ench.empty() && status.empty() && count == 1
                         && !stripped && core == noun(s)))
    {
        // nothing gained over the plain noun lookup done by the caller
        return core.empty() ? frag : core;
    }
    std::string out = ench + core;
    if (count != 1)
    {
        // creatures are counted with 마리 ("자칼 3마리")
        bool creature = creatures_.count(lower(s)) > 0;
        const size_t lsp = s.rfind(' ');
        const std::string head = s.substr(0, lsp == std::string::npos
                                             ? 0 : lsp + 1);
        const std::string last = s.substr(lsp == std::string::npos
                                          ? 0 : lsp + 1);
        for (const std::string &w : singulars(last))
            creature = creature || creatures_.count(lower(head + w)) > 0;
        out += " " + std::to_string(count) + (creature ? "마리" : "개");
    }
    return out + status;
}

std::string Catalog::localise_mixed(const std::string &msg) const
{
    auto is_word = [](char c) {
        return isalnum(static_cast<unsigned char>(c)) || c == '\''
               || c == '-' || c == ' ';
    };
    std::string out;
    out.reserve(msg.size());
    size_t i = 0;
    while (i < msg.size())
    {
        const unsigned char c = static_cast<unsigned char>(msg[i]);
        if (!(c < 0x80 && isalpha(c)))
        {
            out += msg[i++];
            continue;
        }
        size_t j = i;
        while (j < msg.size() && is_word(msg[j]))
            j++;
        size_t end = j;
        while (end > i && msg[end - 1] == ' ')
            end--;
        const std::string run = msg.substr(i, end - i);
        // The speech database turns @foe@ into "you" for the player.
        if (run == "you" || run == "You")
            out += "당신";
        else
            out += translate_fragment(run);
        out += msg.substr(end, j - end);
        i = j;
    }
    return out;
}

std::string Catalog::abbrevs(const std::string &text) const
{
    std::string out;
    size_t i = 0;
    while (i < text.size())
    {
        if (text[i] == ' ')
        {
            out += text[i++];
            continue;
        }
        size_t j = text.find(' ', i);
        if (j == std::string::npos)
            j = text.size();
        const std::string tok = text.substr(i, j - i);
        // name + tail of signs and digits: "Slay+3", "rF++", "Will-", "rC+,"
        size_t k = tok.size();
        while (k > 1 && std::strchr("+-0123456789:,", tok[k - 1]))
            --k;
        auto e = exact.find("abbrev:" + tok.substr(0, k));
        out += e != exact.end() ? e->second + tok.substr(k) : tok;
        i = j;
    }
    return out;
}

} // namespace l10n
