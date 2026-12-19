/**
 * @file
 * @brief DCSS-Korean: output-side message localisation core.
 */
#include "l10n-core.h"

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
        if (t == table::nouns)
        {
            nouns_[lower(k)] = v;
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
        return !p.verb_hole[hole] || is_verb(caps[p.holes[hole]]);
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
        if ((!p.verb_hole[hole] || is_verb(caps[p.holes[hole]]))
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
    std::string out;
    const std::string &t = p.tmpl;
    for (size_t i = 0; i < t.size();)
    {
        int idx;
        std::string particle;
        const size_t after = t[i] == '{' ? parse_hole(t, i, &idx, &particle)
                                         : std::string::npos;
        if (after == std::string::npos)
        {
            out += t[i++];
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
        i = after;
    }
    return out;
}

std::string Catalog::translate_impl(const std::string &msg, int depth) const
{
    if (msg.empty() || depth > 4)
        return msg;
    auto it = exact.find(msg);
    if (it != exact.end())
        return it->second;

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
    auto try_list = [&](const std::vector<size_t> &list, std::string &out) {
        for (size_t i : list)
            if (match(patterns[i], msg, caps) && !spans_sentences(caps))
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
    if (bf != by_first.end() && try_list(bf->second, out))
        return out;
    if (try_list(leading, out))
        return out;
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
    // "...!!!" -> try "...." first and put the original run back, so a
    // trailing punctuation hole ("{2}{3}") captures the '.' and not part of
    // the '!' run. DCSS-Korean
    const size_t bang = msg.find_last_not_of('!');
    if (bang != std::string::npos && bang + 1 < msg.size())
    {
        const std::string run = msg.substr(bang + 1);
        const std::string dotted = msg.substr(0, bang + 1) + ".";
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
    // A fragment may itself be a composed phrase ("{0} of {1}").
    std::string r = translate_impl(frag, depth);
    if (r != frag)
        return r;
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

} // namespace l10n
