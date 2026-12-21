/* UC 1.17.0.66. Replace only the high-level naming dialog's ShowModal
 * method for UI and observe the genetics service for parent IDs. The native panel supplies the game's hidden edit fields
 * and validation. No game window is displayed or pumped on the success path.
 * Addresses are preferred virtual addresses at base 00400000. */
#include "dialog.h"
#include <stddef.h>
#include <string.h>
#define TC __attribute__((thiscall))
typedef uint8_t (TC *BuildUi)(void *);
typedef void *(TC *GetWindowInterface)(void *);
typedef void (TC *QueryChild)(void *,uint32_t,uint32_t,void **);
typedef uint32_t (TC *Get32)(void *);
typedef void (TC *AppendText)(void *,const char *);
typedef void (TC *SetCaption)(void *,const void *);
typedef uint8_t (TC *RunDialog)(void *);
typedef uint8_t (TC *Valid)(void *,void *);
typedef void (TC *SetName)(void *,void *,void *);
typedef void (TC *VoidMethod)(void *);
typedef void (TC *SendValue)(void *,uint32_t);
typedef void *(TC *GetServicePart)(void *);
typedef void *(__cdecl *Service)(void);
typedef void *(__cdecl *GameAlloc)(uint32_t);
typedef void *(TC *Construct)(void *);
typedef const char *(TC *GetBytes)(void *);
typedef struct {
    void **vt;
    uint8_t pad04[0x0c];
    void *panel,*ok,*cancel,*edit[4];
    uint8_t open,older,pad2e[2];
    void *root,*sim[4];
    uint8_t pad44[0x14];
    uint8_t female[4],pad5c[0x1c];
    uint32_t state;
    void *request;
} Naming;
_Static_assert(sizeof(void *)==4 && offsetof(Naming,edit)==0x1c &&
  offsetof(Naming,older)==0x2d && offsetof(Naming,root)==0x30 &&
  offsetof(Naming,sim)==0x34 && offsetof(Naming,female)==0x58 && offsetof(Naming,state)==0x78 && sizeof(Naming)==0x80,"32-bit naming controller");
static uint8_t *base;
static HINSTANCE module;
static LONG volatile busy;
static uint32_t serial;
#define AT(va) (base+((uintptr_t)(va)-0x400000u))
#define FN(obj,off,kind) ((kind)(*(void ***)(obj))[(off)/4])
static void report(const char *text) {
    WCHAR path[MAX_PATH];
    DWORD n=GetTempPathW(MAX_PATH,path),written;
    if(!n||n+45>=MAX_PATH)return;
    lstrcatW(path,L"MishkaMidsummer_BabyNameDice.log");
    HANDLE f=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,
                         OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if(f!=INVALID_HANDLE_VALUE){
        WriteFile(f,text,(DWORD)lstrlenA(text),&written,NULL);CloseHandle(f);
    }
}
/* The locale service uses Maxis string-table indexes. The Windows
 * installation uses a different set of identifiers. Never use an
 * installation number as a string-table index without translating it. */
static int installed_language(void){
    static const wchar_t key[]=L"SOFTWARE\\EA GAMES\\The Sims 2 Fun with Pets Collection\\1.0";
    HKEY handle;
    if(RegOpenKeyExW(HKEY_LOCAL_MACHINE,key,0,KEY_QUERY_VALUE|KEY_WOW64_32KEY,&handle)!=ERROR_SUCCESS)
        return 1;
    DWORD value=0,type=0,bytes=sizeof(value);
    LSTATUS result=RegQueryValueExW(handle,L"Language",NULL,&type,(BYTE*)&value,&bytes);
    RegCloseKey(handle);
    if(result!=ERROR_SUCCESS || type!=REG_DWORD || bytes!=sizeof(value))return 1;
    if(value==3)return 4;    /* German */
    if(value==0x13)return 2; /* UK English */
    return 1;
}
static int game_language(void){
    /* Read the active game language at every dialog. This takes priority
     * over the installation setting even when the launch language differs. */
    const uint32_t *lang=*(const uint32_t **)AT(0x014ac40c);
    if(lang && lang[0]==(uintptr_t)AT(0x012e2070)){
        uint32_t id=lang[12];
        if(id>=1 && id<=44)return (int)id;
    }
    return installed_language();
}
/* Compare the detached panel chosen by UC, never infer a litter from
 * extra temporary IDs. Each successful query transfers one reference. */
