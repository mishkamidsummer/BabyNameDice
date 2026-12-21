BABY NAME DICE 0.5.2 CLASSIC
Mishka Midsummer · The Sims 2 Ultimate Collection · SP9 1.17.0.66 · Windows

AI DISCLOSURE

This mod was entirely AI-generated, including its source code, tests and
documentation. The font and reference artwork come from the credited
projects.

IN-GAME TEST

Version 0.5.2 was confirmed to work in-game.

INSTALL

Close the game and back up your neighbourhood.
Extract the zip, then replace the old ASI with the included
MishkaMidsummer_BabyNameDice_UC.asi. Keep a single installed copy.

Sims2RPC
...\Fun with Pets\SP9\TSBin\mods\

Ultimate ASI Loader with dsound.dll beside the game executable
...\Fun with Pets\SP9\TSBin\

An ASI loader is required. Genesis and Additional CAS Options are optional.
Keep any custom name package in Downloads. The plugin also supports the
game's own first names without additional packages.
Leave the installed TwoJeffs package in Downloads. Use only one variant.
The ASI does not change the birth count or the odds of multiples.

NAMING

The plugin replaces the standard human baby naming step with a single
Classic-style Windows dialog. Twins share one window and one confirmation.
First name fields start blank. Enter any name, edit a suggestion or roll again.

• Type a letter beside Random. The count updates as you type. Click the
  dice by the name or press Enter in the letter field to roll. A blank
  filter allows any initial. With no matches you can still type a name.
• Random picks only an available first letter. Neither name changes.
  Press it again for a different letter when available.
• Back undoes up to 32 rolls per baby. After Random, it restores only
  the previous letter.
• Rolls exclude the other twin's name. Manual input remains independent.
• Confirm name or Confirm both names submits the drafts to the game's
  validation. Both names must pass before either is applied.
• Your name source stays selected until you quit the game.
• Esc returns to editing. Alt+F4 in the naming window discards the drafts
  and opens the game's own dialog. A setup failure also uses the original.

LAST NAMES

Each child starts with the surname assigned by the game. Choose Mother
or Father in the dropdown, select Custom or type directly in the last
name field. Your custom draft survives switching between choices, rolling
first names and changing lists in this window. A custom name cannot be
blank. The Game default entry preserves an existing surname that differs
from both available parent names. An exact parent match is preselected.

Parent names come from the genetic parents passed to the game during
creation. They can differ from family tree parents, for example after a
donation. Same-sex parents get numbered choices. Unavailable parents are
omitted. With no parent record the game value and Custom remain available.
An unreadable existing baby surname is kept untouched.

TWOJEFFS TRIPLETS & QUADS

Triplets use two requests for babies 1 and 2, then baby 3. Quadruplets
use two pairs. Confirm and continue commits the first request. Back only
undoes rolls in the current window. When the second request matches the
expected babies and profiles, rolls omit the first pair's confirmed names.
Typed duplicates are allowed. Unmatched requests stay independent.

The Apartment Life releases used for checks are available separately.
Triplets & Quads
https://simfileshare.net/download/1794561/
Triplets & Quads – Random Only
https://simfileshare.net/download/1794562/

AUTOMATIC LANGUAGE

The same ASI supports both languages. Each time the window opens, the
mod checks the active game language. German games get German text.
English and all other game languages get English text. No language
button, additional file or INI entry is needed.

When the running game cannot report a valid language, the plugin reads
the Ultimate Collection language setting from the Windows registry.
The plugin never changes that setting. If neither source is available,
the interface defaults to English.

NAME LISTS

The plugin searches Downloads and its subfolders for Live.package and
common filename variants. Choose package ... lets you select another
name file. Game names reads the installation's own Live.package.
Multiple name mods may have different load orders. Select the intended
file explicitly if several exist.

The reader accepts classic TS2 first-name STR# tables 0x96 and 0x97 in
format 0xFFFD. Custom tables must use the usual internal resource titles
Male first names and Female first names. Missing tables fall back to the
game for that sex. Missing translations fall back to an available language,
preferring English. Invalid or duplicate entries are skipped. The plugin
reads the lists again for each birth and never writes to the packages.

DICE AND OPTIONAL SETTINGS

The dice reference the same local game UI graphic used in LordCrumps'
Additional CAS Options 3.8. If it cannot be loaded or drawn, a separate
five-dot button is available. The two English illustrations in Vorschau/CAS
use a cropped detail from LordCrumps' published CAS gallery. The other
illustrations show the fallback button. All are offline renders.

For custom paths copy the INI from Optional beside the ASI. Source=Auto
prefers custom names. Source=Game starts with the game's own list.
Downloads and DicePackage take absolute paths. NamesPackage takes either
an absolute path or a path relative to Downloads, such as Names\Live.package.
Save non-ASCII paths as UTF-16 LE with a byte order mark.

LIMITS

For Ultimate Collection only. The game can reuse this dialog for adoptions.
Other mods with their own dialogs are outside the replacement. Pet naming
uses the original path. Input is limited to 64 UTF-16 units. The game may
enforce a shorter limit.

The x86 tests used both UC executable profiles, two actual name packages,
simulated Windows and Sim services, and synthetic PNG and TGA images.
The Home Birth naming branches from both actual TwoJeffs packages were
read and used to build test inputs. These automated checks are separate
from the successful in-game test.

The log in %TEMP%\MishkaMidsummer_BabyNameDice.log records activation,
the dice image status and confirmation without logging entered names.
To uninstall, close the game and remove the ASI and any optional INI.
