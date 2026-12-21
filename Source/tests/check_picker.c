/* Usage: check_picker fixtures-dir [real Sim names.package ...] [--pets pet names.package ...] */
#include "picker.h"
#include <stdio.h>
#include <locale.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <wchar.h>
static int disk(void *f,uint32_t offset,void *out,uint32_t bytes){
    return fseek(f,(long)offset,SEEK_SET)==0 && fread(out,1,bytes,f)==bytes;
}
static Package open_package(const char *file){
    FILE *f=fopen(file,"rb");assert(f);
    assert(!fseek(f,0,SEEK_END));
    long len=ftell(f);assert(len>=0);
    Package p={f,(uint32_t)len,disk};
    return p;
}
static Package local(const char *dir,const char *name){
    char file[2048];int n=snprintf(file,sizeof file,"%s/%s.package",dir,name);
    assert(n>0 && n<2048);
    return open_package(file);
}
static Picker pick;
static void check(const Names *set){
    assert(set->count && set->items);
    unsigned seen[65535]={0};
    start_pick(&pick,set,127);
    wchar_t current=0;
    for(int j=0;j<20;j++){
        current=draw_initial(&pick,current);
        assert(current && choices(&pick,current)>0);
    }
    const wchar_t *last=NULL;
    for(unsigned i=0;i<set->count;i++){
        const wchar_t *out=draw_name(&pick,0,last);
        assert(out && !seen[pick.last]++ && wcslen(out)<=64 && wcslen(out)>0);
        if(last && set->count>1)assert(!name_equal(out,last));
        last=out;
    }
    assert(!pick.left);
    const wchar_t *first=draw_name(&pick,0,last);
    if(set->count>1)assert(!name_equal(first,last));
    for(wchar_t c='a';c<='z';c++){
        exclude_names(&pick,NULL,0);
        unsigned total=choices(&pick,c);
        const wchar_t *choice=draw_name(&pick,c,NULL);
        if(total){
            assert(choice && capital(*choice)==capital(c));
            exclude_names(&pick,&choice,1);
            assert(choices(&pick,c)==total-1);
            const wchar_t *next=draw_name(&pick,c,NULL);
            if(total==1)assert(!next);
            else assert(next && !name_equal(next,choice) && capital(*next)==capital(c));
        }else assert(!choice);
    }
}
static void test_initials(void){
    FirstName a[]={L"Ada",L"Amy",L"Alina",L"Anne",L"Bella",L"Änne",L"1x",L"-"};
    Names set={a,8,1};
    const wchar_t *siblings[]={L"bella",L"änne",L"Ada"};
    start_pick(&pick,&set,127);
    assert(has_initial(&pick));
    unsigned freq[3]={0};
    for(int i=0;i<12000;i++){
        exclude_names(&pick,NULL,0);
        wchar_t c=draw_initial(&pick,0);
        assert(c==L'A' || c==L'B' || c==L'Ä');
        freq[c==L'A'?0:c==L'B'?1:2]++;
        exclude_names(&pick,siblings,1);
        assert(draw_initial(&pick,L'a')==L'Ä');
        assert(draw_initial(&pick,L'ä')==L'A');
    }
    for(int j=0;j<3;j++)assert(freq[j]>3600 && freq[j]<4400);
    assert(draw_name(&pick,L'A',NULL));
    unsigned left=pick.left;int last=pick.last;
    assert(draw_initial(&pick,L'A')!=L'A');
    assert(pick.left==left && pick.last==last && pick.filter==L'A');
    exclude_names(&pick,siblings,3);
    assert(draw_initial(&pick,L'A')==L'A');
    set.items=a+3;set.count=5;
    siblings[2]=L"ANNE";exclude_names(&pick,siblings,3);
    assert(!draw_initial(&pick,0) && !has_initial(&pick));
    set.count=0;
    assert(!draw_initial(&pick,0));
    start_pick(&pick,NULL,0);assert(!draw_initial(&pick,0) && !has_initial(&pick));
    printf("PASS random initials. 12000 trials, A %u B %u Ä %u. One or no available letters, case, siblings, punctuation and intact name bag.\n",freq[0],freq[1],freq[2]);
}
int main(int argc,char **argv){
    assert(setlocale(LC_CTYPE,"C.UTF-8"));
    test_initials();
    assert(argc>=2);
    Names n={0};
    Package stock=local(argv[1],"stock");
    assert(load_names(&stock,SIM_TABLE+1,4,0,&n) && n.count==3 && n.language==4);
    assert(!wcscmp(n.items[2],L"Leönie"));
    check(&n);
    assert(load_names(&stock,SIM_TABLE,39,0,&n) && n.count==2 && n.language==4);
    assert(load_names(&stock,SIM_TABLE+1,2,0,&n) && n.count==1 && n.language==1);
    check(&n);release_names(&n);fclose(stock.file);
    Package test=local(argv[1],"test");
    for(int f=0;f<=1;f++){
        assert(load_names(&test,SIM_TABLE+f,4,0,&n) && n.count==83 && n.language==1);
        start_pick(&pick,&n,127);
        assert(choices(&pick,L'ä')==1 && choices(&pick,L'Ö')==1 && choices(&pick,L'ü')==1);
        exclude_names(&pick,(const wchar_t *[]){L"qUiNn"},1);
        assert(choices(&pick,L'Q')==3);
        check(&n);release_names(&n);
    }
    uint32_t length=test.length;
    for(test.length=0;test.length<length;test.length++)assert(!load_names(&test,SIM_TABLE,4,0,&n));
    fclose(test.file);
    Package one=local(argv[1],"one");
    assert(!load_names(&one,SIM_TABLE,4,0,&n) && load_names(&one,SIM_TABLE+1,4,0,&n));
    for(unsigned seed=1;seed<=256;seed++){
        start_pick(&pick,&n,seed);
        const wchar_t *first=draw_name(&pick,0,L"Pia");
        assert(first && !wcscmp(first,L"Primrose"));
        /* Typed name is the only one still in the bag. Avoid repeating it. */
        const wchar_t *second=draw_name(&pick,0,L"pIA");
        assert(second && !wcscmp(second,L"Primrose"));
        assert(!wcscmp(draw_name(&pick,0,second),L"Pia"));
        exclude_names(&pick,(const wchar_t *[]){L"Pia"},1);
        assert(!wcscmp(draw_name(&pick,0,NULL),L"Primrose"));
    }
    puts("PASS manual override and final remaining entry across 256 seeds.");
    release_names(&n);fclose(one.file);
    Package icons=local(argv[1],"icons");
    Resource image;
    assert(!get_resource(&icons,0x856ddbac,0x499db771,0xca200480,&image));
    assert(get_resource(&icons,0x856ddbac,0x499db772,0xca200480,&image));
    assert(image.size>=33 && !memcmp(image.bytes,"\x89PNG",4));
    free(image.bytes);fclose(icons.file);
    Package refs=local(argv[1],"refs");
    assert(get_resource(&refs,1,2,3,&image));
    assert(image.size==20 && !memcmp(image.bytes,"ABCDABCDABCDABCDABCD",20));
    free(image.bytes);
    assert(!get_resource(&refs,1,2,4,&image));
    fclose(refs.file);
    puts("PASS DBPF 20/24-byte indexes, QFS, languages, duplicate removal, invalid entries, Unicode, incomplete files, exact UI resource IDs.");
    Package pets=local(argv[1],"pets"),game=local(argv[1],"animalgame");
    assert(!load_names(&pets,SIM_TABLE,4,0,&n));
    for(unsigned sex=0;sex<2;sex++){
        assert(load_names(&pets,PET_TABLE+sex,4,0,&n) && n.count==7 && n.language==1);
        assert(!wcscmp(n.items[0],sex?L"Mila":L"Milo"));
        start_pick(&pick,&n,133);
        const wchar_t *siblings[]={L"mO",L"MIKA",sex?L"mona":L"max"};
        assert(draw_name(&pick,L'M',NULL) && pick.left==3);
        exclude_names(&pick,siblings,3);
        assert(!pick.left && choices(&pick,L'M')==1);
        assert(!wcscmp(draw_name(&pick,L'M',NULL),n.items[0]));
        exclude_names(&pick,siblings,2);
        assert(choices(&pick,L'M')==2);
        assert(load_names(&game,PET_TABLE+sex,39,1,&n) && n.language==4);
        assert(load_names(&game,PET_TABLE+sex,2,1,&n) && n.language==1);
        release_names(&n);
    }
    fclose(pets.file);fclose(game.file);
    puts("PASS pet STR# EA/EB, separate Sim and pet tables, languages, four pets and exclusion updates.");
    unsigned table=SIM_TABLE;
    int input=0;
    for(int file=2;file<argc;file++){
        if(!strcmp(argv[file],"--pets")){table=PET_TABLE;continue;}
        Package p=open_package(argv[file]);
        input++;
        for(int f=0;f<2;f++){
            assert(load_names(&p,table+f,4,0,&n));
            start_pick(&pick,&n,127);
            printf("Input %d, %s %s. Language %u, %u unique names. D %u, X %u.\n",
                   input,table==PET_TABLE?"pet":"Sim",f?"female":"male",n.language,n.count,choices(&pick,'D'),choices(&pick,'X'));
            check(&n);release_names(&n);
        }
        fclose(p.file);
    }
    puts("PASS all available names drawn once before refill, no immediate repeat across cycles, A-Z, sibling exclusions and empty filters.");
    return 0;
}
