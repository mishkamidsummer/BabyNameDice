#ifndef BABY_DICE_CATALOG_H
#define BABY_DICE_CATALOG_H
#include <stddef.h>
#include <stdint.h>
enum { TEXT_LIMIT=64, MAX_LIST=65535, UTF8_CAP=TEXT_LIMIT*4+1 };
typedef wchar_t FirstName[TEXT_LIMIT+1];
typedef struct {
    FirstName *items;
    unsigned count,language;
} Names;
typedef struct {
    void *file;
    uint32_t length;
    int (*read)(void *file,uint32_t offset,void *out,uint32_t bytes);
} Package;
typedef struct { uint8_t *bytes; uint32_t size; } Resource;
int get_resource(Package *,uint32_t type,uint32_t group,uint32_t id,Resource *);
enum { SIM_TABLE=0x96, PET_TABLE=0xea };
int load_names(Package *,unsigned table,unsigned lang,int stock,Names *);
void release_names(Names *);
wchar_t capital(wchar_t);
int name_equal(const wchar_t *,const wchar_t *);
#endif
