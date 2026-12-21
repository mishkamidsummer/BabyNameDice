/* Read-only DBPF 1.x resources. Only the requested entry is decompressed.
 * No game or custom first names are compiled into this plugin. */
#include "catalog.h"
#include <stdlib.h>
#define MAX_DATA (12u*1024u*1024u)
static unsigned le16(const uint8_t *p){return p[0]+((unsigned)p[1]<<8);}
static unsigned le32(const uint8_t *p){return le16(p)+(le16(p+2)<<16);}
static unsigned be24(const uint8_t *p){return (p[0]<<16)+(p[1]<<8)+p[2];}
static int read_at(Package *p,uint32_t offset,void *out,uint32_t amount){
    return offset<=p->length && amount<=p->length-offset && p->read(p->file,offset,out,amount);
}
/* RefPack streams consist of literal runs and overlapping backreferences. */
static int expand(const uint8_t *s,unsigned size,uint8_t *dst,unsigned capacity){
    unsigned pos=0,used=0;
    while(pos<size){
        unsigned a=s[pos++],nraw=0,run=0,off=0;
        if(a>=0xfc)nraw=a&3;
        else if(a>=0xe0)nraw=((a&31)+1)*4;
        else if(a>=0xc0){
            if(size-pos<3)return 0;
            nraw=a&3;run=5+((a&12)<<6)+s[pos+2];
            off=1+((a&16)<<12)+(s[pos]<<8)+s[pos+1];pos+=3;
        }else if(a>=0x80){
            if(size-pos<2)return 0;
            nraw=s[pos]>>6;run=4+(a&63);
            off=1+((s[pos]&63)<<8)+s[pos+1];pos+=2;
        }else{
            if(pos>=size)return 0;
            nraw=a&3;run=3+((a>>2)&7);off=1+((a&0x60)<<3)+s[pos++];
        }
        if(nraw>size-pos || nraw>capacity-used)return 0;
        for(unsigned j=0;j<nraw;j++)dst[used++]=s[pos++];
        if(run>capacity-used || off>used)return 0;
        for(unsigned j=0;j<run;j++){dst[used]=dst[used-off];used++;}
        if(a>=0xfc)return used==capacity;
    }
    return used==capacity;
}
static int entry(Package *file,uint32_t start,uint32_t size,Resource *out){
    if(!size || size>MAX_DATA || start>file->length || size>file->length-start)return 0;
    uint8_t *raw=malloc(size);
    if(!raw)return 0;
    if(!read_at(file,start,raw,size)){free(raw);return 0;}
    unsigned q=0;
    if(size>=9 && raw[4]==0x10 && raw[5]==0xfb)q=9;
    else if(size>=5 && raw[0]==0x10 && raw[1]==0xfb)q=5;
    if(q){
        unsigned n=be24(raw+q-3);
        if(!n || n>MAX_DATA){free(raw);return 0;}
        uint8_t *plain=malloc(n);
        int ok=plain && expand(raw+q,size-q,plain,n);
        free(raw);
        if(!ok){free(plain);return 0;}
        raw=plain;size=n;
    }
    out->bytes=raw;out->size=size;
    return 1;
}
int get_resource(Package *f,uint32_t type,uint32_t group,uint32_t id,Resource *out){
    uint8_t header[64],block[24*128];
    out->bytes=NULL;out->size=0;
    if(!read_at(f,0,header,sizeof(header)) || le32(header)!=0x46504244u ||
       le32(header+4)!=1 || le32(header+32)!=7)return 0;
    unsigned count=le32(header+36),pos=le32(header+40),size=le32(header+44);
    if(!count || count>1000000 || pos<64 || pos>f->length || size>f->length-pos)return 0;
    unsigned stride=size/count;
    if((stride!=20 && stride!=24) || size!=stride*count)return 0;
    unsigned at=0,len=0,best=0;
    while(count){
        unsigned n=count>128?128:count;
        if(!read_at(f,pos,block,n*stride))return 0;
        for(unsigned j=0;j<n;j++){
            const uint8_t *p=block+j*stride;
            if(le32(p)!=type || le32(p+8)!=id || (stride==24 && le32(p+12)))continue;
            unsigned g=le32(p+4);
            unsigned rank=g==group?2:(type==0x53545223u?1:0);
            if(!rank || rank<best)continue;
            best=rank;at=le32(p+stride-8);len=le32(p+stride-4);
        }
        pos+=n*stride;count-=n;
    }
    return best && entry(f,at,len,out);
}
wchar_t capital(wchar_t c){
    unsigned x=(unsigned)c;
    if((x>='a'&&x<='z')||(x>=0xe0&&x<=0xf6)||(x>=0xf8&&x<=0xfe)||
       (x>=0x3b1&&x<=0x3cb&&x!=0x3c2)||(x>=0x430&&x<=0x44f))return (wchar_t)(x-32);
    if(x>=0x450&&x<=0x45f)return (wchar_t)(x-80);
    if(x==0xff)return 0x178;
    if(x==0x131)return 'I';
    if(x==0x3c2)return 0x3a3;
    if(x==0xdf)return 0x1e9e;
    if((x>=0x101&&x<=0x137&&(x&1))||(x>=0x13a&&x<=0x148&&!(x&1))||
       (x>=0x14b&&x<=0x177&&(x&1))||(x>=0x17a&&x<=0x17e&&!(x&1)))return (wchar_t)(x-1);
    return c;
}
int name_equal(const wchar_t *a,const wchar_t *b){
    if(!a || !b)return 0;
    while(*a && capital(*a)==capital(*b)){a++;b++;}
    return !*a && !*b;
}
static int decode(const uint8_t *p,const uint8_t *end,wchar_t *out,int western){
    static const uint16_t cp1252[32]={0x20ac,0,0x201a,0x192,0x201e,0x2026,0x2020,0x2021,
        0x2c6,0x2030,0x160,0x2039,0x152,0,0x17d,0,0,0x2018,0x2019,0x201c,0x201d,
        0x2022,0x2013,0x2014,0x2dc,0x2122,0x161,0x203a,0x153,0,0x17e,0x178};
    unsigned n=0;
    while(p<end){
        unsigned c=*p++;
        if(c>=128 && western){if(c<160)c=cp1252[c-128];}
        else if(c>=128){
            if(c<194 || c>=245)return -1;
            unsigned k=c<224?1:c<240?2:3;
            c&=(1u<<(6-k))-1;
            if((unsigned)(end-p)<k)return -1;
            for(unsigned j=0;j<k;j++){
                if((*p&192)!=128)return -1;
                c=(c<<6)|(*p++&63);
            }
            if((k==2&&c<2048)||(k==3&&c<65536)||c>0x10ffff||(c>=0xd800&&c<=0xdfff))return -1;
        }
        if(c<32 || (c>=127&&c<=159) || c==0xfffd || c==0xfeff ||
           c=='/' || c==92 || c==':' || c==';' || c=='*' || c=='?' || c=='<' || c=='>' || c=='|')return 0;
        if(!n && c==160)continue;
        if(c>=0x10000){
            if(n>=TEXT_LIMIT-1)return 0;
            c-=0x10000;out[n++]=(wchar_t)(0xd800+(c>>10));c=0xdc00+(c&1023);
        }
        if(n>=TEXT_LIMIT)return 0;
        out[n++]=(wchar_t)c;
    }
    while(n && (out[n-1]==160 || out[n-1]==32))n--;
    out[n]=0;return (int)n;
}
static int next(const uint8_t **at,const uint8_t *end,const uint8_t **a,const uint8_t **b){
    const uint8_t *p=*at;
    if(p>=end)return -1;
    unsigned lang=*p++;
    *a=p;
    while(p<end && *p)p++;
    if(p>=end)return -1;
    *b=p++;
    while(p<end && *p)p++;
    if(p>=end)return -1;
    *at=p+1;
    return (int)lang;
}
static int decode_name(const uint8_t *a,const uint8_t *b,wchar_t *out){
    while(a<b && *a<=32)a++;
    while(a<b && b[-1]<=32)b--;
    if(a==b || b-a>4*TEXT_LIMIT)return 0;
    int n=decode(a,b,out,0);
    return (n>=0?n:decode(a,b,out,1))>0;
}
static int parse(Resource r,int female,unsigned lang,Names *list,int stock){
    if(r.size<68 || le16(r.bytes+64)!=0xfffdu)return 0;
    /* Custom files also require the expected resource title. The game's
     * known Text/Live.package can have a localized or absent title. */
    const char *want=female?"Female first names":"Male first names";
    for(unsigned i=0;!stock && want[i];i++)
        if(capital(r.bytes[i])!=capital((unsigned char)want[i]))return 0;
    unsigned total=le16(r.bytes+66),counts[256]={0};
    const uint8_t *p=r.bytes+68,*end=r.bytes+r.size,*a,*b;
    FirstName name;
    for(unsigned i=0;i<total;i++){
        int id=next(&p,end,&a,&b);
        if(id<0)return 0;
        if(decode_name(a,b,name))counts[id]++;
    }
    unsigned order[]={lang,lang==39?4:lang,1,2,4,0};
    unsigned target=256;
    for(unsigned i=0;i<sizeof(order)/sizeof(*order);i++)
        if(order[i]<256 && counts[order[i]]){target=order[i];break;}
    if(target==256)for(unsigned i=0;i<256;i++)if(counts[i]){target=i;break;}
    if(target==256)return 0;
    FirstName *items=malloc(sizeof(FirstName)*counts[target]);
    unsigned cap=2;
    while(cap<2*counts[target])cap*=2;
    unsigned *table=calloc(cap,sizeof(*table));
    if(!items || !table){free(items);free(table);return 0;}
    p=r.bytes+68;
    unsigned used=0;
    for(unsigned i=0;i<total;i++){
        int id=next(&p,end,&a,&b);
        if(id!=(int)target || !decode_name(a,b,name))continue;
        unsigned h=2166136261u;
        for(unsigned j=0;name[j];j++)h=(h^(unsigned)capital(name[j]))*16777619u;
        h&=cap-1;
        while(table[h] && !name_equal(items[table[h]-1],name))h=(h+1)&(cap-1);
        if(table[h])continue;
        unsigned j=0;
        do{items[used][j]=name[j];}while(name[j++]);
        table[h]=++used;
    }
    free(table);
    if(!used){free(items);return 0;}
    list->items=items;list->count=used;list->language=target;
    return 1;
}
static int load_table(Package *f,int female,unsigned lang,Names *result,int stock){
    Resource r;
    if(!get_resource(f,0x53545223u,0xffffffffu,150u+(unsigned)female,&r))return 0;
    Names n={0};
    int ok=parse(r,female,lang,&n,stock);
    free(r.bytes);
    if(ok){release_names(result);*result=n;}
    return ok;
}
int load_names(Package *f,int female,unsigned lang,Names *result){
    return load_table(f,female,lang,result,0);
}
int load_game_names(Package *f,int female,unsigned lang,Names *result){
    return load_table(f,female,lang,result,1);
}
void release_names(Names *n){
    free(n->items);n->items=NULL;n->count=n->language=0;
}
