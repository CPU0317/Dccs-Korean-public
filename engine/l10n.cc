/**
 * @file
 * @brief DCSS-Korean: game-side glue for output localisation.
 */
#include "AppHdr.h"

#include "l10n.h"

#include <cstring>
#include <fstream>
#include <algorithm>
#include <cstdlib>
#include <memory>
#include <set>
#include <sstream>
#include <utility>
#include <vector>

#include "files.h"
#include "l10n-core.h"
#include "options.h"
#include "syscalls.h"

namespace l10n
{

static std::unique_ptr<Catalog> _catalog;
static std::unique_ptr<Catalog> _ui_catalog;
static std::string _loaded_lang;

// DCSS-Korean: read through fopen_u() so Android packaged assets
// ("ANDROID_ASSETS/dat/strings/ko/...") open too; std::ifstream only sees
// real files, which left the Android build untranslated.
static bool _read_file(const std::string &path, std::string &out)
{
    FILE *f = fopen_u(path.c_str(), "rb");
    if (!f)
        return false;
    out.clear();
    char buf[8192];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0)
        out.append(buf, n);
    fclose(f);
    return true;
}

static bool _starts_with(const std::string &s, const char *prefix)
{
    return s.compare(0, strlen(prefix), prefix) == 0;
}

static bool _ends_with(const std::string &s, const char *suffix)
{
    const size_t n = strlen(suffix);
    return s.size() >= n && s.compare(s.size() - n, n, suffix) == 0;
}

static const Catalog *_get_catalog()
{
    const char *lang = Options.lang_name;
    if (!lang || !*lang)
        return nullptr;
    if (_catalog && _loaded_lang == lang)
        return _catalog.get();

    _catalog.reset(new Catalog());
    _ui_catalog.reset(new Catalog());
    _loaded_lang = lang;
    // Every nouns*.txt, verbs*.txt and messages*.txt in dat/strings/<lang>/
    // is loaded, in file-name order, so translators can split work across
    // files.
    const std::string dir = datafile_path(std::string("strings/") + lang,
                                          false, false, dir_exists);
    if (dir.empty())
        return _catalog.get();
    std::string text;
    for (const std::string &file : get_dir_files_sorted(dir))
    {
        if (!_ends_with(file, ".txt"))
            continue;
        Catalog::table t;
        bool ui = false;
        if (_starts_with(file, "nouns-monsters"))
            t = Catalog::table::creatures;
        else if (_starts_with(file, "nouns"))
            t = Catalog::table::nouns;
        else if (_starts_with(file, "verbs"))
            t = Catalog::table::verbs;
        else if (_starts_with(file, "messages"))
            t = Catalog::table::messages;
        else if (_starts_with(file, "ui"))
        {
            t = Catalog::table::messages;
            ui = true;
        }
        // DCSS-Korean: text shown both as a message and on a screen
        // (god powers): loaded into both catalogs.
        else if (_starts_with(file, "shared"))
            t = Catalog::table::messages;
        else
            continue;
        if (!_read_file(dir + "/" + file, text))
            continue;
        // DCSS-Korean: nouns serve both catalogs; ui*.txt patterns only
        // the UI one.
        if (!ui)
            _catalog->load(text, t);
        if (ui || t == Catalog::table::nouns
            || t == Catalog::table::creatures || _starts_with(file, "shared"))
            _ui_catalog->load(text, t);
    }
    return _catalog.get();
}

// Split leading colour tags ("<lightgrey><red>") from the message body.
static size_t _leading_tags(const std::string &s)
{
    size_t i = 0;
    while (i < s.size() && s[i] == '<')
    {
        const size_t close = s.find('>', i);
        if (close == std::string::npos || s.compare(i, 2, "<<") == 0)
            break;
        i = close + 1;
    }
    return i;
}

// Length of trailing tags ("</red>") at the end of the message body.
static size_t _trailing_tags(const std::string &s, size_t from)
{
    size_t end = s.size();
    while (end > from && s[end - 1] == '>')
    {
        const size_t open = s.rfind('<', end - 1);
        if (open == std::string::npos || open < from
            || (open > 0 && s[open - 1] == '<'))
        {
            break;
        }
        end = open;
    }
    return s.size() - end;
}

