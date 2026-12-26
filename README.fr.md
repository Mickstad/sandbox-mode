# Sandbox Mode · Bac à sable

[English](README.md) · **Français**

Un **bac à sable** pour le mode histoire hors ligne de GTA VI, à choisir directement sur l'écran d'accueil du jeu. Fais-y ce que tu veux : rien n'est sauvegardé, et ton histoire reste comme elle était.

![Le bac à sable sur l'écran d'accueil du jeu](docs/menu-pad.png)

*Capture réelle, prise dans le jeu.*

## Ce qu'il fait

| Sur l'écran d'accueil | Tes mods | Sauvegardes |
|---|---|---|
| **Bac à sable** : Carré, X, Y ou la touche B | Tous | Bloquées |
| **Histoire** : Croix ou A, comme d'habitude | Aucun, sauf ceux que tu choisis | Normales |

- **Rien n'est sauvegardé.** Les sauvegardes automatiques et celles du menu pause sont bloquées jusqu'à ce que tu quittes.
- **Tes mods restent hors de ton histoire.** Un menu de triche peut rester dans le bac à sable, et un petit mod d'aide se charger dans les deux.
- **Une copie de sécurité.** Tes sauvegardes sont copiées avant l'ouverture du bac à sable. Si l'une passait quand même, cette copie est remise au prochain lancement avec ViceHook, et le jeu te prévient. Avec un launcher que ViceHook ne connaît pas, comme Tequila, le mod fait sa propre copie dans `%LOCALAPPDATA%\SandboxMode\copies` et te dit où elle est.
- **Il ne s'ouvre pas s'il n'est pas sûr.** Si les sauvegardes ne peuvent pas être bloquées ou copiées chez toi, tu arrives dans ton histoire avec un message.

L'icône suit ce que tu utilises pour jouer, et le texte suit la langue du jeu : français, anglais, allemand, italien, espagnol, portugais, polonais et russe.

![Les icônes et quelques langues](docs/buttons-and-languages.png)

*Dessiné par le code du mod : PlayStation, Xbox, Switch et clavier, puis français et russe.*

## Installation

Il te faut Windows, un launcher qui fait tourner le jeu, et [ViceHook](https://github.com/0x000NULL/vicehook) 0.32.0 ou plus récent dans son dossier de mods.

1. Télécharge `SandboxMode-0.5.1.zip` dans les [versions](../../releases/latest) et décompresse-le où tu veux.
2. Ferme le jeu et ouvre **`SandboxModeSetup.exe`**.
3. Choisis le dossier de ton launcher et clique sur **Installer**. Tes mods sont rangés dans le dossier du mod.
4. Coche les mods à charger dans le bac à sable et ceux à charger dans l'histoire.

![Le programme d'installation](docs/setup-fr.png)

**Désinstaller**, dans la même fenêtre, remet chaque mod à sa place. Le programme n'est pas signé, donc Windows peut t'avertir la première fois. Tout son code est ici, dans [`setup`](setup).

Pour un menu avec plein de choses à faire, ajoute [Kerosene](https://github.com/ACDevkit/Kerosene).

<details>
<summary><b>Installation à la main</b></summary>

Copie le contenu de `Installation manuelle - Manual install\mods` à côté de `ViceHook.dll`. Déplace ensuite tes mods `.asi`, avec leurs dossiers, dans `SandboxMode\mods`. Un mod laissé à côté de `ViceHook.dll` se charge dans les deux cas.

`SandboxMode\SandboxMode.ini` dit quels mods se chargent. Sans ligne, tous se chargent dans le bac à sable et aucun dans l'histoire :

```ini
[sandbox]
Un Mod.asi = 0
[story]
Une Aide.asi = 1
```

Garde le nom `SandboxMode.asi`.

</details>

## À savoir

- **Essayé avec :** VODKA Continued 1.1.1, Tequila 0.7.1 et larp-more-better 0.9.1 (sa version native), Windows 11, version 1.0.2.1 du jeu, un clavier, et une manette de type Xbox sur le premier. Les autres launchers, les manettes PlayStation et Switch et les autres langues n'ont pas encore été essayés en jeu. [Dis-moi](../../issues) ce que ça donne chez toi.
- Pour passer du bac à sable à ton histoire, quitte le jeu et relance-le.
- Garde ta propre copie de tes sauvegardes, comme avec tout mod.
- Mode histoire hors ligne seulement.

## Un problème ?

- **Pas de « Bac à sable » sur l'écran d'accueil :** cherche `Sandbox Mode` dans `ViceHook.log`, à côté de `ViceHook.dll`. Si rien ne peut s'afficher sur cet écran, le mod pose la question une fois la partie chargée.
- **Un mod se charge encore dans l'histoire :** il est resté à côté de `ViceHook.dll`. Ouvre le programme d'installation et clique sur « Ranger les mods ».
- **Autre chose :** ouvre une [discussion](../../issues) avec le nom de ton launcher et `ViceHook.log`. Relis ce fichier avant : il contient des noms de dossiers de ton PC.

## Crédits

Par **Mickstad**, sous [licence MIT](LICENSE). [ViceHook](https://github.com/0x000NULL/vicehook) (MIT) fait le plus dur : bloquer et copier les sauvegardes. Kerosene est un mod séparé, par ACDevkit.

Gratuit et non officiel, sans lien avec Rockstar Games ni Take-Two Interactive. Aucun fichier du jeu n'est inclus, et le mod n'en lit aucun.
