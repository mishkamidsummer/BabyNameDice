#ifndef PICKER_H
#define PICKER_H
#include "catalog.h"
enum { HISTORY=32, MAX_SLOTS=4 };
typedef struct {
    const Names *list;
    uint16_t bag[MAX_LIST];
    unsigned left,available;
    uint32_t rng;
    wchar_t filter;
    FirstName excluded[MAX_SLOTS-1];
    unsigned exclusions;
    int last;
} Picker;
void start_pick(Picker *,const Names *,uint32_t);
void exclude_names(Picker *,const wchar_t *const *,unsigned);
unsigned choices(const Picker *,wchar_t);
int has_initial(const Picker *);
wchar_t draw_initial(Picker *,wchar_t);
const wchar_t *draw_name(Picker *,wchar_t,const wchar_t *);
#endif
