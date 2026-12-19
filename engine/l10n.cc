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

#include "files.h"
#include "l10n-core.h"
#include "options.h"

namespace l10n
{

static std::unique_ptr<Catalog> _catalog;
static std::unique_ptr<Catalog> _ui_catalog;
static std::string _loaded_lang;

static bool _read_file(const std::string &path, std::string &out)
{
    std::ifstream in(path, std::ios::binary);
    if (!in)
        return false;
    std::ostringstream ss;
    ss << in.rdbuf();
    out = ss.str();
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
        else
            continue;
        if (!_read_file(dir + "/" + file, text))
            continue;
        // DCSS-Korean: nouns serve both catalogs; ui*.txt patterns only
        // the UI one.
        if (!ui)
            _catalog->load(text, t);
        if (ui || t == Catalog::table::nouns
            || t == Catalog::table::creatures)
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
    const Catalog *cat = _get_catalog();
    if (!cat || cat->size() == 0)
        return msg;
    const size_t head = _leading_tags(msg);
    const size_t tail = _trailing_tags(msg, head);
    const std::string body = msg.substr(head, msg.size() - head - tail);
    std::string translated = cat->translate(body);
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

std::string localise_ui(const std::string &text)
{
    if (!_has_letter(text))
        return text;
    if (!_get_catalog() || !_ui_catalog)
        return text;
    const size_t a = text.find_first_not_of(' ');
    const size_t b = text.find_last_not_of(' ');
    const std::string core = text.substr(a, b - a + 1);
    // Already translated (the same text can be drawn more than once).
    if (has_hangul(core))
        return text;
    std::string t = _ui_catalog->size() ? _ui_catalog->translate(core)
                                        : core;
    // A bare name (god, species, monster, spell) on its own.
    if (t == core)
    {
        // Only take a real translation: translate_fragment() also drops a
        // leading article ("a - " would become "-").
        const std::string f = _ui_catalog->translate_fragment(core);
        if (has_hangul(f))
            t = f;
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
    if (!tail.empty())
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

void reset()
{
    _catalog.reset();
    _ui_catalog.reset();
    _loaded_lang.clear();
}

} // namespace l10n
