# Baby Name Dice

**Mishka Midsummer · The Sims 2 Ultimate Collection · v0.7.0**  
**Programmiersprachen / Programming languages** · C (ASI) · Python (Tests & Packaging) · Bash (Build)

**[Download Baby Name Dice v0.7.0 · ZIP](https://github.com/mishkamidsummer/BabyNameDice/releases/download/v0.7.0/BabyNameDice-0.7.0-UC.zip)** · [Release notes](https://github.com/mishkamidsummer/BabyNameDice/releases/tag/v0.7.0)

The install ZIP contains one ASI and one English INI. Both files go in the same folder.

> **KI-Hinweis** · Diese Mod wurde vollständig von KI generiert, einschließlich des Quellcodes, der Tests und der Dokumentation.
>
> **AI disclosure** · This mod was entirely AI-generated, including its source code, tests and documentation.
>
> Die Schrift und die als Referenz verwendeten Grafiken stammen von den angegebenen Urhebern. The font and reference artwork are credited in the [font notes](Source/FONT_PROVENANCE.txt) and [artwork notes](Source/BUILD.md#sources-and-artwork).

[Deutsch](#deutsch) · [English](#english) · [Build and tests](Source/BUILD.md) · [Validation log](Source/VALIDATION.txt)

![Classic and Starship baby dialogs, Clean puppy and Pink kitten dialogs](Vorschau/Preview_EN_Themes.png)

```ini
[UI]
Theme=Classic
```

[Classic](Vorschau/Preview_EN.png) · [Twins](Vorschau/Preview_EN_Twins.png) · [Four puppies](Vorschau/Preview_EN_Puppies.png) · [Four kittens](Vorschau/Preview_EN_Kittens.png)

## Deutsch

**Design auswählen** – Die INI liegt neben der ASI. Unter `[UI]` den Wert hinter `Theme=` ändern und das Spiel neu starten. `Classic` ist das klassische Blau und die Standardeinstellung. `Starship` ist dunkel, `Clean` hell und `Pink` rosa. Die Auswahl gilt für alle Baby- und Tierdialoge dieser Mod. Bei einem fehlenden oder ungültigen Eintrag wird Classic verwendet.

**Welpen und Kätzchen** erhalten im neuen Dialog jeweils ein eigenes Namensfeld, einen Anfangsbuchstaben und einen Würfel. Bei einem Wurf mit bis zu vier Tieren werden alle Namen zusammen bestätigt. Der Würfel überspringt die Namen der anderen Tiere im selben Fenster. Bei der Benennung eines älteren Tiers über den unterstützten Spieldialog ist sein bisheriger Name bereits eingetragen.

**Tiernamen** stammen aus der kombinierten `Live.package`, einer separaten Tiernamensdatei oder den Spieldateien. Die Auswahl der Liste bleibt für Babys und Tiere getrennt. Bei Tieren entfällt das Nachnamensfeld.

**Babys** behalten die bisherigen Funktionen. Für jedes Baby kannst du den Vornamen selbst eingeben und den Nachnamen eines erkannten genetischen Elternteils übernehmen oder einen eigenen eintragen.

- **Anfangsbuchstabe** – Gib einen Buchstaben ein oder klicke auf **Zufall**. Der Knopf wählt einen Buchstaben, zu dem es passende Namen gibt. Eingetragene Namen bleiben unverändert.
- **Würfel** – Klicke neben dem Namen auf den Würfel oder drücke im Buchstabenfeld die Eingabetaste. Bei leerem Buchstabenfeld steht die gesamte Liste zur Auswahl.
- **Zurück** – Nach einem Klick auf **Zufall** wird nur der vorherige Buchstabe wiederhergestellt.

Die Mod erkennt die Spielsprache automatisch und verwendet die Vornamen aus dem Spiel oder einer passenden Namensdatei in Downloads. Bei Zwillingen werden beide Namen gemeinsam bestätigt. TwoJeffs’ Triplets & Quads behält seine beiden Fenster für Drillinge und Vierlinge.

**Installation** für die Windows-Version der Ultimate Collection, SP9 1.17.0.66

1. Spiel schließen. Für den ersten Test eine Kopie der Nachbarschaft verwenden.
2. Beide Dateien aus der ZIP in denselben Ordner kopieren. Die frühere ASI ersetzen. Bei einer eigenen INI die bisherigen Pfade übernehmen oder den Abschnitt `[UI]` ergänzen.
3. Bei Sims2RPC beide Dateien in `Fun with Pets\SP9\TSBin\mods\` ablegen. Bei Ultimate ASI Loader mit `dsound.dll` im Spielordner gehören sie in `Fun with Pets\SP9\TSBin\`.
4. Namensdateien und eine vorhandene TwoJeffs-Package bleiben in Downloads.

[Deutsche Anleitung](Anleitung_DE.txt) · [Welpe](Vorschau/Preview_DE_Puppy.png) · [Vier Kätzchen](Vorschau/Preview_DE_Kittens.png) · [Vorschau für Zwillinge](Vorschau/Preview_DE_Twins.png) · [Drillinge](Vorschau/Preview_DE_Triplets_2.png) · [Vierlinge](Vorschau/Preview_DE_Quads_2.png)

**Spieltest** – Die Namensvergabe wurde für Babys in 0.5.2 und für Tiere in 0.6.0 im Spiel bestätigt. Die Designauswahl in 0.7.0 wurde für beide UC-Programmversionen in x86-Emulation geprüft. Ein Spieltest der neuen Auswahl steht aus. Die Bilder sind außerhalb des Spiels gerenderte Vorschauen.

## English

**Choosing a theme** – In the INI next to the ASI, edit `Theme=` under `[UI]`, then restart the game. Choose `Classic` (blue, default), `Starship` (dark), `Clean` (light) or `Pink`. The selection applies to every baby and pet dialog in this mod. Missing or unknown values use Classic.

**Puppies and kittens** each get a name field, a first letter and a dice button. Name up to four pets in one window and confirm them together. Rolls skip names already entered for littermates. The supported older pet dialog starts with the existing name.

**Pet names** come from a combined `Live.package`, a separate pet name file or the game. The mod remembers the pet and baby sources separately. Pets have no surname field.

**Babies** retain the previous naming options. You can type a first name for each baby and choose a detected genetic parent’s surname or enter a custom last name.

- **First letter** – Type a letter or click **Random** to pick an initial with matching names. All names stay unchanged.
- **Dice** – Click the dice beside the name or press Enter in the letter field to roll a matching name. Clear the letter to roll from the full list.
- **Back** – After you click **Random**, Back restores only the previous letter.

The dialog follows the game language and supports English and German. It reads first names from the game or a compatible name package in Downloads. Twins share one confirmation. TwoJeffs’ Triplets & Quads keeps its two naming steps for triplets and quadruplets.

**Installation** for Ultimate Collection on Windows, SP9 1.17.0.66

1. Close the game. Use a copy of your neighbourhood for the first test.
2. Extract both files into the same folder. Replace the previous ASI. If your INI contains custom paths, keep them and add the `[UI]` section to it.
3. For Sims2RPC, put both files in `Fun with Pets\SP9\TSBin\mods\`. For Ultimate ASI Loader with `dsound.dll` beside the game executable, use `Fun with Pets\SP9\TSBin\`.
4. Leave name packages and any installed TwoJeffs package in Downloads.

[English guide](Readme_EN.txt) · [Puppy](Vorschau/Preview_EN_Puppy.png) · [Four kittens](Vorschau/Preview_EN_Kittens.png) · [Twin preview](Vorschau/Preview_EN_Twins.png) · [Triplets](Vorschau/Preview_EN_Triplets_2.png) · [Quadruplets](Vorschau/Preview_EN_Quads_2.png)

**In-game reports** – Baby naming was confirmed in 0.5.2 and pet naming in 0.6.0. All four themes in 0.7.0 passed x86 checks with both UC executables. In-game verification of the theme selector is pending. The previews were rendered offline.

## Project files

- [C source](Source/src) and [build instructions](Source/BUILD.md)
- [Tests](Source/tests) and [test results](Source/VALIDATION.txt)
- [English configuration file](Optional/MishkaMidsummer_BabyNameDice_UC.ini)
- [Preview gallery](Vorschau) and [font provenance](Source/FONT_PROVENANCE.txt)

The dialogs use the same palettes as Genesis 0.11.0. See the [build notes](Source/BUILD.md) for the UI references, TwoJeffs compatibility checks and required local test inputs. Game executables, neighbourhoods, name lists and third-party mods are excluded.
