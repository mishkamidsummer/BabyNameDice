#ifndef NAME_DICE_DIALOG
#define NAME_DICE_DIALOG
#include <windows.h>
#include <stdint.h>
#include "picker.h"

typedef char NameBytes[UTF8_CAP];
enum { CHECK_BROKEN=-1, CHECK_OK=0, CHECK_NAME=1, CHECK_LENGTH=2 };
enum { HUMAN, PUPPY, KITTEN, OLDER_PET };
enum { ORIGINAL, PARENT_A, PARENT_B, CUSTOM };
typedef struct {
    FirstName value[3];             /* game value, two resolved parents */
    int female[2],readable;
    NameBytes replacement;          /* empty preserves the game's value */
} FamilyName;
typedef struct Birth {
    int count, de, language, total, offset, pet;
    int female[MAX_SLOTS];
    uint32_t seed[MAX_SLOTS];
    NameBytes names[MAX_SLOTS];
    FirstName initial_name;         /* existing name for the older pet panel */
    FirstName earlier[2];           /* previous TwoJeffs dialog only */
    FamilyName family[2];
    void *context;
    void (*log)(const char *);
    int (*check)(struct Birth *,int *,int *);
} Birth;
int name_dialog(HINSTANCE module,HWND owner,Birth *birth);
#endif
