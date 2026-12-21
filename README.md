# Baby Name Dice

**Mishka Midsummer · The Sims 2 Ultimate Collection · v0.5.2 Classic**

**[Download ZIP · v0.5.2 Classic](https://github.com/mishkamidsummer/BabyNameDice/releases/download/v0.5.2/MishkaMidsummer_BabyNameDice_UC_v0.5.2_Classic.zip)** · [Release notes](https://github.com/mishkamidsummer/BabyNameDice/releases/tag/v0.5.2)

> **KI-Hinweis** · Diese Mod wurde vollständig von KI generiert, einschließlich des Quellcodes, der Tests und der Dokumentation.
>
> **AI disclosure** · This mod was entirely AI-generated, including its source code, tests and documentation.
>
> Die Schrift und die als Referenz verwendeten Grafiken stammen von den angegebenen Urhebern. The font and reference artwork are credited in the [font notes](Source/FONT_PROVENANCE.txt) and [artwork notes](Source/BUILD.md#sources-and-artwork).

[Deutsch](#deutsch) · [English](#english) · [Build and tests](Source/BUILD.md) · [Validation log](Source/VALIDATION.txt)

![Baby naming dialog with a first-letter filter and custom surname](Vorschau/Preview_EN.png)

## Deutsch

Baby Name Dice ersetzt den Namensdialog bei der Geburt menschlicher Babys. Für jedes Baby kannst du den Vornamen selbst eingeben und den Nachnamen eines erkannten genetischen Elternteils übernehmen oder einen eigenen eintragen.

- **Anfangsbuchstabe** – Gib einen Buchstaben ein oder klicke auf **Zufall**. Der Knopf wählt einen Buchstaben, zu dem es passende Namen gibt. Beide Namensfelder bleiben unverändert.
- **Würfel** – Klicke neben dem Vornamen auf den Würfel oder drücke im Buchstabenfeld die Eingabetaste. Bei leerem Buchstabenfeld steht die gesamte Liste zur Auswahl.
- **Zurück** – Nach einem Klick auf **Zufall** wird nur der vorherige Buchstabe wiederhergestellt.

Die Mod erkennt die Spielsprache automatisch und verwendet die Vornamen aus dem Spiel oder einer passenden Namensdatei in Downloads. Bei Zwillingen werden beide Namen gemeinsam bestätigt. TwoJeffs’ Triplets & Quads behält seine beiden Fenster für Drillinge und Vierlinge.

**Installation** für die Windows-Version der Ultimate Collection, SP9 1.17.0.66

1. Spiel schließen. Für den ersten Test eine Kopie der Nachbarschaft verwenden.
2. [ZIP herunterladen](https://github.com/mishkamidsummer/BabyNameDice/releases/download/v0.5.2/MishkaMidsummer_BabyNameDice_UC_v0.5.2_Classic.zip) und entpacken. Nur `MishkaMidsummer_BabyNameDice_UC.asi` installieren. Eine ältere ASI ersetzen.
3. Bei Sims2RPC die ASI in `Fun with Pets\SP9\TSBin\mods\` ablegen. Bei Ultimate ASI Loader mit `dsound.dll` im Spielordner gehört sie in `Fun with Pets\SP9\TSBin\`.
4. Namensdateien und eine vorhandene TwoJeffs-Package bleiben in Downloads.

[Deutsche Anleitung](Anleitung_DE.txt) · [Vorschau für Zwillinge](Vorschau/Preview_DE_Twins.png) · [Drillinge](Vorschau/Preview_DE_Triplets_2.png) · [Vierlinge](Vorschau/Preview_DE_Quads_2.png)

**Spieltest** – Version 0.5.2 hat im Spiel funktioniert. Die automatisierten Tests decken zusätzlich beide UC-Programmversionen und die Namensabfragen von TwoJeffs ab. Die Vorschauen wurden außerhalb des Spiels gerendert.

## English

Baby Name Dice replaces the naming dialog for human newborns. You can type a first name for each baby and choose a detected genetic parent’s surname or enter a custom last name.

- **First letter** – Type a letter or click **Random** to pick an initial with matching names. Both name fields stay unchanged.
- **Dice** – Click the dice beside the first name or press Enter in the letter field to roll a matching name. Clear the letter to roll from the full list.
- **Back** – After you click **Random**, Back restores only the previous letter.

The dialog follows the game language and supports English and German. It reads first names from the game or a compatible name package in Downloads. Twins share one confirmation. TwoJeffs’ Triplets & Quads keeps its two naming steps for triplets and quadruplets.

**Installation** for Ultimate Collection on Windows, SP9 1.17.0.66

1. Close the game. Use a copy of your neighbourhood for the first test.
2. [Download the ZIP](https://github.com/mishkamidsummer/BabyNameDice/releases/download/v0.5.2/MishkaMidsummer_BabyNameDice_UC_v0.5.2_Classic.zip) and extract it. Install only `MishkaMidsummer_BabyNameDice_UC.asi`. Replace any previous copy.
3. For Sims2RPC, put the ASI in `Fun with Pets\SP9\TSBin\mods\`. For Ultimate ASI Loader with `dsound.dll` beside the game executable, use `Fun with Pets\SP9\TSBin\`.
4. Leave name packages and any installed TwoJeffs package in Downloads.

[English guide](Readme_EN.txt) · [Twin preview](Vorschau/Preview_EN_Twins.png) · [Triplets](Vorschau/Preview_EN_Triplets_2.png) · [Quadruplets](Vorschau/Preview_EN_Quads_2.png)

**In-game test** – Version 0.5.2 was confirmed to work in-game. Automated tests also cover both UC executables and the TwoJeffs naming requests. All previews are offline renders.

## Project files

- [C source](Source/src) and [build instructions](Source/BUILD.md)
- [Tests](Source/tests) and [test results](Source/VALIDATION.txt)
- [Optional configuration](Optional/MishkaMidsummer_BabyNameDice_UC.ini)
- [Preview gallery](Vorschau) and [font provenance](Source/FONT_PROVENANCE.txt)

Genesis Classic inspired the dialog. See the [build notes](Source/BUILD.md) for the UI references, TwoJeffs compatibility checks and required local test inputs. Game executables, neighbourhoods, name lists and third-party mods are excluded.
