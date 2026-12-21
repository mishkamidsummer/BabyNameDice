/* Usage: check_picker fixtures-dir [real name.package ...] */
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
        current=draw_initial(&pick,current,NULL);
        assert(current && choices(&pick,current,NULL)>0);
    }
    const wchar_t *last=NULL;
    for(unsigned i=0;i<set->count;i++){
        const wchar_t *out=draw_name(&pick,0,NULL,last);
        assert(out && !seen[pick.last]++ && wcslen(out)<=64 && wcslen(out)>0);
        if(last && set->count>1)assert(!name_equal(out,last));
        last=out;
    }
    assert(!pick.left);
    const wchar_t *first=draw_name(&pick,0,NULL,last);
    if(set->count>1)assert(!name_equal(first,last));
    for(wchar_t c='a';c<='z';c++){
        unsigned total=choices(&pick,c,NULL);
        const wchar_t *choice=draw_name(&pick,c,NULL,NULL);
        if(total){
            assert(choice && capital(*choice)==capital(c));
            assert(choices(&pick,c,choice)==total-1);
            const wchar_t *next=draw_name(&pick,c,choice,NULL);
            if(total==1)assert(!next);
            else assert(next && !name_equal(next,choice) && capital(*next)==capital(c));
        }else assert(!choice);
    }
}
static void test_initials(void){
    FirstName a[]={L"Ada",L"Amy",L"Alina",L"Anne",L"Bella",L"Änne",L"1x",L"-"};
    Names set={a,8,1};
    FirstName previous[2]={L"bella",L"änne"};
    start_pick(&pick,&set,127);
    assert(has_initial(&pick,NULL));
    unsigned freq[3]={0};
    for(int i=0;i<12000;i++){
        wchar_t c=draw_initial(&pick,0,NULL);
        assert(c==L'A' || c==L'B' || c==L'Ä');
        freq[c==L'A'?0:c==L'B'?1:2]++;
        assert(draw_initial(&pick,L'a',L"Bella")==L'Ä');
        assert(draw_initial(&pick,L'ä',L"BELLA")==L'A');
    }
    for(int j=0;j<3;j++)assert(freq[j]>3600 && freq[j]<4400);
    assert(draw_name(&pick,L'A',NULL,NULL));
    unsigned left=pick.left;int last=pick.last;
    assert(draw_initial(&pick,L'A',NULL)!=L'A');
    assert(pick.left==left && pick.last==last && pick.filter==L'A');
    pick.earlier=previous;
    assert(draw_initial(&pick,L'A',L"Ada")==L'A');
    set.items=a+3;set.count=5;
    assert(!draw_initial(&pick,0,L"Anne") && !has_initial(&pick,L"ANNE"));
    set.count=0;
    assert(!draw_initial(&pick,0,NULL));
    start_pick(&pick,NULL,0);assert(!draw_initial(&pick,0,NULL) && !has_initial(&pick,NULL));
    printf("PASS random initials. 12000 trials, A %u B %u Ä %u. One or no available letters, case, siblings, punctuation and intact name bag.\n",freq[0],freq[1],freq[2]);
}
int main(int argc,char **argv){
    assert(setlocale(LC_CTYPE,"C.UTF-8"));
    test_initials();
    assert(argc>=2);
    Names n={0};
    Package stock=local(argv[1],"stock");
    assert(load_names(&stock,1,4,&n) && n.count==3 && n.language==4);
    assert(!wcscmp(n.items[2],L"Leönie"));
    check(&n);
    assert(load_names(&stock,0,39,&n) && n.count==2 && n.language==4);
    assert(load_names(&stock,1,2,&n) && n.count==1 && n.language==1);
    check(&n);release_names(&n);fclose(stock.file);
    Package test=local(argv[1],"test");
    for(int f=0;f<=1;f++){
        assert(load_names(&test,f,4,&n) && n.count==83 && n.language==1);
        start_pick(&pick,&n,127);
        assert(choices(&pick,L'ä',NULL)==1 && choices(&pick,L'Ö',NULL)==1 && choices(&pick,L'ü',NULL)==1);
        assert(choices(&pick,L'Q',L"qUiNn")==3);
        check(&n);release_names(&n);
    }
    uint32_t length=test.length;
    for(test.length=0;test.length<length;test.length++)assert(!load_names(&test,0,4,&n));
    fclose(test.file);
    Package one=local(argv[1],"one");
    assert(!load_names(&one,0,4,&n) && load_names(&one,1,4,&n));
    for(unsigned seed=1;seed<=256;seed++){
        start_pick(&pick,&n,seed);
        const wchar_t *first=draw_name(&pick,0,NULL,L"Pia");
        assert(first && !wcscmp(first,L"Primrose"));
        /* Typed name is the only one still in the bag. Avoid repeating it. */
        const wchar_t *second=draw_name(&pick,0,NULL,L"pIA");
        assert(second && !wcscmp(second,L"Primrose"));
        assert(!wcscmp(draw_name(&pick,0,NULL,second),L"Pia"));
        assert(!wcscmp(draw_name(&pick,0,L"Pia",NULL),L"Primrose"));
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
    for(int file=2;file<argc;file++){
        Package p=open_package(argv[file]);
        for(int f=0;f<2;f++){
            assert(load_names(&p,f,4,&n));
            start_pick(&pick,&n,127);
            printf("Input %d, %s. Language %u, %u unique first names. D %u, X %u.\n",
                   file-1,f?"female":"male",n.language,n.count,choices(&pick,'D',NULL),choices(&pick,'X',NULL));
            check(&n);release_names(&n);
        }
        fclose(p.file);
    }
    puts("PASS all available names drawn once before refill, no immediate repeat across cycles, A-Z, twin exclusions and empty filters.");
    return 0;
}