std::string localise_message(const std::string &msg)
{
    // DCSS-Korean: developer aid; DCSS_L10N_MSG_LOG=<file> records every
    // message as the game sends it (with colour tags).
    {
        static const char *log = getenv("DCSS_L10N_MSG_LOG");
        if (log && *log)
            std::ofstream(log, std::ios::app) << msg << "\n";
    }
    const Catalog *cat = _get_catalog();
    if (!cat || cat->size() == 0)
        return msg;
    // DCSS-Korean: "You encounter a bat and a kobold.\nThe kobold is
    // wielding ..." is one message of several lines; translate each line.
    if (msg.find('\n') != std::string::npos)
    {
        std::string out;
        size_t at = 0;
        while (true)
        {
            const size_t nl = msg.find('\n', at);
            const std::string line = msg.substr(at, nl == std::string::npos
                                                    ? std::string::npos
                                                    : nl - at);
            out += line.empty() ? line : localise_message(line);
            if (nl == std::string::npos)
                break;
            out += '\n';
            at = nl + 1;
        }
        return out;
    }
    const size_t head = _leading_tags(msg);
    const size_t tail = _trailing_tags(msg, head);
    const std::string body = msg.substr(head, msg.size() - head - tail);
    // DCSS-Korean: item names coloured inside a message ("You see here
    // <lightblue>a +0 dagger</lightblue>."): translate the plain text, then
    // put each colour back around the Korean of its span.
    if (msg.find("</") != std::string::npos
        && msg.find("<<") == std::string::npos
        && msg.find("</", head) < msg.size() - tail)
    {
        const std::string &src = msg;
        std::string plain;
        std::vector<std::pair<std::string, std::string>> spans; // tag, text
        bool ok = true;
        // a colour that runs to the end of the line ("<lightgrey>a +0
        // dagger; <darkgrey>a kobold corpse</darkgrey>") stays in front
        const size_t lead = _leading_tags(src);
        std::string prefix;
        for (size_t i = 0; i < lead;)
        {
            const size_t close = src.find('>', i);
            const std::string tag = src.substr(i + 1, close - i - 1);
            if (src.find("</" + tag + ">", close) != std::string::npos)
                break;
            prefix += src.substr(i, close + 1 - i);
            i = close + 1;
        }
        for (size_t i = prefix.size(); i < src.size();)
        {
            if (src[i] != '<')
            {
                plain += src[i++];
                continue;
            }
            const size_t close = src.find('>', i);
            if (close == std::string::npos || src[i + 1] == '/')
            {
                ok = false;
                break;
            }
            const std::string tag = src.substr(i + 1, close - i - 1);
            const std::string end_tag = "</" + tag + ">";
            const size_t end = src.find(end_tag, close + 1);
            if (end == std::string::npos
                || src.find('<', close + 1) != end)
            {
                ok = false;
                break;
            }
            const std::string text = src.substr(close + 1, end - close - 1);
            spans.emplace_back(tag, text);
            plain += text;
            i = end + end_tag.size();
        }
        if (ok && !spans.empty())
        {
            const std::string t = localise_message(plain);
            if (t != plain)
            {
                std::string out = t;
                size_t from = 0;
                for (const auto &sp : spans)
                {
                    std::string k = cat->translate_fragment(sp.second);
                    size_t at = out.find(k, from);
                    if (at == std::string::npos || k.empty())
                        continue;
                    const std::string open = "<" + sp.first + ">";
                    out.insert(at + k.size(), "</" + sp.first + ">");
                    out.insert(at, open);
                    from = at + open.size() + k.size() + sp.first.size() + 3;
                }
                return prefix + out;
            }
        }
    }
    std::string translated = cat->translate(body);
    // DCSS-Korean: a line that is only item names ("a +0 club; 2 stones",
    // after "Things that are here:").
    if (translated == body && !has_hangul(body))
    {
        const std::string items = cat->translate_item(body);
        if (has_hangul(items))
            translated = items;
    }
    if (translated == body)
    {
        // DCSS-Korean: Korean text from the speech database with English
        // names substituted into it.
        if (!has_hangul(body))
            return msg;
        translated = cat->localise_mixed(body);
    }
    return msg.substr(0, head) + resolve_inline_josa(translated)
           + msg.substr(msg.size() - tail);
}