static int active_panel(Naming *n,uint32_t id){
    void *panel=NULL;
    FN(n->root,0xb4,QueryChild)(n->root,id,0x22ba0121,&panel);
    int match=panel && n->panel==panel;
    if(panel)FN(panel,8,Get32)(panel);
    return match;
}
static int human_slots(Naming *n,int count){
    /* TwoJeffs carries a second pair in Temp 2 and 3. No extra edit
     * controls should be present on the human panel. */
    if(n->edit[2] || n->edit[3])return 0;
    if(!n->sim[2] && !n->sim[3])return count;
    if(!n->sim[2] || n->sim[2]==n->sim[3])return 0;
    if(n->sim[2]==n->sim[0])return n->sim[3]==n->sim[1]?count:0;
    if(count!=2 || n->sim[2]==n->sim[1] ||
       n->sim[3]==n->sim[0] || n->sim[3]==n->sim[1])return 0;
    return count;
}
static int naming_fields(Naming *n,int *pet){
    if(n->open || n->state || !n->request || !n->root || !n->panel ||
       !n->sim[0] || !n->edit[0] || FN(n->root,0x2c,GetWindowInterface)(n->root))return 0;
    int count=0;
    while(count<MAX_SLOTS && n->edit[count]){
        if(!n->sim[count] || n->female[count]>1)return 0;
        for(int j=0;j<count;j++)
            if(n->sim[j]==n->sim[count] || n->edit[j]==n->edit[count])return 0;
        count++;
    }
    if(!n->older && count<=2 && count==(n->sim[1]?2:1) && active_panel(n,0xcdc2caa4u+count))
        return human_slots(n,count);
    /* Puppies and kittens have one real edit per pet, including 3 and 4.
     * Reject holes, missing controls and non-pet rename panels. */
    for(int i=count;i<MAX_SLOTS;i++)if(n->sim[i] || n->edit[i])return 0;
    if(n->older){
        if(count!=1 || !active_panel(n,0xcdc2cab0u))return 0;
        *pet=OLDER_PET;
    }else if(active_panel(n,0xcdc2caa7u+count))*pet=PUPPY;
    else if(active_panel(n,0xcdc2caabu+count))*pet=KITTEN;
    else return 0;
    return count;
}
/* Mirror 4937F8. Supply a temporary, game-allocated cGZString to the GUI.
 * No direct access to save files. Native validation still runs on these fields. */
static void make_text(uint32_t str[5],const char *name){
    ((VoidMethod)AT(0x404e47))(str);
    ((AppendText)AT(0x40d883))(&str[1],name);
}
static int fill_field(void *edit,const char *name){
    void *window=FN(edit,0x14,GetWindowInterface)(edit);
    if(!window)return 0;
    uint32_t str[5];
    make_text(str,name);
    FN(window,0x168,SetCaption)(window,str);
    ((VoidMethod)AT(0x4012e6))(str);
    return 1;
}
static uint32_t seed(void) {
    LARGE_INTEGER tick={0};
    QueryPerformanceCounter(&tick);
    return tick.LowPart^((uint32_t)tick.HighPart*0x85ebca6bu)^GetTickCount()^(++serial*0x9e3779b9u);
}

