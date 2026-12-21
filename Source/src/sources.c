/* Resolve local packages only. Reads occur on the dialog thread and outside DllMain.
 * Paths are cached for this game session, lists are re-read for each birth. */
#include "sources.h"
#include <shlobj.h>
#include <commdlg.h>
#include <shellapi.h>
#include <stdlib.h>
typedef wchar_t Path[PATH_CAP];
static struct {
    Path downloads,game,installation,icon,uiOverride;
    /* A pet-only file or a manual override must never displace a Sim list. */
    Path preferred[2],chosen[2];
    UiLook look;
    int initialized,gameOnly[2],searched[2],haveDiePath;
} paths;
static unsigned len(const wchar_t *s){unsigned i=0;while(s[i])++i;return i;}
static int add(wchar_t *out,const wchar_t *tail){
    unsigned n=len(out);
    if(n+len(tail)+2>=PATH_CAP)return 0;
    if(n && out[n-1]!='\\' && out[n-1]!='/')out[n++]='\\';
    while(*tail)out[n++]=*tail++;
    out[n]=0;return 1;
}
static int copy(wchar_t *out,const wchar_t *s){
    if(len(s)>=PATH_CAP){*out=0;return 0;}
    while((*out++=*s++)){}
    return 1;
}
static int join(wchar_t *out,const wchar_t *root,const wchar_t *tail){
    return *root && copy(out,root) && add(out,tail);
}
const wchar_t *short_name(const wchar_t *p){
    const wchar_t *name=p;
    while(*p){if(*p=='\\'||*p=='/')name=p+1;p++;}
    return name;
}
static int up(wchar_t *s){
    unsigned n=len(s);
    while(n && s[n-1]!='\\' && s[n-1]!='/')--n;
    if(!n){*s=0;return 0;}
    s[n-1]=0;return 1;
}
static int base(const wchar_t *p,const wchar_t *q){
    while(*q)if(capital(*p++)!=capital(*q++))return 0;
    return 1;
}
static int suffix(const wchar_t *s,const wchar_t *suffix){
    unsigned n=len(s),m=len(suffix);
    return n>=m && name_equal(s+n-m,suffix);
}
static int is_dir(const wchar_t *p){
    DWORD f=GetFileAttributesW(p);
    return f!=INVALID_FILE_ATTRIBUTES && (f&FILE_ATTRIBUTE_DIRECTORY);
}
static int chunk(void *handle,uint32_t off,void *out,uint32_t size){
    DWORD got=0;
    LARGE_INTEGER n;n.QuadPart=off;
    return SetFilePointerEx(handle,n,NULL,FILE_BEGIN) && ReadFile(handle,out,size,&got,NULL) && got==size;
}
static int open_read(Package *p,const wchar_t *path){
    if(!*path)return 0;
    HANDLE h=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,
        OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(h==INVALID_HANDLE_VALUE)return 0;
    LARGE_INTEGER length;
    if(!GetFileSizeEx(h,&length) || length.QuadPart<64 || length.QuadPart>0xffffffffLL){
        CloseHandle(h);return 0;
    }
    p->length=length.LowPart;p->read=chunk;p->file=h;return 1;
}
static int load_pair(const wchar_t *path,const Sources *s,Names lists[2],int stock){
    Package f;
    if(!open_read(&f,path))return 0;
    int read=0;
    unsigned table=s->pets?PET_TABLE:SIM_TABLE;
    for(int i=0;i<2;i++)if(!lists[i].count)
        read+=load_names(&f,table+i,s->language,stock,&lists[i]);
    CloseHandle(f.file);return read;
}
static int get_die(const wchar_t *path,Resource *out){
    Package f;
    if(!open_read(&f,path))return 0;
    int ok=get_resource(&f,0x856ddbacu,0x499db772u,0xca200480u,out);
    CloseHandle(f.file);return ok;
}
static void find_downloads(Path out){
    *out=0;
    int argc=0;wchar_t **args=CommandLineToArgvW(GetCommandLineW(),&argc);
    if(args){
        for(int i=1;i<argc;i++){
            const wchar_t *p=args[i];
            if(base(p,L"-userDir:")||base(p,L"-userDir="))p+=9;
            else if(name_equal(p,L"-userDir") && i+1<argc)p=args[++i];
            else continue;
            if(join(out,p,L"Downloads")&&is_dir(out))break;
            *out=0;
        }
        LocalFree(args);
        if(*out)return;
    }
    Path docs;
    if(FAILED(SHGetFolderPathW(NULL,CSIDL_PERSONAL,NULL,SHGFP_TYPE_CURRENT,docs)) ||
       !add(docs,L"EA Games"))return;
    static const wchar_t *dirs[]={L"The Sims™ 2 Ultimate Collection",L"The Sims 2 Ultimate Collection",
        L"Die Sims™ 2 Ultimate Collection",L"Die Sims 2 Ultimate Collection",L"The Sims 2™ Ultimate Collection",
        L"Die Sims 2™ Ultimate Collection",L"The Sims 2",L"Die Sims 2",NULL};
    for(int i=0;dirs[i];i++)
        if(join(out,docs,dirs[i]) && add(out,L"Downloads") && is_dir(out))return;
    *out=0;
}
/* Keep the validated tables instead of reopening the winning file.
 * A failed candidate must leave the previous selection intact. */
