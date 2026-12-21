/* Read-only check of the Apartment Life Home Birth behavior. Usage
 * check_twojeffs <Triplets & Quads.package> [Random Only.package]
 * Print synthetic inputs for test_asi.py. No package bytes are exported. */
#include "catalog.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int disk(void *f,uint32_t offset,void *out,uint32_t bytes){
    return !fseek(f,(long)offset,SEEK_SET) && fread(out,1,bytes,f)==bytes;
}
static unsigned u16(const uint8_t *p){return p[0]+256u*p[1];}
static const uint8_t *node(const Resource *r,unsigned i){
    assert(i<u16(r->bytes+66));
    return r->bytes+76+i*23;
}
static void check(const Resource *r,unsigned total,int index){
    assert(r->size>=76 && u16(r->bytes+64)==0x8007 && r->size==76+23*u16(r->bytes+66));
    assert(!memcmp(r->bytes,"Interaction - Home Birth",24));
    /* Simulate the temporary nID assignments and both successful dialogs,
     * not the pregnancy, family relationships or effects of birth. */
    unsigned id[]={2,1,3,4},temp[4]={0};
    for(int k=0;k<4;k++){
        const uint8_t *p=node(r,65-4*k);
        assert(u16(p)==2 && u16(p+7)==(unsigned)k && u16(p+9)==31);
        assert(p[12]==5 && p[13]==8 && p[14]==19);
        if(k<(int)total)temp[k]=id[k];
    }
    const uint8_t *first=node(r,66);
    unsigned pc=66,dialogs=0;
    for(int step=0;step<16 && pc!=76;step++){
        const uint8_t *p=node(r,pc),*a=p+7;
        unsigned pass=1;
        switch(u16(p)){
        case 0x24:
            assert((pc==66 || pc==75) && a[5]==0x17 && !memcmp(a,first+7,16));
            printf("%d %u %u %u %u %u %u\n",index,total,dialogs,temp[0],temp[1],temp[2],temp[3]);
            dialogs++;break;
        case 2:{
            unsigned lhs=u16(a),rhs=u16(a+2);
            assert(a[6]==8 && lhs<4 && ((a[7]==7 && !rhs) || (a[7]==8 && rhs<4)));
            unsigned val=a[7]==8?temp[rhs]:rhs;
            if(a[5]==5)temp[lhs]=val;
            else {assert(a[5]==0);pass=temp[lhs]>val;}
            break;
        }
        default:assert(0);
        }
        pc=u16(p+(pass?2:4));
    }
    assert(pc==76 && dialogs==1u+(total>2));
}
int main(int argc,char **argv){
    assert(argc>=2);
    for(int i=1;i<argc;i++){
        FILE *f=fopen(argv[i],"rb");assert(f && !fseek(f,0,SEEK_END));
        Package p={f,(uint32_t)ftell(f),disk};
        Resource r;
        assert(get_resource(&p,0x42484156,0x7f1d0f49,0x1009,&r));
        for(unsigned n=1;n<=4;n++)check(&r,n,i);
        free(r.bytes);fclose(f);
    }
}
