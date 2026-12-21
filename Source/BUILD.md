# Baby Name Dice 0.7.0

> **AI disclosure** · This mod was entirely AI-generated, including its source code, tests and documentation.

32-bit Windows ASI for the two supplied UC / SP9 1.17.0.66 images.
The install checks the PE profile, relevant controller slots and code
signatures. It replaces the high-level naming dialog's ShowModal slot
and, when available, observes the genetics service via a second vtable
slot. Both changes are in memory. The INI configures the theme, file paths and
initial name source.

## Theme selection

The mod uses the same [UI] section, Theme key and color palettes as Genesis
0.11.0. The first naming request reads the INI beside the ASI using the
module handle obtained during installation. A single setting applies to
babies and pets until restart. Classic is the default for missing, unknown
or truncated values. Starship, Clean and Pink use the same controls and
geometry with a single outer frame. Names are case-insensitive. The
setting does not alter UC, any other mod or the selected name source.

The x86 harness checks 24 dialog cases and eight configuration edge cases
per executable. It records text and input colors from the real dialog
callbacks. The comparison picture combines four of the English traces
using synthetic name lists. The gallery is for reference only.

## Release ZIP

Run `bash build.sh` inside `Source`, then `python3 tests/package_release.py`.
This requires a successful test log for that exact ASI. The install archive
contains only the ASI and its matching English INI at the top level.

## Naming path

UC builds its detached naming panel. The plugin requires distinct profiles
and edit controls and matches the active panel to the current request.

| Game panel | Resource IDs | Active name fields |
| --- | --- | --- |
| Baby or twins | 0xCDC2CAA5 through 0xCDC2CAA6 | 1 or 2 |
| Puppies | 0xCDC2CAA8 through 0xCDC2CAAB | 1 to 4 |
| Kittens | 0xCDC2CAAC through 0xCDC2CAAF | 1 to 4 |
| Older pet | 0xCDC2CAB0 | 1, prefilled from the game |

The plugin presents one modal Win32 dialog per request. Each row keeps
independent typed values and initial filters. Newborn names start blank.
Only human panels use parent lookup, surnames and TwoJeffs grouping.
Pet panels use all active rows in one request. A roll skips up to three
other names in the litter. Typed duplicates remain valid. Names outside the local
list are allowed. A Unicode edit field uses the supplied Genesis subset
with a system font fallback for unsupported characters.

The submit callback passes UTF-8 drafts through the hidden game fields,
checks for exact readback, and calls the game's field validator. An invalid
name leaves all drafts editable. Before applying the names the plugin
rechecks the controller, request, identities, fields and captions, and
acquires the native completion message. It invokes UC's own
naming routine once per active field, reproduces the one completion notification
sent by the stock OK method, sets the same accepted status and tears down
the detached root. No stock modal loop has started, so sending a native
modal-close message would target a loop that does not exist.

No control path returns to the stock dialog after the first native first-name commit.
An unsupported panel, initialization failure or explicit emergency window
close uses the original game path. The mod never edits the executable or
neighbourhood files on disk. Save persistence belongs to the game.

## Choosing an initial

Random samples distinct eligible initials uniformly after sibling exclusions.
The current letter is skipped when at least one alternative exists. Changing
the filter leaves all names, other rows and the name bag untouched.
Back reverses that letter change alone. The die and Return in the letter
field still roll a first name. Clear the filter to roll from all names.

## Parent and surname handling

The optional observer at the UC genetics service slot 0x121E844 forwards
all six arguments and preserves the original result. It leaves the method
entry used by Genesis untouched. Only successful generations are recorded.
The pending records are transient. Resolve neighbor IDs through the active
directory, compare identities and require the current baby and profile.
Use person data 0x41 for the parent option labels. The plugin reads each
available genetic parent’s surname once per request, even for twins. The
profile read method at offset 0x1C and write method at offset 0x30 follow
the native surname and setSurname paths. Unchanged surnames cause no
write. The plugin validates the drafts, obtains a completion
message, verifies the old values, then applies changed surnames before
UC binds and refreshes the newborns. A refused setter triggers rollback
of preceding surname writes within this request. A failed rollback is
logged. The active request is the limit of rollback.

## TwoJeffs support

The Apartment Life packages share the Home Birth behavior in group
0x7F1D0F49, instance 0x1009. Instructions 66 and 75 open the two naming
dialogs. Extra temporary IDs can remain present when copied into the
active pair. Only the human panel's one or two active fields are committed.
Additional populated edit controls and malformed slot layouts are declined.
The expected second pair and profiles are checked before transferring the
first two excluded names. Missing parent lookup leaves the standard
TwoJeffs flow usable. Both packages stay external and read-only.

The optional checker interprets only the naming segment with synthetic
neighbor IDs. Supply legally obtained copies of the Apartment Life packages
listed in the bilingual readme. The test data on disk contains only
numbers invented by the checker. The emulated game uses its own naming
request setup, panel selection, validation and confirmation paths with a
mock world, OS, profile storage and generation method. The test does not
execute the entire SimAntics pregnancy or load a real neighbourhood.