static int read_custom(Sources *s,const wchar_t *path){
    Names next[2]={{0}};
    if(!load_pair(path,s,next,0))return 0;
    for(int i=0;i<2;i++){release_names(&s->custom[i]);s->custom[i]=next[i];}
    copy(s->filename,path);
    if(path!=paths.chosen[s->pets])copy(paths.chosen[s->pets],path);
    return 1;
}
static unsigned scanned,ranked;
static void prefer(const wchar_t *path,unsigned rank,Sources *s){
    if(rank>ranked && read_custom(s,path))ranked=rank;
}
/* Do not open thousands of unrelated meshes to find a replacement. A
 * differently named file can always be picked from the dialog. */
static void scan(const wchar_t *folder,int depth,Sources *s){
    if(!*folder || depth>24 || scanned++>=12000)return;
    Path wild,file;
    if(!join(wild,folder,L"*"))return;
    WIN32_FIND_DATAW entry;
    HANDLE h=FindFirstFileW(wild,&entry);
    if(h==INVALID_HANDLE_VALUE)return;
    do{
        const wchar_t *name=entry.cFileName;
        if(name_equal(name,L".")||name_equal(name,L"..") || !join(file,folder,name))continue;
        if(entry.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY){
            if(!(entry.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT))scan(file,depth+1,s);
            continue;
        }
        if(!suffix(name,L".package"))continue;
        if(name_equal(name,L"Live.package"))prefer(file,depth?100:110,s);
        else if(base(name,L"Live") && (name[4]=='(' || name[4]==' ' || name[4]=='_' || name[4]=='-'))
            prefer(file,depth?60:70,s);
        else if(suffix(name,L"live.package")||base(name,L"Names.")||base(name,L"TownieNames.")||
                base(name,s->pets?L"PetNames.":L"BabyNames."))prefer(file,depth?40:50,s);
        if(!*paths.uiOverride && (name_equal(name,L"UI.package") || name_equal(name,L"TS2-AdditionalCASOptions.package"))){
            Resource r;
            if(get_die(file,&r)){copy(paths.uiOverride,file);free(r.bytes);}
        }
    }while(FindNextFileW(h,&entry));
    FindClose(h);
}
/* The UI setting is shared by all requests. Trim optional comments and
 * match the complete name, so a truncated or invalid value selects Classic. */
