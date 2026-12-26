#include "words.h"

namespace words {
namespace {
const char* const kTags[Count] = {"en", "fr", "de", "it", "es", "pt", "pl", "ru"};
const char* const kWords[Count][Total] = {
    {"SANDBOX", "SANDBOX · nothing is saved", "SANDBOX NOT POSSIBLE", "SANDBOX PICKED",
     "A save got through. Quit the game: your save from before goes back at the next start.",
     "A save got through. Put the copy back from ViceHook's menu.",
     "A save got through. Your saves from before are in %LOCALAPPDATA%\\SandboxMode\\copies",
     "The sandbox can't open: saves can't be blocked here. This is your story.",
     "The sandbox can't open: your saves couldn't be copied. This is your story.",
     "Copying your saves...", "Kerosene's menu: F4, or RB + d-pad left."},
    {"BAC À SABLE", "BAC À SABLE · rien n'est sauvegardé", "BAC À SABLE IMPOSSIBLE", "BAC À SABLE CHOISI",
     "Une sauvegarde est passée. Quitte le jeu : ta partie d'avant sera remise au prochain lancement.",
     "Une sauvegarde est passée. Remets la copie depuis le menu de ViceHook.",
     "Une sauvegarde est passée. Ta partie d'avant est dans %LOCALAPPDATA%\\SandboxMode\\copies",
     "Bac à sable impossible : les sauvegardes ne peuvent pas être bloquées ici. Tu es dans ton histoire.",
     "Bac à sable impossible : ta partie n'a pas pu être copiée. Tu es dans ton histoire.",
     "Copie de ta partie...", "Menu Kerosene : F4, ou R1 + flèche gauche."},
    {"SANDBOX", "SANDBOX · nichts wird gespeichert", "SANDBOX NICHT MÖGLICH", "SANDBOX GEWÄHLT",
     "Ein Spielstand wurde gespeichert. Beende das Spiel: Der vorherige Stand kommt beim nächsten Start zurück.",
     "Ein Spielstand wurde gespeichert. Stelle die Kopie im Menü von ViceHook wieder her.",
     "Ein Spielstand wurde gespeichert. Der vorherige Stand liegt in %LOCALAPPDATA%\\SandboxMode\\copies",
     "Sandbox nicht möglich: Speichern lässt sich hier nicht sperren. Das ist deine Story.",
     "Sandbox nicht möglich: Deine Spielstände konnten nicht kopiert werden. Das ist deine Story.",
     "Spielstände werden kopiert...", "Kerosene-Menü: F4 oder RB + Steuerkreuz links."},
    {"SANDBOX", "SANDBOX · niente viene salvato", "SANDBOX NON DISPONIBILE", "SANDBOX SCELTA",
     "Un salvataggio è passato. Chiudi il gioco: la partita di prima tornerà al prossimo avvio.",
     "Un salvataggio è passato. Ripristina la copia dal menu di ViceHook.",
     "Un salvataggio è passato. La partita di prima è in %LOCALAPPDATA%\\SandboxMode\\copies",
     "Sandbox non disponibile: qui i salvataggi non si possono bloccare. Questa è la tua storia.",
     "Sandbox non disponibile: impossibile copiare i salvataggi. Questa è la tua storia.",
     "Copia dei salvataggi...", "Menu di Kerosene: F4, o RB + croce sinistra."},
    {"SANDBOX", "SANDBOX · no se guarda nada", "SANDBOX NO DISPONIBLE", "SANDBOX ELEGIDO",
     "Se ha guardado una partida. Cierra el juego: tu partida anterior volverá en el próximo inicio.",
     "Se ha guardado una partida. Restaura la copia desde el menú de ViceHook.",
     "Se ha guardado una partida. Tu partida anterior está en %LOCALAPPDATA%\\SandboxMode\\copies",
     "Sandbox no disponible: aquí no se puede bloquear el guardado. Esta es tu historia.",
     "Sandbox no disponible: no se han podido copiar tus partidas. Esta es tu historia.",
     "Copiando tus partidas...", "Menú de Kerosene: F4, o RB + cruceta izquierda."},
    {"SANDBOX", "SANDBOX · nada é salvo", "SANDBOX INDISPONÍVEL", "SANDBOX ESCOLHIDO",
     "Um jogo foi salvo. Feche o jogo: seu progresso anterior volta na próxima vez.",
     "Um jogo foi salvo. Restaure a cópia no menu do ViceHook.",
     "Um jogo foi salvo. Seu progresso anterior está em %LOCALAPPDATA%\\SandboxMode\\copies",
     "Sandbox indisponível: não dá para bloquear o salvamento aqui. Esta é a sua história.",
     "Sandbox indisponível: não foi possível copiar seus jogos salvos. Esta é a sua história.",
     "Copiando seus jogos salvos...", "Menu do Kerosene: F4, ou RB + direcional para a esquerda."},
    {"SANDBOX", "SANDBOX · nic nie jest zapisywane", "SANDBOX NIEDOSTĘPNY", "WYBRANO SANDBOX",
     "Gra została zapisana. Wyjdź z gry: poprzedni zapis wróci przy następnym uruchomieniu.",
     "Gra została zapisana. Przywróć kopię w menu ViceHook.",
     "Gra została zapisana. Poprzedni zapis jest w %LOCALAPPDATA%\\SandboxMode\\copies",
     "Sandbox niedostępny: nie można tu zablokować zapisów. To jest twoja fabuła.",
     "Sandbox niedostępny: nie udało się skopiować zapisów. To jest twoja fabuła.",
     "Kopiowanie zapisów...", "Menu Kerosene: F4 lub RB + strzałka w lewo."},
    {"ПЕСОЧНИЦА", "ПЕСОЧНИЦА · ничего не сохраняется", "ПЕСОЧНИЦА НЕДОСТУПНА", "ВЫБРАНА ПЕСОЧНИЦА",
     "Игра была сохранена. Выйдите из игры: прежнее сохранение вернётся при следующем запуске.",
     "Игра была сохранена. Восстановите копию в меню ViceHook.",
     "Игра была сохранена. Прежнее сохранение здесь: %LOCALAPPDATA%\\SandboxMode\\copies",
     "Песочница недоступна: здесь нельзя заблокировать сохранения. Это ваша история.",
     "Песочница недоступна: не удалось скопировать сохранения. Это ваша история.",
     "Копирование сохранений...", "Меню Kerosene: F4 или RB + крестовина влево."},
};
}  // namespace

Lang ofLocale(const std::wstring& locale) {
    for (int i = 0; i < Count; ++i)
        if (locale.size() >= 2 && (locale[0] | 32) == kTags[i][0] && (locale[1] | 32) == kTags[i][1]) return Lang(i);
    return English;
}
Lang ofSettings(const std::string& word, Lang otherwise) {
    static const struct { const char* start; Lang lang; } kSettings[] = {
        {"Settings", English}, {"SETTINGS", English}, {"Param", French}, {"PARAM", French}, {"Einst", German}, {"EINST", German},
        {"Impost", Italian}, {"IMPOST", Italian}, {"Ajust", Spanish}, {"AJUST", Spanish}, {"Configuraci", Spanish}, {"CONFIGURACI", Spanish},
        {"Opciones", Spanish}, {"OPCIONES", Spanish}, {"Configura\xC3\xA7", Portuguese}, {"CONFIGURA\xC3\x87", Portuguese}, {"Defini", Portuguese}, {"DEFINI", Portuguese},
        {"Ustaw", Polish}, {"USTAW", Polish}, {"\xD0\x9D\xD0\xB0\xD1\x81\xD1\x82", Russian}, {"\xD0\x9D\xD0\x90\xD0\xA1\xD0\xA2", Russian}};
    for (const auto& s : kSettings)
        if (word.rfind(s.start, 0) == 0) return s.lang;
    return word.empty() ? otherwise : English;  // a language without words here
}
const char* tag(Lang lang) { return kTags[lang]; }
Lang ofTag(const std::string& t, Lang otherwise) {
    for (int i = 0; i < Count; ++i)
        if (t == kTags[i]) return Lang(i);
    return otherwise;
}
const char* get(Lang lang, Id id) { return kWords[lang][id]; }
}  // namespace words