typedef struct {
    Naming *n;
    void *root,*request,*panel,*edits[MAX_SLOTS],*sims[MAX_SLOTS],*profiles[MAX_SLOTS];
    int count,older;
    unsigned mask;
} Target;
static void *profile_of(void *sim){
    return sim?FN(sim,0xd8,GetServicePart)(sim):NULL;
}
static int same_target(const Target *t){
    Naming *n=t->n;
    if(n->root!=t->root || n->request!=t->request || n->panel!=t->panel ||
       n->older!=t->older || !n->open ||
       n->state!=1 || memcmp(n->sim,t->sims,sizeof(t->sims)))return 0;
    for(int i=0;i<t->count;i++){
        if(n->edit[i]!=t->edits[i] || profile_of(n->sim[i])!=t->profiles[i])return 0;
    }
    return 1;
}
static int copy_text(void *str,NameBytes out){
    if(!str)return 0;
    uint32_t length=FN(str,0x1c,Get32)(str);
    if(length>=UTF8_CAP)return 0;
    const char *s=FN(str,0x18,GetBytes)(str);
    if(!s && length)return 0;
    for(unsigned i=0;i<length;i++)out[i]=s[i];
    out[length]=0;return 1;
}
static int read_field(void *edit,NameBytes out){
    void *win=FN(edit,0x14,GetWindowInterface)(edit);
    if(!win)return 0;
    void *str=FN(win,0x164,GetWindowInterface)(win);
    return copy_text(str,out);
}
#include "parents.h"
/* The hidden first-name fields give custom names the native character and
 * length checks. Always restage first names before applying a result. */
static int validate(Naming *n,void *edit,const char *text){
    NameBytes copy;
    if(!text[0])return CHECK_NAME;
    if(!fill_field(edit,text) || !read_field(edit,copy))return CHECK_BROKEN;
    if(strcmp(copy,text)!=0)return CHECK_LENGTH;
    return ((Valid)AT(0x493fca))(n,edit)?CHECK_OK:CHECK_NAME;
}
static int stage(Birth *b,int *which,int *surname){
    Target *t=b->context;
    if(!same_target(t))return CHECK_BROKEN;
    for(int i=0;i<t->count;i++){
        *which=i;
        *surname=1;
        if(!b->pet && b->family[i].replacement[0]){
            if(!b->family[i].readable)return CHECK_BROKEN;
            int result=validate(t->n,t->edits[i],b->family[i].replacement);
            if(result!=CHECK_OK)return result;
        }
        *surname=0;
        int result=validate(t->n,t->edits[i],b->names[i]);
        if(result!=CHECK_OK)return result;
    }
    return same_target(t)?CHECK_OK:CHECK_BROKEN;
}
/* The stock OK method consists of per-Sim naming (494151), one 0x93
 * notification, and a close message to a running GZ modal loop. We do
 * not start that loop, so no close message must be queued for it.
 * Use the same game allocator, event constructor, setters and dispatcher
 * as 4942b3..494363. Acquire the message before changing either profile. */
static void *new_notice(void){
    void *memory=((GameAlloc)AT(0x40126d))(0x2c);
    if(!memory)return NULL;
    void *e=((Construct)AT(0x40fb17))(memory);
    FN(e,4,Get32)(e); /* AddRef */
    FN(e,0x14,SendValue)(e,0x93);
    return e;
}
static void notify_game(void *event,void *dispatcher,void *service){
    void *manager=FN(service,0x3c,GetServicePart)(service);
    void *sim=manager?FN(manager,0x24,GetServicePart)(manager):NULL;
    int32_t first=0,second=0;
    if(sim){
        void *info=FN(sim,0x20,GetServicePart)(sim);
        if(info)first=(int16_t)FN(info,0xbc,Get32)(info);
        second=(int16_t)FN(sim,0xe4,Get32)(sim);
    }
    FN(event,0x2c,SendValue)(event,(uint32_t)first);
    FN(event,0x40,SendValue)(event,1);
    FN(event,0x54,SendValue)(event,(uint32_t)second);
    FN(dispatcher,0x0c,SendValue)(dispatcher,(uint32_t)(uintptr_t)event);
}
/* If a profile refuses a changed surname, revert earlier writes in this
 * request before handing back to the original dialog. Both names are
 * bound and refreshed by 494151 after all surname writes have succeeded. */