```sh
gcc -O2 -Wall -Wextra -Werror -Isrc tests/check_twojeffs.c src/catalog.c -o check_twojeffs
./check_twojeffs "/path/Triplets & Quads.package" "/path/Triplets & Quads - Random Only.package" > batches.txt
export TWOJEFFS_CASES="$PWD/batches.txt"
```

With this variable unset the emulator uses self-contained synthetic cases.

## Language selection

Each eligible naming request reads the current UC language service and
does not cache any manual language override. The UI is German for IDs
4 and 39 and English otherwise. The game language remains available
separately for STR# selection. The fallback uses only read access to the
32-bit Fun with Pets Collection installation key. The installer uses a
different numbering system. Value 3 maps to German ID 4 and 0x13 maps
to British English ID 2. Other or missing installation values select
US English ID 1. No OS display language is consulted.

The x86 harness checks UC's native accessors against the emulated game
language and exercises both ordinary and conflicting language settings,
an unavailable service and invalid registry data. Registry access and
game objects are simulated.

## Sources and artwork

The plugin has no compiled list of first names. See catalog.c for
DBPF 1.x index reading, RefPack decompression, parsing 0xFFFD STR# entries,
language selection and deduplication. sources.c looks up the game and custom
files and opens them read-only. Per-session selections are independent
for pets and Sims. The plugin reloads the lists on each invocation.
It reads 0x96 and 0x97 for Sims and 0xEA and 0xEB for pets. The optional
PetNamesPackage setting selects a separate file. Otherwise NamesPackage
is checked for pet tables. The fallback uses the same table type and sex
in the game installation, including Fun with Pets/EP4. If that fails,
manual input remains available. picker.c samples without replacement
until the list is exhausted or the filter, sibling names or source change.

The randomisation controls in LordCrumps' Additional CAS Options 3.8
refer to image {499DB772,CA200480}. The plugin resolves the same
0x856DDBAC resource in the user's own UI packages. No code, image file
or package from that mod is included. See die.h for PNG and TGA handling,
clipping and the independently drawn fallback. A specific replacement
texture package can be selected with DicePackage in the optional INI.
The source is https://www.lordcrumps.com/ai-assisted-1/additional-cas-options .
The reference UI scripts were inspected from the published release at
https://simfileshare.net/download/6333461/ .

## Rebuild on Linux

Use Zig 0.13.0 on PATH. The corresponding ziglang Python wheel contains
the compiler. Run from Source.

```sh
bash build.sh
python tests/fixtures.py fixtures
gcc -O2 -Wall -Wextra -Werror -Isrc tests/check_picker.c src/picker.c src/catalog.c -o check_picker
./check_picker fixtures
```

Append any real Live.package paths to the last command to test the reader
and run a complete draw cycle per list. Place pet files after --pets.
For a combined file, use the same path twice. Game files and user packages
are excluded from the archive.

```sh
./check_picker fixtures /path/Live.package --pets /path/Live.package
```

## Test the compiled plugin with your own UC executables

The harness requires Python 3, pefile and Unicorn 2.1.4. It reads the
game images and runs the x86 paths in emulation. The files are never
modified. The blank test UI and generated name tables are in fixtures.py.
To render counts from a real name package, set PREVIEW_NAMES to a file
containing female D and male X entries before calling test_asi.py. Its
basename is used in the test file dialog. The example names are editable
drafts. PET_REFERENCE optionally points at a combined Live.package with
male and female name tables for both pets and Sims. It exercises both
kinds of naming requests and supplies the pet preview counts. The default
tests need no external name file.

```sh
python tests/test_asi.py /path/to/Sims2EP9.exe /path/to/Sims2EP9RPC.exe
bash tests/render.sh
```

Rendering the recorded layouts needs Node.js, GCC, libcairo.so.2 and
libfreetype.so.6. The test records the actual coordinates of the compiled
Windows controls. Cairo replays the primitive shapes and text off screen.
The 21 default previews show the fallback. A mock icon decoder checks the
input for synthetic PNG and RLE TGA resources. See VALIDATION.txt for test output.

Two extra English illustrations in Vorschau/CAS use the actual pair of
dice visible in the CAS11 gallery screenshot on the creator page linked
above. The renderer clips the screenshot to the button at the coordinates
recorded by the x86 harness. It uses a 1183 by 665 PNG of the gallery view
supplied as CAS_REFERENCE when running tests/render.sh. This is a visual
reference only. The screenshot and any raw sprite are excluded. The ASI
resolves the UI asset at runtime. The actual texture in a live game and
its state order have not been verified. The frame mapping follows the
other four-state strips in the release.

Run bash tests/count_draws.sh to count picker comparisons on a deterministic
synthetic list. The count excludes package loading, drawing and validation.

## In-game reports

The creator confirmed successful in-game use of baby naming in 0.5.2
and pet naming in 0.6.0. Those reports did not specify birth sizes, mod
combinations or save and reload scenarios. The new theme setting in
0.7.0 was checked in x86 emulation. No in-game result has been reported
for that setting. VALIDATION.txt records only the automated checks.
