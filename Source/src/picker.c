#include "picker.h"
#ifdef _WIN32
#include <windows.h>
#else
#include <wctype.h>
#endif
static unsigned below(Picker *p,unsigned n){
    uint32_t x=p->rng,limit=UINT32_MAX-UINT32_MAX%n;
    do {x^=x<<13;x^=x>>17;x^=x<<5;}while(x>limit);
    p->rng=x;return (x-1u)%n;
}
static int eligible(const Picker *p,const wchar_t *name,wchar_t filter,const wchar_t *omit){
    if(filter && capital(*name)!=filter)return 0;
    if(omit && *omit && name_equal(name,omit))return 0;
    if(p->earlier)for(int j=0;j<2;j++)
        if(*p->earlier[j] && name_equal(name,p->earlier[j]))return 0;
    return 1;
}
static int letter(wchar_t c){
    if(c<128)return c>=L'A' && c<=L'Z';
    if(c>=0xd800 && c<=0xdfff)return 0;
#ifdef _WIN32
    return IsCharAlphaW(c);
#else
    return (unsigned)c<=UINT16_MAX && iswalpha(c)!=0;
#endif
}
int has_initial(const Picker *p,const wchar_t *omit){
    if(!p->list)return 0;
    for(unsigned i=0;i<p->list->count;i++){
        const wchar_t *name=p->list->items[i];
        if(eligible(p,name,0,omit) && letter(capital(*name)))return 1;
    }
    return 0;
}
/* Give each distinct usable initial the same chance, regardless of how
 * many names start with it. An excluded name must not hide a different
 * available name that starts with the same letter. Keep the name bag intact. */
wchar_t draw_initial(Picker *p,wchar_t current,const wchar_t *omit){
    if(!p->list)return 0;
    uint8_t seen[(UINT16_MAX+1u)/8]={0};
    unsigned count=0;
    wchar_t result=0;
    current=capital(current);
    for(unsigned i=0;i<p->list->count;i++){
        const wchar_t *name=p->list->items[i];
        wchar_t c=capital(*name);
        unsigned index=(unsigned)c>>3,bit=1u<<(c&7);
        if(index>=sizeof seen || (seen[index]&bit) || !eligible(p,name,0,omit))continue;
        seen[index]|=(uint8_t)bit;
        if(!letter(c))continue;
        if(c==current){if(!count)result=c;continue;}
        if(++count==1 || below(p,count)==0)result=c;
    }
    return result;
}
unsigned choices(const Picker *p,wchar_t filter,const wchar_t *omit){
    const Names *set=p->list;
    if(!set)return 0;
    filter=capital(filter);
    if(!filter && !p->earlier && (!omit||!*omit))return set->count;
    unsigned n=0;
    for(unsigned i=0;i<set->count;i++)n+=eligible(p,set->items[i],filter,omit);
    return n;
}
void start_pick(Picker *p,const Names *set,uint32_t seed){
    p->list=set;p->earlier=NULL;p->left=p->available=0;p->last=-1;p->rng=seed?seed:0x692a3d85;
    p->filter=0;p->omit[0]=0;
}
const wchar_t *draw_name(Picker *p,wchar_t filter,const wchar_t *omit,const wchar_t *previous){
    if(!p->list || !p->list->count || p->list->count>MAX_LIST)return NULL;
    if(!omit)omit=L"";
    filter=capital(filter);
    /* A manually entered name can be the final item left in the bag.
     * In this case restart the cycle to avoid rolling that same name. */
    if(p->left==1 && p->available>1 && previous &&
       name_equal(p->list->items[p->bag[0]],previous))p->left=0;
    if(filter!=p->filter || !p->left || !name_equal(omit,p->omit)){
        p->left=0;p->filter=filter;
        unsigned k=0;
        while(omit[k] && k<TEXT_LIMIT){p->omit[k]=omit[k];k++;}
        p->omit[k]=0;
        for(unsigned i=0;i<p->list->count;i++)
            if(eligible(p,p->list->items[i],filter,omit))p->bag[p->left++]=(uint16_t)i;
        p->available=p->left;
    }
    if(!p->left)return NULL;
    unsigned n=p->left;
    /* If the sampled entry matches the field, sample from the n-1 other
     * slots. This keeps them equiprobable without scanning the bag. */
    unsigned selected=below(p,n);
    unsigned id=p->bag[selected];
    if(n>1 && (previous?name_equal(p->list->items[id],previous):(int)id==p->last)){
        unsigned alternate=below(p,n-1);
        selected=alternate+(alternate>=selected);
    }
    p->last=p->bag[selected];
    p->bag[selected]=p->bag[--p->left];
    return p->list->items[p->last];
}