static UiLook read_look(const wchar_t *ini){
    wchar_t text[96];
    DWORD n=GetPrivateProfileStringW(L"UI",L"Theme",L"",text,96,ini);
    if(!n || n>=95)return LOOK_CLASSIC;
    wchar_t *start=text;
    while(*start==' ' || *start=='\t')start++;
    wchar_t *end=start;
    while(*end && *end!=';' && *end!='#')end++;
    while(end>start && (end[-1]==' ' || end[-1]=='\t'))end--;
    *end=0;
    if(name_equal(start,L"Starship"))return LOOK_STARSHIP;
    if(name_equal(start,L"Clean"))return LOOK_CLEAN;
    if(name_equal(start,L"Pink"))return LOOK_PINK;
    return LOOK_CLASSIC;
}
static void initialize(HINSTANCE mod){
    Path p,ini,config;
    DWORD size=GetModuleFileNameW(NULL,p,PATH_CAP);
    if(size && size<PATH_CAP && up(p)&&up(p)){
        copy(paths.game,p);
        if(up(p)&&up(p))copy(paths.installation,p);
    }
    size=GetModuleFileNameW(mod,ini,PATH_CAP);
    if(size>4 && size<PATH_CAP){
        ini[size-3]='i';ini[size-2]='n';ini[size-1]='i';
        paths.look=read_look(ini);
        GetPrivateProfileStringW(L"BabyNameDice",L"Downloads",L"",paths.downloads,PATH_CAP,ini);
        GetPrivateProfileStringW(L"BabyNameDice",L"NamesPackage",L"",paths.preferred[0],PATH_CAP,ini);
        GetPrivateProfileStringW(L"BabyNameDice",L"PetNamesPackage",L"",paths.preferred[1],PATH_CAP,ini);
        GetPrivateProfileStringW(L"BabyNameDice",L"DicePackage",L"",paths.uiOverride,PATH_CAP,ini);
        GetPrivateProfileStringW(L"BabyNameDice",L"Source",L"Auto",config,PATH_CAP,ini);
        paths.gameOnly[0]=paths.gameOnly[1]=name_equal(config,L"Game");
    }
    if(!*paths.downloads)find_downloads(paths.downloads);
    paths.initialized=1;
}
static void discover(Sources *s){
    int pets=s->pets;
    Path file;
    scanned=ranked=0;
    paths.searched[pets]=1;
    const wchar_t *preferred=*paths.preferred[pets]?paths.preferred[pets]:paths.preferred[0];
    if(*preferred){
        if(preferred[1]==':' || preferred[0]=='\\')prefer(preferred,200,s);
        else if(join(file,paths.downloads,preferred))prefer(file,200,s);
    }
    if(!ranked && join(file,paths.downloads,L"Live.package"))prefer(file,110,s);
    if(!ranked)scan(paths.downloads,0,s);
}
static const wchar_t *packs[]={L"Apartment Life",L"FreeTime",L"Bon Voyage",L"Seasons",
    L"Fun with Pets\\EP4",L"Best of Business\\EP3",L"Double Deluxe\\EP2",
    L"University Life\\EP1",L"Double Deluxe\\Base",L"Base",NULL};
static int pack_file(Path out,int index,const wchar_t *rel){
    if(!index)return join(out,paths.game,rel);
    return join(out,paths.installation,packs[index-1])&&add(out,rel);
}
int dice_load(Resource *out){
    if(paths.haveDiePath)return *paths.icon && get_die(paths.icon,out);
    paths.haveDiePath=1;
    if(*paths.uiOverride && get_die(paths.uiOverride,out)){
        copy(paths.icon,paths.uiOverride);return 1;
    }
    Path path;
    for(int i=0;i==0 || packs[i-1];i++){
        if(pack_file(path,i,L"TSData\\Res\\UI\\UI.package") && get_die(path,out)){
            copy(paths.icon,path);return 1;
        }
    }
    return 0;
}
void sources_open(Sources *s,HINSTANCE mod,unsigned lang,int pets){
    s->language=lang;
    s->pets=pets;
    if(!paths.initialized)initialize(mod);
    s->look=paths.look;
    if(!paths.searched[pets])discover(s);
    else if(*paths.chosen[pets])read_custom(s,paths.chosen[pets]);
    s->use_custom=*s->filename && !paths.gameOnly[pets];
    Path p;
    for(int i=0;(i==0 || packs[i-1])&&(!s->stock[0].count||!s->stock[1].count);i++){
        if(pack_file(p,i,L"TSData\\Res\\Text\\Live.package"))load_pair(p,s,s->stock,1);
    }
}
const Names *active_names(Sources *s,int f){
    return s->use_custom && s->custom[f].count?&s->custom[f]:&s->stock[f];
}
void source_select(Sources *s,int custom){
    s->use_custom=custom;paths.gameOnly[s->pets]=!custom;
}
void sources_close(Sources *s){
    for(int i=0;i<2;i++){release_names(&s->stock[i]);release_names(&s->custom[i]);}
}
int browse_names(Sources *s,HWND owner,int de){
    Path path={0};
    OPENFILENAMEW dialog={0};
    dialog.lStructSize=sizeof(dialog);dialog.hwndOwner=owner;
    dialog.lpstrFilter=de?L"Namenslisten (*.package)\0*.package\0\0":L"Name lists (*.package)\0*.package\0\0";
    dialog.lpstrFile=path;dialog.nMaxFile=PATH_CAP;dialog.lpstrInitialDir=paths.downloads;
    dialog.lpstrTitle=s->pets?(de?L"Tiernamen wählen":L"Choose pet names"):
                               (de?L"Namensliste wählen":L"Choose a name list");
    dialog.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|OFN_FILEMUSTEXIST|OFN_HIDEREADONLY;
    if(!GetOpenFileNameW(&dialog))return 0;
    if(!suffix(path,L".package")||!read_custom(s,path))return -1;
    source_select(s,1);
    return 1;
}
