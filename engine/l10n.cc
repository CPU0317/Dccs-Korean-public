/**
 * @file
 * @brief DCSS-Korean: game-side glue for output localisation.
 */
#include "AppHdr.h"

#include "l10n.h"

#include <cstring>
#include <fstream>
#include <memory>
#include <sstream>

#include "files.h"
#include "l10n-core.h"
#include "options.h"

namespace l10n
{

static std::unique_ptr<Catalog> _catalog;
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
        if (_starts_with(file, "nouns"))
            t = Catalog::table::nouns;
        else if (_starts_with(file, "verbs"))
            t = Catalog::table::verbs;
        else if (_starts_with(file, "messages"))
            t = Catalog::table::messages;
        else
            continue;
        if (_read_file(dir + "/" + file, text))
            _catalog->load(text, t);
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
    _loaded_lang.clear();
}

} // namespace l10n