static bool _has_letter(const std::string &s)
{
    for (char c : s)
        if (isalpha(static_cast<unsigned char>(c)))
            return true;
    return false;
}

static void _log_untranslated(const std::string &s)
{
    static const char *path = getenv("DCSS_L10N_UI_LOG");
    if (!path || !*path)
        return;
    static std::set<std::string> seen;
    if (!seen.insert(s).second)
        return;
    std::ofstream out(path, std::ios::app);
    out << s << "\n";
}

// Display columns: Hangul and other East Asian wide characters take two.
static int _columns(const std::string &s)
{
    int w = 0;
    for (size_t i = 0; i < s.size();)
    {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        int len = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
        char32_t cp = 0;
        if (len == 3 && i + 2 < s.size())
        {
            cp = ((c & 0x0F) << 12)
                 | ((static_cast<unsigned char>(s[i + 1]) & 0x3F) << 6)
                 | (static_cast<unsigned char>(s[i + 2]) & 0x3F);
        }
        const bool wide = (cp >= 0x1100 && cp <= 0x115F)
                          || (cp >= 0x2E80 && cp <= 0xA4CF)
                          || (cp >= 0xAC00 && cp <= 0xD7A3)
                          || (cp >= 0xF900 && cp <= 0xFAFF)
                          || (cp >= 0xFF00 && cp <= 0xFF60);
        w += wide ? 2 : 1;
        i += len;
    }
    return w;
}


// DCSS-Korean: width on screen without formatted_string colour tags.
static int _visible_columns(const std::string &s)
{
    std::string plain;
    for (size_t i = 0; i < s.size(); ++i)
    {
        if (s[i] == '<' && i + 1 < s.size() && s[i + 1] != '<')
        {
            const size_t e = s.find('>', i);
            if (e != std::string::npos)
            {
                i = e;
                continue;
            }
        }
        plain += s[i];
    }
    return _columns(plain);
}

// One table cell ("<lightgrey>Shock", "Conjuration/Air", "a - Shock"):
// a Korean translation, or the cell unchanged.
static std::string _localise_cell(const std::string &cell)
{
    // a trailing line break stays outside the translated text
    if (!cell.empty() && (cell.back() == '\n' || cell.back() == ' '))
    {
        const size_t e = cell.find_last_not_of(" \n");
        if (e == std::string::npos)
            return cell;
        return _localise_cell(cell.substr(0, e + 1)) + cell.substr(e + 1);
    }
    // leading colour tags stay in front
    size_t body = 0;
    while (body < cell.size() && cell[body] == '<'
           && body + 1 < cell.size() && cell[body + 1] != '<')
    {
        const size_t e = cell.find('>', body);
        if (e == std::string::npos)
            break;
        body = e + 1;
    }
    std::string lead = cell.substr(0, body);
    std::string text = cell.substr(body);
    // hotkey prefix "a - "
    // (also "a + " selected and "a # " partly selected)
    if (text.size() > 4 && text[1] == ' '
        && (text[2] == '-' || text[2] == '+' || text[2] == '#')
        && text[3] == ' ')
    {
        const std::string rest = _localise_cell(text.substr(4));
        return rest == text.substr(4) ? cell : lead + text.substr(0, 4) + rest;
    }
    // a map glyph before the name ("(?) a scroll labelled X", "(>) an
    // escape hatch"): keep it
    if (text.size() > 4 && text[0] == '(')
    {
        const size_t rp = text.find(") ");
        if (rp != std::string::npos && rp >= 2 && rp <= 4)
        {
            const std::string rest = _localise_cell(text.substr(rp + 2));
            return rest == text.substr(rp + 2) ? cell
                   : lead + text.substr(0, rp + 2) + rest;
        }
    }
    if (!_has_letter(text) || has_hangul(text))
        return cell;
    auto one = [](const std::string &w) {
        std::string t = _ui_catalog->translate(w);
        if (t == w && w.size() > 2)
            t = _ui_catalog->translate_fragment(w);
        return has_hangul(t) ? resolve_inline_josa(t) : w;
    };
    std::string t = one(text);
    if (t == text && text.find('/') != std::string::npos
        && text.find(' ') == std::string::npos)
    {
        // "Conjuration/Air"
        std::string out;
        size_t at = 0;
        while (true)
        {
            const size_t sl = text.find('/', at);
            const std::string part = text.substr(at, sl == std::string::npos
                                                     ? std::string::npos
                                                     : sl - at);
            const std::string tp = one(part);
            if (tp == part)
                return cell;
            out += tp;
            if (sl == std::string::npos)
                break;
            out += '/';
            at = sl + 1;
        }
        t = out;
    }
    return t == text ? cell : lead + t;
}


