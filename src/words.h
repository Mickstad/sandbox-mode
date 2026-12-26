// What the player reads, in the game's language.
#pragma once
#include <string>

namespace words {
enum Lang { English, French, German, Italian, Spanish, Portuguese, Polish, Russian, Count };
enum Id { Name, Nothing, Impossible, Picked, Leak, LeakAlone, LeakOwn, NoHold, NoCopy, Copying, Kerosene, Total };

// Of a locale name ("fr-FR") or "" ; English for a language without words here.
Lang ofLocale(const std::wstring& locale);
// Of the game's own word for "Settings"; OTHERWISE for a word not known.
Lang ofSettings(const std::string& word, Lang otherwise);
const char* tag(Lang lang);           // "fr"
Lang ofTag(const std::string& tag, Lang otherwise);
const char* get(Lang lang, Id id);    // UTF-8
}  // namespace words