static int apply_family(Target *t,Birth *b){
    NameBytes saved[2];
    for(int i=0;i<t->count;i++)if(b->family[i].replacement[0]){
        FirstName current;
        if(!b->family[i].readable || !family_name(t->profiles[i],current) ||
           lstrcmpW(current,b->family[i].value[ORIGINAL]) ||
           !WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,current,-1,saved[i],UTF8_CAP,NULL,NULL))return 0;
    }
    for(int i=0;i<t->count;i++){
        const char *change=b->family[i].replacement;
        if(!change[0])continue;
        if(!put_family(t->profiles[i],change)){
            report("Surname setter declined. Reverting earlier changes.\r\n");
            for(int j=0;j<i;j++)
                if(b->family[j].replacement[0] && !put_family(t->profiles[j],saved[j]))
                    report("Warning. Surname restore failed.\r\n");
            return 0;
        }
    }
    return 1;
}
static int finish(Target *t,Birth *b){
    if(!same_target(t))return 0;
    for(int i=0;i<t->count;i++){
        NameBytes copy;
        if(!read_field(t->edits[i],copy)||strcmp(copy,b->names[i])!=0)return 0;
    }
    void *dispatcher=((Service)AT(0xec1d3f))();
    void *service=((Service)AT(0x799a0d))();
    if(!dispatcher || !service)return 0;
    void *e=new_notice();
    if(!e)return 0;
    if(!same_target(t) || (!b->pet && !apply_family(t,b))){
        FN(e,8,Get32)(e);return 0;
    }
    /* No branch back to the original dialog after this point. */
    for(int i=0;i<t->count;i++)
        ((SetName)AT(0x494151))(t->n,t->edits[i],t->sims[i]);
    if(!b->pet)advance(b,t);
    notify_game(e,dispatcher,service);
    t->n->state=2;
    FN(e,8,Get32)(e);
    FN(t->root,0x14,VoidMethod)(t->root);
    return 1;
}
static int replace(Naming *n){
    if(n->vt!=(void**)AT(0x11dedb8) || n->open || n->state ||
       !n->sim[0] || !n->request ||
       *(void**)AT(0x11dee20)!=AT(0x493594) || *(void**)AT(0x11dee24)!=AT(0x49425f))return 0;
    HWND owner=GetActiveWindow();
    if(!owner)owner=GetForegroundWindow();
    DWORD pid=0;
    if(!owner||!GetWindowThreadProcessId(owner,&pid)||pid!=GetCurrentProcessId())return 0;

    /* Controller setup is idempotent while the detached root exists. */
    if(!n->root)((BuildUi)AT(0x493594))(n);
    int pet=HUMAN;
    int count=naming_fields(n,&pet);
    if(!count)return 0;
    Target t={.n=n,.root=n->root,.request=n->request,.panel=n->panel,.count=count,.older=n->older};
    int lang=game_language();
    Birth b={.count=count,.pet=pet,.de=(lang==4||lang==39),.language=lang,.context=&t,.log=report,.check=stage};
    memcpy(t.sims,n->sim,sizeof t.sims);
    NameBytes original[MAX_SLOTS];
    for(int i=0;i<count;i++){
        t.edits[i]=n->edit[i];
        t.profiles[i]=profile_of(t.sims[i]);
        if(!t.profiles[i] || !read_field(t.edits[i],original[i]))return 0;
        for(int j=0;j<i;j++)if(t.profiles[j]==t.profiles[i])return 0;
        b.female[i]=n->female[i];b.seed[i]=seed();
    }
    if(pet){
        if(pet==OLDER_PET && !wide(original[0],b.initial_name))return 0;
        clear_pending();
    }else{
        identify(&b,&t);
        batch(&b,&t);
    }
    n->open=1;n->state=1;
    void *pause=((Service)AT(0x799a38))();
    if(pause)FN(pause,0x48,VoidMethod)(pause);
    int choice=name_dialog(module,owner,&b);
    /* Another controller extension can complete this request while Win32
     * is dispatching. Never re-open or re-apply an already confirmed result. */
    int done=n->state==2;
    if(done)clear_pending();
    else if(choice==1)done=finish(&t,&b);
    if(!done && same_target(&t)){
        /* Restore the detached captions before handing control back. */
        for(int i=0;i<count;i++)fill_field(t.edits[i],original[i]);
    }
    if(pause)FN(pause,0x4c,VoidMethod)(pause);
    n->open=0;
    if(!done)n->state=0;
    report(done?(pet?"Pet names confirmed.\r\n":count==1?"Single name confirmed.\r\n":"Twin names confirmed together.\r\n"):
                "No commit. Game dialog restored.\r\n");
    return done;
}
static uint8_t TC show_birth(void *iface){
    RunDialog original=(RunDialog)AT(0x493398);
    Naming *n=(Naming*)((uint8_t*)iface-12);
    if(InterlockedCompareExchange(&busy,1,0)!=0)
        return n->open?0:original(iface);
    int done=replace(n);
    if(!done)clear_pending();
    InterlockedExchange(&busy,0);
    return done?1:original(iface);
}
#define MATCH(address,bytes) (memcmp(AT(address),bytes,sizeof(bytes)-1)==0)
static int compatible(void){
    if(!base)return 0;
    const IMAGE_DOS_HEADER *dos=(const IMAGE_DOS_HEADER *)base;
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE || dos->e_lfanew<0 || dos->e_lfanew>4096)return 0;
    const IMAGE_NT_HEADERS32 *nt=(const IMAGE_NT_HEADERS32 *)(base+dos->e_lfanew);
    if(nt->Signature!=IMAGE_NT_SIGNATURE||nt->FileHeader.Machine!=IMAGE_FILE_MACHINE_I386||
       nt->OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR32_MAGIC||
       nt->FileHeader.TimeDateStamp!=0x48f12b6f ||
       nt->OptionalHeader.SizeOfImage!=0x2c114e0 ||
       nt->OptionalHeader.AddressOfEntryPoint!=0xa5c0da)return 0;
    return MATCH(0x90b15f,"\x8b\x13\x8d\x44\x24\x10\x50\x8b\xcb\x89\x6c\x24\x30\xff\x52\x30") &&
           MATCH(0x49321a,"\x8b\x07\x8d\x4e\x38\x51\x8b\xcf\xff\x50\x1c") &&
           MATCH(0x493398,"\xb8\x98\x46\x13\x01\xe8\xca\x94\x9c\x00\x83\xec\x14\x53\x56\x8b") &&
           MATCH(0x4934d5,"\xff\x92\xa8\x00\x00\x00\x8b\x4e\x24\x8b\x01\xff\x50\x14") &&
           MATCH(0x493fca,"\xe9\x61\x5b\xfb\xff\xe8\x98\x88\x9c\x00") &&
           MATCH(0x494151,"\xb8\xde\x47\x13\x01\xe8\x11\x87\x9c\x00\x83\xec\x28\x56\x8b\x75\x0c\x85") &&
           MATCH(0x4941af,"\x8b\x07\x8d\x4d\xcc\x51\x8b\xcf\xff\x50\x2c") &&
           MATCH(0x49427d,"\xff\x76\x34\x8b\x46\x1c\x50\xe8\xc8\xfe\xff\xff\xff\x76\x38\x8b\x46\x20\x50\x8b\xce\xe8\xba\xfe\xff\xff") &&
           MATCH(0x4942b3,"\x6a\x2c\xe8\xb3\xcf\xf6\xff\x59") &&
           MATCH(0x49433c,"\xff\x75\xf0\x8b\x07\x8b\xcf\xff\x50\x2c\x8b\x07\x6a\x01\x8b\xcf") &&
           MATCH(0x494357,"\xe8\xe3\xd9\xa2\x00\x8b\x10\x57\x8b\xc8\xff\x52\x0c\x8b\x46\x30\x6a\x01\x50") &&
           MATCH(0x494375,"\xc7\x46\x78\x02\x00\x00\x00") &&
           MATCH(0x40126d,"\xe9\xb1\xd6\x00\x00") &&
           MATCH(0x40fb17,"\x8b\xc1\x33\xc9\xc7\x00\xc8\x41\x1d\x01") &&
           MATCH(0x49331a,"\x8b\x41\x6c\xc3") &&
           *(uint8_t **)AT(0x11ded90)==AT(0x493398) &&
           *(uint8_t **)AT(0x11dedc4)==AT(0x49403e) &&
           MATCH(0x494063,"\x3d\xd8\x52\x15\x9b") &&
           MATCH(0x49418d,"\xff\x50\x14\x8b\x10\x8b\xc8\xff\x92\x64\x01\x00\x00") &&
           *(uint8_t **)AT(0x11dedd0)==AT(0x4938c4) &&
           *(uint8_t **)AT(0x11dee20)==AT(0x493594) &&
           *(uint8_t **)AT(0x11dee24)==AT(0x49425f) &&
           MATCH(0x4930bd,"\xb8\x09\x07\x91\x2d\xc3") &&
           MATCH(0x4933ac,"\x8b\x01\xff\x50\x68\x8b\x46\x24") &&
           MATCH(0x49359e,"\x83\xec\x0c\x53\x57\x33\xdb\x8b\xf9\x39\x5f\x30") &&
           MATCH(0x4931f4,"\x8b\x07\x6a\x41\x8b\xcf\xff\x50\x40\x8b\x4e\x28\x66\x48\x66\xf7\xd8\x1a\xc0\xfe\xc0\x88\x46\x4c") &&
           MATCH(0x493289,"\x88\x46\x4d\xc6\x46\x21\x00") &&
           MATCH(0x493b98,"\x8b\x4d\xe8\x33\xc0\x39\x59\x38\x0f\x95\xc0\x05\xa5\xca\xc2\xcd") &&
           MATCH(0x4937f8,"\x8b\x06\x8b\xce\xff\x50\x14\x8b\x10\x8d\x4d\xe0\x51\x8b\xc8\xff\x92\x68\x01\x00\x00") &&
           MATCH(0x493e50,"\xff\x76\x34\xff\x76\x1c\xe8\x57\xf9\xff\xff\xff\x76\x38") &&
           MATCH(0x404e47,"\x56\x8b\xf1\x8d\x4e\x04\xe8\x0b\xff\xff\xff\x83\x66\x10\x00") &&
           MATCH(0x40d883,"\x55\x8b\xec\x56\xff\x75\x08\x8b\xf1\xe8\x0f\xe4\xa4\x00") &&
           MATCH(0x4012e6+6,"\x8b\x49\x04\x85\xc9\x74\x07\x51\xe8\x3b\xd6\x00\x00\x59\xc3");
}
static int install_method(uintptr_t slot_va,uintptr_t method_va,void *replacement){
    void *volatile *slot=(void *volatile *)AT(slot_va);
    DWORD previous,unused;
    if(*slot!=AT(method_va) || !VirtualProtect((void *)slot,sizeof(void*),PAGE_READWRITE,&previous))return 0;
    void *old=InterlockedCompareExchangePointer(slot,replacement,AT(method_va));
    if(!VirtualProtect((void *)slot,sizeof(void*),previous,&unused))
        report("Warning. Could not restore the page flags.\r\n");
    return old==AT(method_va);
}
static int observe_parents(void){
    /* Genesis may own the entry instructions. Only check the untouched
     * argument reads, return, lookup method and vtable slot. */
    return MATCH(0x7f4b12,"\x0f\xbf\x4c\x24\x60\x8b\x06\x6a\x01\x51\x8b\xce\xff\x50\x40") &&
           MATCH(0x7f4b27,"\x0f\xbf\x44\x24\x64\x6a\x01\x50\x8b\xce\xff\x52\x40") &&
           MATCH(0x7f4b3f,"\x6a\x01\x50\x8b\xce\xff\x52\x40") &&
           MATCH(0x7f52d9,"\x83\xc4\x48\xc2\x18\x00") &&
           install_method(0x121e844,0x7f4ac0,(void *)&generation);
}
__declspec(dllexport) int install_baby_names(void){
    base=(uint8_t *)GetModuleHandleW(NULL);
    if(!compatible()){report("Inactive. Unsupported build or naming controller already modified.\r\n");return 0;}
    /* Use the ASI that owns this function to locate its sibling INI. */
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN|GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                          (LPCWSTR)(uintptr_t)&show_birth,&module)){
        report("Inactive. Could not pin the ASI.\r\n");return 0;
    }
    if(!install_method(0x11ded90,0x493398,(void *)&show_birth)){
        report("Inactive. Naming table unavailable.\r\n");return 0;
    }
    report(observe_parents()?"Parent lookup enabled.\r\n":"Parent lookup unavailable. Using game and custom surnames.\r\n");
    report("Baby Name Dice 0.7.0 active (UC).\r\n");return 1;
}
BOOL WINAPI DllMain(HINSTANCE dll,DWORD reason,LPVOID reserved){
    (void)dll;(void)reserved;
    if(reason==DLL_PROCESS_ATTACH)install_baby_names();
    return TRUE;
}