std::string localise_ui(const std::string &text);

// DCSS-Korean: text with colour tags inside ("<w>a</w> - <lightgreen>+0
// dagger</lightgreen>", "<darkgrey>(no amulet)</darkgrey>"): translate the
// text between the tags piece by piece, keeping the tags.
static std::string _localise_runs(const std::string &core)
{
    std::vector<std::string> parts;   // alternating text, tag, text, ...
    std::string run;
    bool tagged = false;
    for (size_t i = 0; i < core.size(); ++i)
    {
        if (core[i] == '<' && i + 1 < core.size() && core[i + 1] != '<')
        {
            const size_t e = core.find('>', i);
            if (e != std::string::npos)
            {
                parts.push_back(run);
                parts.push_back(core.substr(i, e - i + 1));
                run.clear();
                tagged = true;
                i = e;
                continue;
            }
        }
        run += core[i];
        if (core[i] == '<' && i + 1 < core.size() && core[i + 1] == '<')
            run += core[++i];
    }
    parts.push_back(run);
    if (!tagged)
        return core;
    std::string out;
    bool changed = false;
    for (size_t i = 0; i < parts.size(); ++i)
    {
        if (i % 2 == 0 && _has_letter(parts[i]))
        {
            const std::string t = localise_ui(parts[i]);
            changed = changed || t != parts[i];
            out += t;
        }
        else
            out += parts[i];
    }
    return changed ? out : core;
}

// DCSS-Korean: a table row whose columns are padded with spaces
// ("a - Shock          Conjuration/Air     6%    1"): translate each cell
// and keep every column at its original screen position.
static std::string _localise_columns(const std::string &core)
{
    if (core.find("  ") == std::string::npos)
        return core;
    struct cell { std::string text; int col; };
    std::vector<cell> cells;
    size_t i = 0;
    while (i < core.size())
    {
        const size_t start = core.find_first_not_of(' ', i);
        if (start == std::string::npos)
            break;
        size_t end = core.find("  ", start);
        if (end == std::string::npos)
            end = core.size();
        cells.push_back({core.substr(start, end - start),
                         _visible_columns(core.substr(0, start))});
        i = end;
    }
    bool changed = false;
    std::string out;
    int col = 0;
    for (const cell &c : cells)
    {
        const std::string t = _localise_cell(c.text);
        changed = changed || t != c.text;
        if (c.col > col)
            out.append(c.col - col, ' ');
        else if (!out.empty())
            out += ' ';
        out += t;
        col = _visible_columns(out);
    }
    return changed ? out : core;
}

