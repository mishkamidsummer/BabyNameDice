#ifndef DICE_SOURCES_H
#define DICE_SOURCES_H
#include <windows.h>
#include "catalog.h"
enum { PATH_CAP=1024 };
typedef enum { LOOK_CLASSIC, LOOK_STARSHIP, LOOK_CLEAN, LOOK_PINK } UiLook;
typedef struct {
    Names stock[2],custom[2];
    int use_custom,pets;
    UiLook look;
    wchar_t filename[PATH_CAP];
    unsigned language;
} Sources;
void sources_open(Sources *,HINSTANCE,unsigned lang,int pets);
void sources_close(Sources *);
const Names *active_names(Sources *,int female);
const wchar_t *short_name(const wchar_t *);
int browse_names(Sources *,HWND,int de);
void source_select(Sources *,int custom);
int dice_load(Resource *);
#endif
