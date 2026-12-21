/* UC's genetics service takes two parent nIDs and a child nID. Observe the
 * vtable call so Genesis can still handle the actual method. Never replace
 * the genetics result, assume an argument order, or retain an owned object.
 * All simulation callbacks here are on the game's simulation/UI thread. */
typedef uint8_t (TC *Generate)(void *,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t);
typedef void *(TC *Lookup)(void *,int32_t,int);
typedef int16_t (TC *Property)(void *,int);
typedef void (TC *CopyString)(void *,void *);
typedef uint8_t (TC *WriteString)(void *,const void *);
typedef struct {
    int16_t nid;
    void *neighbor;  /* comparison only. Re-query the live object before use */
} Identity;
typedef struct {
    void *directory;
    Identity parent[2],child[4];
    unsigned count;
} Family;
static Family pending;
typedef struct {
    void *directory,*next[2],*profiles[2];
    FirstName earlier[2];
} Continuation;
static Continuation follow;
static void clear_pending(void){
    pending=(Family){0};follow=(Continuation){0};
}
static void *directory(void){
    void *service=((Service)AT(0x799a0d))();
    return service?FN(service,0x28,GetServicePart)(service):NULL;
}
static void *lookup(void *dir,int16_t id){
    return dir && id && id!=-1 ? FN(dir,0x40,Lookup)(dir,id,1):NULL;
}
static void *resolve(void *dir,Identity id){
    void *live=lookup(dir,id.nid);
    return live==id.neighbor?live:NULL;
}
static void *sim_of(void *neighbor){
    return neighbor?FN(neighbor,0x28,GetServicePart)(neighbor):NULL;
}
static uint8_t TC generation(void *self,uint32_t species,uint32_t a,uint32_t b,
                             uint32_t child,uint32_t f5,uint32_t f6){
    uint8_t ok=((Generate)AT(0x7f4ac0))(self,species,a,b,child,f5,f6);
    if(!ok || busy)return ok;
    void *dir=directory();
    Identity kid={(int16_t)child,lookup(dir,(int16_t)child)};
    if(!kid.neighbor || kid.nid==(int16_t)a || kid.nid==(int16_t)b)return ok;
    Identity parents[2]={{(int16_t)a,lookup(dir,(int16_t)a)},
                         {(int16_t)b,lookup(dir,(int16_t)b)}};
    if(!parents[0].neighbor && !parents[1].neighbor)return ok;
    if(parents[0].nid>parents[1].nid){
        Identity temp=parents[0];parents[0]=parents[1];parents[1]=temp;
    }
    Family *p=&pending;
    /* All children from the TwoJeffs birth are created before its first dialog. */
    int reset=dir!=p->directory || follow.directory || p->count==4;
    follow=(Continuation){0};
    for(int i=0;i<2;i++)
        if(p->parent[i].nid!=parents[i].nid || p->parent[i].neighbor!=parents[i].neighbor)reset=1;
    if(reset)*p=(Family){.directory=dir,.parent={parents[0],parents[1]}};
    for(unsigned i=0;i<p->count;i++)if(p->child[i].nid==kid.nid){
        p->child[i]=kid;return ok;
    }
    p->child[p->count++]=kid;
    return ok;
}
static int wide(const char *text,FirstName out){
    if(MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text,-1,out,TEXT_LIMIT+1))return 1;
    out[0]=0;
    return 0;
}
static int family_name(void *profile,FirstName out){
    uint32_t str[5];
    ((VoidMethod)AT(0x404e47))(str);
    FN(profile,0x1c,CopyString)(profile,str);
    NameBytes text;
    int ok=copy_text(str,text) && wide(text,out);
    ((VoidMethod)AT(0x4012e6))(str);
    return ok;
}
static int put_family(void *profile,const char *name){
    uint32_t str[5];
    make_text(str,name);
    int ok=FN(profile,0x30,WriteString)(profile,str);
    ((VoidMethod)AT(0x4012e6))(str);
    return ok;
}
static int member(Family *p,void *sim){
    for(unsigned j=0;j<p->count;j++)
        if(sim_of(resolve(p->directory,p->child[j]))==sim)return (int)j;
    return -1;
}
/* TwoJeffs can supply the human naming controller twice. Only link requests
 * for distinct, live babies already observed together before the first OK.
 * Ordering within a pair may differ from genetics generation order. */
static void identify(Birth *b,Target *t){
    Family *p=&pending;
    for(int i=0;i<b->count;i++)
        b->family[i].readable=family_name(t->profiles[i],b->family[i].value[ORIGINAL]);
    if(p->count<(unsigned)b->count || directory()!=p->directory)goto discard;
    for(int i=0;i<b->count;i++){
        int id=member(p,t->sims[i]);
        if(id<0)goto discard;
        t->mask|=1u<<id;
    }
    for(unsigned i=0;i<p->count;i++){
        void *neighbor=resolve(p->directory,p->child[i]);
        if(!neighbor || FN(neighbor,0x40,Property)(neighbor,0x3a)>1)goto discard;
    }
    for(int j=0;j<2;j++){
        void *parent=resolve(p->directory,p->parent[j]);
        if(!parent || (j && p->parent[0].nid==p->parent[j].nid))continue;
        void *profile=profile_of(sim_of(parent));
        FirstName surname={0};
        if(!profile || !family_name(profile,surname) || !*surname)continue;
        int sex=FN(parent,0x40,Property)(parent,0x41);
        for(int i=0;i<b->count;i++){
            FamilyName *f=&b->family[i];
            if(!f->readable)continue;
            memcpy(f->value[PARENT_A+j],surname,sizeof surname);
            f->female[j]=sex;
        }
    }
    return;
discard:
    pending=(Family){0};
    t->mask=0;
}
static void batch(Birth *b,Target *t){
    void **sim=t->sims;
    int second=sim[0]==sim[2];
    int first=b->count==2 && follow.next[1]==sim[0];
    if(follow.directory && directory()==follow.directory &&
       follow.next[first]==sim[0] && follow.next[1-first]==sim[1] &&
       follow.profiles[first]==t->profiles[0] && follow.profiles[1-first]==t->profiles[1]){
        memcpy(b->earlier,follow.earlier,sizeof b->earlier);
        second=1;
    }
    follow=(Continuation){0};
    if(second){
        b->offset=2;b->total=2+b->count;
    }else if(sim[2]){
        b->total=sim[3]?4:3;
    }else if(t->mask && b->count==2 && pending.count>2){
        /* Also accept builds that forward only the two active slots. */
        b->total=(int)pending.count;
    }
    if(b->total)report(second?"Multiple birth, part 2.\r\n":"Multiple birth, part 1.\r\n");
}
static void advance(Birth *b,Target *t){
    if(b->total<3 || b->offset || b->count!=2){
        clear_pending();return;
    }
    follow.directory=directory();
    if(t->sims[2]){
        follow.next[0]=t->sims[2];follow.next[1]=t->sims[3];
    }else{
        unsigned k=0;
        for(unsigned j=0;j<pending.count && k<2;j++)if(!(t->mask & (1u<<j)))
            follow.next[k++]=sim_of(resolve(follow.directory,pending.child[j]));
    }
    for(int i=0;i<2;i++){
        follow.profiles[i]=profile_of(follow.next[i]);
        wide(b->names[i],follow.earlier[i]);
    }
}