std::string localise_ui(const std::string &text)
{
    if (!_has_letter(text))
        return text;
    if (!_get_catalog() || !_ui_catalog)
        return text;
    // DCSS-Korean: line breaks around the text ("no status effects\n")
    // stay outside the key, like spaces.
    const size_t a = text.find_first_not_of(" \n");
    const size_t b = text.find_last_not_of(" \n");
    const std::string core = text.substr(a, b - a + 1);
    // Already translated (the same text can be drawn more than once).
    // DCSS-Korean: a row whose first column is already Korean ("독저항:
    // It protects you from poison.") still gets its English columns.
    if (has_hangul(core))
    {
        const std::string c = _has_letter(core) ? _localise_columns(core)
                                                : core;
        if (c == core)
            return text;
        return text.substr(0, a) + resolve_inline_josa(c)
               + text.substr(b + 1);
    }
    std::string t = _ui_catalog->size() ? _ui_catalog->translate(core)
                                        : core;
    // A bare name (god, species, monster, spell) on its own.
    // A one- or two-letter piece is a hotkey or a branch letter ("D"),
    // never a name to translate.
    if (t == core && core.size() > 2)
    {
        // Only take a real translation: translate_fragment() also drops a
        // leading article ("a - " would become "-").
        const std::string f = _ui_catalog->translate_fragment(core);
        if (has_hangul(f))
            t = f;
    }
    // a description ending in a full stop ("A staircase leading out of
    // the dungeon.")
    if (t == core && core.size() > 3 && core.back() == '.'
        && core[core.size() - 2] != '.')
    {
        const std::string stem = core.substr(0, core.size() - 1);
        const std::string f = _ui_catalog->translate_fragment(stem);
        if (has_hangul(f))
            t = f + ".";
    }
    // the rest of a list row after a coloured map glyph: "a - (" + glyph
    // + ") a parchment of Magic Dart" reaches us as three pieces
    if (t == core && core.size() > 4 && core.compare(0, 2, ") ") == 0)
    {
        const std::string rest = _localise_cell(core.substr(2));
        if (rest != core.substr(2))
            t = ") " + rest;
    }
    if (t == core)
        t = _localise_runs(core);
    if (t == core)
        t = _localise_columns(core);
    // DCSS-Korean: a comma list of names ("bat-form, flying, very quick",
    // "extremely fast, flying, no casting,"): every item on its own; taken
    // only when every item has a translation.
    if (t == core && core.find(", ") != std::string::npos)
    {
        std::string body = core;
        const bool comma = body.back() == ',';
        if (comma)
            body.pop_back();
        std::string out;
        bool all = true;
        size_t pos = 0;
        while (all)
        {
            const size_t e = body.find(", ", pos);
            const std::string item = body.substr(pos, e == std::string::npos
                                                      ? std::string::npos
                                                      : e - pos);
            const std::string ti = item.empty() ? item : localise_ui(item);
            if (!has_hangul(ti))
                all = false;
            out += ti;
            if (e == std::string::npos)
                break;
            out += ", ";
            pos = e + 2;
        }
        if (all)
            t = out + (comma ? "," : "");
    }
    // DCSS-Korean: a whole piece in parentheses ("(boots unavailable)",
    // "(You have a pair of horns on your head.)"): translate the inside.
    if (t == core && core.size() > 3 && core.front() == '('
        && core.back() == ')')
    {
        const std::string inner = core.substr(1, core.size() - 2);
        const std::string ti = localise_ui(inner);
        if (ti != inner)
            t = "(" + ti + ")";
    }
    // DCSS-Korean: a message shown again on a screen (message history,
    // shop gold line, notes): try the message catalog as well.
    if (t == core && _catalog && _catalog->size())
    {
        const std::string m = _catalog->translate(core);
        if (has_hangul(m))
            t = m;
    }
    if (t == core)
    {
        _log_untranslated(core);
        return text;
    }
    t = resolve_inline_josa(t);
    // DCSS-Korean: text padded with trailing spaces to a column width
    // (chop_string(..., pad = true)) keeps that width after translation.
    std::string tail = text.substr(b + 1);
    if (!tail.empty() && tail.find('\n') == std::string::npos)
    {
        const int delta = _columns(t) - _columns(core);
        if (delta > 0)
            tail.erase(0, std::min<size_t>(delta, tail.size() - 1));
        else if (delta < 0)
            tail.append(-delta, ' ');
    }
    return text.substr(0, a) + t + tail;
}

std::string localise_fragment(const std::string &frag)
{
    const Catalog *cat = _get_catalog();
    if (!cat)
        return frag;
    return cat->translate_fragment(frag);
}

// DCSS-Korean: see l10n.h.
std::string localise_abbrevs(const std::string &text)
{
    if (!_get_catalog() || !_ui_catalog)
        return text;
    return _ui_catalog->abbrevs(text);
}

void reset()
{
    _catalog.reset();
    _ui_catalog.reset();
    _loaded_lang.clear();
}

} // namespace l10n
