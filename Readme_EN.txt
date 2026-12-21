BABY NAME DICE 0.7.0
Mishka Midsummer · The Sims 2 Ultimate Collection · SP9 1.17.0.66 · Windows

AI DISCLOSURE

This mod was entirely AI-generated, including its source code, tests and
documentation. The font and reference artwork come from the credited
projects.

IN-GAME TEST

The baby dialog in 0.5.2 and pet naming in 0.6.0 were confirmed to work
in-game. All four themes in 0.7.0 passed offline x86 checks with both UC
executables. The theme selector still needs an in-game test.

INSTALL

Close the game and back up your neighbourhood.
Extract both files to the same folder. Replace any previous ASI.
If your INI has custom paths, keep them and add the [UI] section to it.

Sims2RPC
...\Fun with Pets\SP9\TSBin\mods\

Ultimate ASI Loader with dsound.dll beside the game executable
...\Fun with Pets\SP9\TSBin\

An ASI loader is required. Genesis and Additional CAS Options are optional.
Keep any custom name package in Downloads. The plugin also supports the
game's own first names without additional packages.
Leave the installed TwoJeffs package in Downloads. Use only one variant.
The ASI does not change the birth count or the odds of multiples.

CHOOSING A THEME

Open MishkaMidsummer_BabyNameDice_UC.ini beside the ASI. Change the
Theme line under [UI], save and restart the game.

[UI]
Theme=Classic

Classic    Original blue with turquoise fields (default)
Starship   Dark panels, pale text and mint highlights
Clean      Light panels with fine borders
Pink       Soft pink panels and dark berry text

Theme names are case-insensitive. A missing file, a missing setting or
an unknown value selects Classic. The setting affects all baby and pet
dialogs in this mod. No UI package is required. Language stays automatic.

PET NAMES

Name one to four puppies or kittens in a single window. Each pet has its
own name, initial, dice and Back button. When the game uses its standard
dialog to rename an older cat or dog, the current name is filled in.

• Type any name or click the dice.
• Enter a first letter or click Random to pick one with matching names.
  The name stays unchanged until you type or roll.
• Click the dice or press Enter in the letter field to roll a matching
  name. Clear the letter to roll from the full list.
• Back affects only that pet. After Random it restores the last letter.
• Rolls skip names already entered for littermates. You can still type
  the same name twice.
• Confirm all names together. A rejected name leaves every field open for
  editing. Pets have no surname field.

Keep a combined Live.package in Downloads. The Pet names menu also lets
you choose a separate file or switch to Game names. Pet and baby name
sources are remembered separately for this game session.

BABY NAMES

The plugin replaces the standard human baby naming step with a single
Windows dialog. Twins share one window and one confirmation.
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

Pet names use STR# tables 0xEA and 0xEB in format 0xFFFD with the titles
EP4 Pet Names - Male and EP4 Pet Names - Female. A missing table falls
back to the game's pet list for that sex. If both sources lack the table,
you can still type a name.

Baby names use STR# tables 0x96 and 0x97 in
format 0xFFFD. Custom tables must use the usual internal resource titles
Male first names and Female first names. Missing tables fall back to the
game for that sex. Missing translations fall back to an available language,
preferring English. Invalid or duplicate entries are skipped. The plugin
reads the lists again for each request and never writes to the packages.

DICE AND OPTIONAL SETTINGS

The dice reference the same local game UI graphic used in LordCrumps'
Additional CAS Options 3.8. If it cannot be loaded or drawn, a separate
five-dot button is available. The two English illustrations in the repository under Vorschau/CAS
use a cropped detail from LordCrumps' published CAS gallery. The other
illustrations show the fallback button. All are offline renders.

Set custom paths under [BabyNameDice] in the included INI. Source=Auto
prefers custom names. Source=Game starts with the game's own list.
Downloads and DicePackage take absolute paths. NamesPackage takes either
an absolute path or a path relative to Downloads, such as Names\Live.package.
PetNamesPackage accepts the same paths for a separate pet name file.
Leave it blank to use NamesPackage for a combined file.
Save non-ASCII paths as UTF-16 LE with a byte order mark.

LIMITS

For Ultimate Collection only. The game can reuse this dialog for adoptions.
Object naming and other mods with separate dialogs are unaffected.
Input is limited to 64 UTF-16 units. The game may enforce a shorter limit.

The x86 tests used both UC executable profiles, three actual name packages,
simulated Windows and Sim services, and synthetic PNG and TGA images.
The Home Birth naming branches from both actual TwoJeffs packages were
read and used to build test inputs. These automated checks are separate
from the in-game reports for 0.5.2 and 0.6.0.

The log in %TEMP%\MishkaMidsummer_BabyNameDice.log records activation,
the dice image status and confirmation without logging entered names.
To uninstall, close the game and remove the ASI and any optional INI.
