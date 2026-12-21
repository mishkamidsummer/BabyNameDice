/* One dialog per game request. Each individual has a separate draft history.
 * Use the current game language. Source changes preserve all drafts. */
#include "dialog.h"
#include "sources.h"
#include <commctrl.h>
enum { ACCEPT=1001, NOTE=1002, SOURCE=1004, SOURCE_LABEL=1005,
       FIRST=1200, EDIT_NAME=0, LETTER=1, BACK=2, ROLL=3, CHILD_LABEL=4,
       FILTER_LABEL=5, RANDOM=6, COUNT=7, FAMILY=8, LAST=9, STRIDE=10, LAST_LABEL=1400 };
static HINSTANCE g_instance;
static void paint_edits(HWND,HDC);
static void die_button(const DRAWITEMSTRUCT*);
#include "ui_theme.h"
#include "die.h"

typedef struct { FirstName value; wchar_t filter; int letter_only; } Draft;
typedef struct {
    Picker pick;
    HWND edit,letter,back,roll,random,count,last,family;
    wchar_t custom[TEXT_LIMIT+2];
    int option[4],options,selected,before;
    Draft undo[HISTORY];
    int kept;
} Row;
typedef struct {
    Birth *birth;
    HWND w,accept,note,source;
    Row row[MAX_SLOTS];
    Sources lists;
    int changing,ready;
} Window;
static Window state;
static wchar_t *part(wchar_t *out,const wchar_t *s) {
    while(*s)*out++=*s++;
    *out=0;return out;
}
static wchar_t *number(wchar_t *out,unsigned n,wchar_t separator) {
    unsigned place=1;
    while(n/place>=10)place*=10;
    for(;place;place/=10){
        *out++=(wchar_t)(L'0'+(n/place)%10);
        if(place==1000)*out++=separator;
    }
    *out=0;return out;
}
static int yrow(const Birth *b,int i){return 73+i*(b->pet?110:157);}
static void paint_edits(HWND w,HDC dc){
    Window *s=(Window*)GetWindowLongPtrW(w,GWLP_USERDATA);
    if(!s || !s->birth)return;
    for(int i=0;i<s->birth->count;i++){
        int y=yrow(s->birth,i);
        RECT a={ui_px(235),ui_px(y),ui_px(540)-1,ui_px(y+36)-1};
        RECT b={ui_px(235),ui_px(y+46),ui_px(287)-1,ui_px(y+82)-1};
        RECT c={ui_px(235),ui_px(y+92),ui_px(540)-1,ui_px(y+128)-1};
        if(!s->birth->pet)ui_round(dc,c,UI_TEAL,UI_BORDER,ui_px(1),ui_px(10));
        ui_round(dc,a,UI_TEAL,UI_BORDER,ui_px(1),ui_px(10));
        ui_round(dc,b,UI_TEAL,UI_BORDER,ui_px(1),ui_px(10));
    }
}
static int blank(wchar_t c){
    return c<=32 || c==160 || (c>=0x2000 && c<=0x200b) || c==0x3000 || c==0xfeff;
}
static int read_name(HWND edit,wchar_t *out){
    wchar_t text[TEXT_LIMIT+2]={0};
    int n=GetWindowTextW(edit,text,TEXT_LIMIT+2);
    out[0]=0;
    if(n>TEXT_LIMIT)return -1;
    int a=0;
    while(a<n && blank(text[a]))a++;
    while(n>a && blank(text[n-1]))n--;
    for(int i=a;i<n;i++)out[i-a]=text[i];
    out[n-a]=0;
    return n-a;
}
static void message(Window *s,const wchar_t *de,const wchar_t *en){
    SetWindowTextW(s->note,s->birth->de?de:en);
}
static void too_long_message(Window *s){
    message(s,L"Bitte höchstens 64 Zeichen eingeben.",L"Use up to 64 characters per name.");
}
static void set_focus(HWND edit){
    SetFocus(edit);
    SendMessageW(edit,EM_SETSEL,0,-1);
}
static wchar_t initial(Row *r){
    wchar_t text[3]={0};
    GetWindowTextW(r->letter,text,3);
    return blank(text[0])?0:capital(text[0]);
}
static const wchar_t *title_for(Birth *b){
    int de=b->de;
    if(b->pet==OLDER_PET)return de?L"Wie soll dein Tier heißen?":L"Name your pet";
    if(b->pet==PUPPY){
        if(b->count==1)return de?L"Ein Welpe ist da!":L"It's a puppy!";
        return de?L"Die Welpen sind da!":L"The puppies are here!";
    }
    if(b->pet==KITTEN){
        if(b->count==1)return de?L"Ein Kätzchen ist da!":L"It's a kitten!";
        return de?L"Die Kätzchen sind da!":L"The kittens are here!";
    }
    if(b->total==3){
        if(b->offset)return de?L"Drillinge  ·  Teil 2 von 2":L"Triplets  ·  Part 2 of 2";
        return de?L"Drillinge  ·  Teil 1 von 2":L"Triplets  ·  Part 1 of 2";
    }
    if(b->total==4){
        if(b->offset)return de?L"Vierlinge  ·  Teil 2 von 2":L"Quadruplets  ·  Part 2 of 2";
        return de?L"Vierlinge  ·  Teil 1 von 2":L"Quadruplets  ·  Part 1 of 2";
    }
    if(b->count==2)return de?L"Es sind Zwillinge!":L"It's twins!";
    if(b->female[0])return de?L"Es ist ein Mädchen!":L"It's a girl!";
    return de?L"Es ist ein Junge!":L"It's a boy!";
}
static int custom(Row *r){return r->option[r->selected]==CUSTOM;}
static int add_choice(Row *r,int id,const wchar_t *label){
    if(SendMessageW(r->family,CB_ADDSTRING,0,(LPARAM)label)!=r->options)return 0;
    r->option[r->options++]=id;
    return 1;
}
static void display_family(Window *s,int i,int choice){
    Row *r=&s->row[i];
    FamilyName *f=&s->birth->family[i];
    if(choice<0 || choice>=r->options)return;
    s->changing++;
    r->selected=choice;
    SetWindowTextW(r->last,custom(r)?r->custom:f->value[r->option[choice]]);
    InvalidateRect(r->family,NULL,FALSE);
    s->changing--;
}
/* When a parent already supplies the current surname, that choice is
 * selected. Opening and confirming changes nothing unless the user edits. */
static int family_options(Window *s,int i){
    Row *r=&s->row[i];
    FamilyName *f=&s->birth->family[i];
    int de=s->birth->de,match=-1;
    SendMessageW(r->family,CB_RESETCONTENT,0,0);
    int order=f->female[0]==0 && f->female[1]==1;
    for(int k=0;k<2;k++){
        int j=k^order,id=PARENT_A+j;
        if(!f->value[id][0])continue;
        int sex=f->female[j];
        const wchar_t *label=sex==1?(de?L"Mutter":L"Mother"):
                             sex==0?(de?L"Vater":L"Father"):(de?L"Elternteil":L"Parent");
        wchar_t numbered[32];
        if(f->value[PARENT_A+1-j][0] && sex==f->female[1-j]){
            number(part(part(numbered,label),L" "),k+1,0);label=numbered;
        }
        if(match<0 && !lstrcmpW(f->value[id],f->value[ORIGINAL]))match=r->options;
        if(!add_choice(r,id,label))return 0;
    }
    if(match<0){
        match=r->options;
        if(!add_choice(r,ORIGINAL,de?L"Spielvorgabe":L"Game default"))return 0;
    }
    if(f->readable){
        if(!add_choice(r,CUSTOM,de?L"Eigener Name":L"Custom"))return 0;
    }else{
        EnableWindow(r->family,FALSE);EnableWindow(r->last,FALSE);
    }
    SendMessageW(r->family,CB_SETCURSEL,match,0);
    display_family(s,i,match);
    return 1;
}
static void refresh(Window *s){
    int de=s->birth->de,total=s->birth->count,complete=1,too_long=0,missing=0,empty_last=0;
    FirstName values[MAX_SLOTS]={{0}};
    int lengths[MAX_SLOTS]={0};
    s->changing++;
    for(int i=0;i<total;i++){
        Row *r=&s->row[i];
        lengths[i]=read_name(r->edit,values[i]);
        if(lengths[i]<0)too_long=1;
        if(lengths[i]<=0)complete=0;
        if(r->last){
            FirstName last;
            int n=read_name(r->last,last);
            if(n<0)too_long=1;
            if(!n && custom(r))empty_last=1;
            SendMessageW(r->last,WM_SETFONT,(WPARAM)ui_font(1,last),TRUE);
        }
        SendMessageW(r->edit,WM_SETFONT,(WPARAM)ui_font(1,values[i]),TRUE);
    }
    for(int i=0;i<total;i++){
        Row *r=&s->row[i];
        wchar_t c=initial(r),field[2]={c,0};
        SendMessageW(r->letter,WM_SETFONT,(WPARAM)ui_font(1,field),TRUE);
        const Names *list=r->pick.list;
        /* Either up to three littermates or one twin plus two prior babies. */
        const wchar_t *others[MAX_SLOTS-1];
        unsigned used=0;
        for(int j=0;j<total;j++)if(j!=i)others[used++]=values[j];
        if(s->birth->offset && total<=2){
            others[used++]=s->birth->earlier[0];
            others[used++]=s->birth->earlier[1];
        }
        exclude_names(&r->pick,others,used);
        unsigned n=choices(&r->pick,c);
        int valid=lengths[i]>=0;
        EnableWindow(r->roll,valid && n);
        EnableWindow(r->random,has_initial(&r->pick));
        EnableWindow(r->back,valid && r->kept>0);
        wchar_t label[96];
        if(!list->count){
            missing=1;part(label,de?L"Keine Namensliste":L"No name list");
        }else if(!n)part(label,de?L"Kein passender Name":L"No matching name");
        else {
            wchar_t *end=number(label,n,de?L'.':L',');
            end=part(end,de?(n==1?L" Name":L" Namen"):(n==1?L" name":L" names"));
            if(s->lists.use_custom && !s->lists.custom[s->birth->female[i]].count)
                part(end,de?L" (Spiel)":L" (game)");
        }
        SetWindowTextW(r->count,label);
    }
    EnableWindow(s->accept,complete && !too_long && !empty_last);
    if(too_long)too_long_message(s);
    else if(empty_last)message(s,L"Bitte einen Nachnamen eingeben.",L"Please enter a last name.");
    else if(missing)message(s,L"Namen eingeben oder Package wählen.",L"Type a name or choose a package.");
    else if(s->birth->pet && total>1)message(s,L"Für jedes Tier einen Namen eingeben oder würfeln.",L"Type or roll a name for each pet.");
    else if(s->birth->pet)message(s,L"Namen eingeben oder würfeln.",L"Type a name or roll the dice.");
    else if(total==2)message(s,L"Für jedes Baby einen Namen eingeben oder würfeln.",L"Type or roll a name for each baby.");
    else message(s,L"Vornamen eingeben oder würfeln.",L"Type a first name or roll the dice.");
    s->changing--;
}
static void put(Window *s,int i,wchar_t filter,const wchar_t *text){
    Row *r=&s->row[i];
    wchar_t letter[2]={filter,0};
    s->changing++;
    SetWindowTextW(r->letter,letter);
    if(text)SetWindowTextW(r->edit,text);
    s->changing--;
    refresh(s);
}
static void save_draft(Row *r,wchar_t filter,int letter_only){
    if(r->kept==HISTORY){
        memmove(r->undo,r->undo+1,(HISTORY-1)*sizeof *r->undo);
        --r->kept;
    }
    Draft *d=&r->undo[r->kept++];
    d->filter=filter;d->letter_only=letter_only;
    if(!letter_only)GetWindowTextW(r->edit,d->value,TEXT_LIMIT+1);
}
static void roll(Window *s,int i,int letter_only){
    Row *r=&s->row[i];
    FirstName text;
    wchar_t c=initial(r);
    wchar_t next=c;
    const wchar_t *value=NULL;
    if(letter_only){
        next=draw_initial(&r->pick,c);
        if(!next || next==c)return;
    }else{
        if(read_name(r->edit,text)<0)return;
        value=draw_name(&r->pick,c,text);
        if(!value)return;
    }
    save_draft(r,c,letter_only);
    put(s,i,next,value);
}
static void undo(Window *s,int i){
    Row *r=&s->row[i];
    if(!r->kept)return;
    Draft *d=&r->undo[--r->kept];
    if(!d->letter_only)r->pick.left=0;
    put(s,i,d->filter,d->letter_only?NULL:d->value);
    set_focus(r->edit);
}
static int encode(Window *s,HWND edit,NameBytes out,int surname,const wchar_t *current){
    FirstName name;
    int n=read_name(edit,name);
    out[0]=0;
    if(n<0)too_long_message(s);
    else if(!n){
        if(surname)message(s,L"Bitte einen Nachnamen eingeben.",L"Please enter a last name.");
        else if(s->birth->pet)message(s,L"Bitte einen Namen eingeben.",L"Please enter a name.");
        else message(s,L"Bitte einen Vornamen eingeben.",L"Please enter a first name.");
    }else{
        for(int k=0;k<n;k++)if(name[k]<32 || name[k]==127){
            message(s,L"Bitte das Steuerzeichen entfernen.",L"Please remove the control character.");
            set_focus(edit);return 0;
        }
        if(current && !lstrcmpW(current,name))return 1;
        if(WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,name,-1,out,UTF8_CAP,NULL,NULL))return 1;
        message(s,L"Bitte die Schreibweise prüfen.",L"Please check the spelling.");
    }
    set_focus(edit);return 0;
}
static void commit(Window *s){
    Birth *b=s->birth;
    for(int i=0;i<b->count;i++){
        Row *r=&s->row[i];
        if(!encode(s,r->edit,b->names[i],0,NULL))return;
        if(b->pet)continue;
        FamilyName *f=&b->family[i];
        f->replacement[0]=0;
        if(r->option[r->selected]!=ORIGINAL &&
           !encode(s,r->last,f->replacement,1,f->value[ORIGINAL]))return;
    }
    int which=0,last=0;
    int valid=b->check(b,&which,&last);
    if(valid==CHECK_OK || valid==CHECK_BROKEN){
        s->ready=0;EndDialog(s->w,valid==CHECK_OK?1:-1);return;
    }
    set_focus(last?s->row[which].last:s->row[which].edit);
    if(valid==CHECK_LENGTH)
        message(s,L"Das Spiel kürzt den Namen. Bitte anpassen.",L"The game shortens this name. Please edit it.");
    else message(s,L"Das Spiel akzeptiert diesen Namen nicht.",L"The game does not accept this name.");
}
static void reset_picks(Window *s){
    for(int i=0;i<s->birth->count;i++){
        Row *r=&s->row[i];
        start_pick(&r->pick,active_names(&s->lists,s->birth->female[i]),
                   r->pick.rng?r->pick.rng:s->birth->seed[i]);
    }
}
static void source_labels(Window *s){
    int de=s->birth->de;
    HWND combo=s->source;
    SendMessageW(combo,CB_RESETCONTENT,0,0);
    SendMessageW(combo,CB_ADDSTRING,0,(LPARAM)(de?L"Spielnamen":L"Game names"));
    if(*s->lists.filename)
        SendMessageW(combo,CB_ADDSTRING,0,(LPARAM)short_name(s->lists.filename));
    SendMessageW(combo,CB_ADDSTRING,0,(LPARAM)(de?L"Package wählen ...":L"Choose package ..."));
    SendMessageW(combo,CB_SETCURSEL,s->lists.use_custom,0);
    InvalidateRect(combo,NULL,FALSE);
}
static void switch_source(Window *s,int which){
    int ok=0;
    if(which<0)return;
    s->changing++;
    if(which==0 || (which==1 && *s->lists.filename)){
        if(s->lists.use_custom!=which){source_select(&s->lists,which);ok=1;}
    }else ok=browse_names(&s->lists,s->w,s->birth->de);
    if(ok>0)reset_picks(s);
    source_labels(s);
    refresh(s);
    if(ok<0){
        if(s->birth->pet)message(s,L"Keine Tiernamen in dieser Datei.",L"No pet names in this package.");
        else message(s,L"Keine lesbare Vornamensliste im Package.",L"No readable first names in this package.");
    }
    s->changing--;
}
/* Let Return roll while the initial has focus, including when the confirm
 * button is disabled because a name field is still empty. */
static LRESULT CALLBACK initial_proc(HWND w,UINT m,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR index){
    if(m==WM_GETDLGCODE && wp==VK_RETURN)
        return DefSubclassProc(w,m,wp,lp)|DLGC_WANTMESSAGE;
    if(m==WM_KEYDOWN && wp==VK_RETURN){
        if(state.ready && !state.changing && !(lp&(1u<<30)))roll(&state,(int)index,0);
        return 0;
    }
    if(m==WM_CHAR && wp==VK_RETURN)return 0;
    if(m==WM_NCDESTROY)RemoveWindowSubclass(w,initial_proc,id);
    return DefSubclassProc(w,m,wp,lp);
}
static void pet_label(const Birth *b,int i,wchar_t *label){
    int de=b->de;
    const wchar_t *type=b->pet==PUPPY?(de?L"Welpe":L"Puppy"):
                        b->pet==KITTEN?(de?L"Kätzchen":L"Kitten"):(de?L"Tier":L"Pet");
    wchar_t *end=part(label,type);
    if(b->count>1)end=number(part(end,L" "),i+1,0);
    part(end,b->female[i]?(de?L"  (weiblich)":L"  (Female)"):(de?L"  (männlich)":L"  (Male)"));
}
static int setup(Window *s){
    Birth *b=s->birth;
    int de=b->de,twins=b->count==2,sourceY=yrow(b,b->count)-3,foot=sourceY+54;
    HWND w=s->w;
    DWORD label_style=SS_LEFT|SS_CENTERIMAGE|SS_NOPREFIX;
    if(!ui_begin(w,title_for(b),foot+60,s->lists.look))return 0;
    for(int i=0;i<b->count;i++){
        Row *r=&s->row[i];
        int y=yrow(b,i),base=FIRST+STRIDE*i;
        wchar_t label[64];
        if(b->pet)pet_label(b,i,label);
        else if(!twins && b->total<3)part(label,de?L"Vorname":L"First name");
        else{
            wchar_t *o=number(part(label,L"Baby "),b->offset+i+1,0);
            part(o,b->female[i]?(de?L"  (Mädchen)":L"  (Girl)"):(de?L"  (Junge)":L"  (Boy)"));
        }
        if(!child(w,L"STATIC",label,label_style,base+CHILD_LABEL,28,y,200,36) ||
           !child(w,L"STATIC",de?L"Anfangsbuchstabe":L"First letter",label_style,
                  base+FILTER_LABEL,28,y+46,200,36))return 0;
        r->edit=child(w,L"EDIT",b->initial_name,WS_TABSTOP|ES_LEFT|ES_AUTOHSCROLL,base+EDIT_NAME,245,y+7,285,23);
        r->letter=child(w,L"EDIT",L"",WS_TABSTOP|ES_CENTER|ES_UPPERCASE,base+LETTER,240,y+53,42,23);
        r->roll=child(w,L"BUTTON",de?L"Würfeln":L"Roll",WS_TABSTOP,base+ROLL,551,y,52,36);
        r->back=child(w,L"BUTTON",de?L"Zurück":L"Back",WS_TABSTOP,base+BACK,614,y,118,36);
        r->random=child(w,L"BUTTON",de?L"Zufall":L"Random",WS_TABSTOP,base+RANDOM,298,y+46,118,36);
        r->count=child(w,L"STATIC",L"",label_style,base+COUNT,435,y+46,297,36);
        if(!r->edit||!r->letter||!r->roll||!r->back||!r->random||!r->count)return 0;
        if(!b->pet){
            if(!child(w,L"STATIC",de?L"Nachname":L"Last name",label_style,LAST_LABEL+i,28,y+92,200,36))return 0;
            r->last=child(w,L"EDIT",L"",WS_TABSTOP|ES_LEFT|ES_AUTOHSCROLL,base+LAST,245,y+99,285,23);
            r->family=child(w,L"COMBOBOX",L"",WS_TABSTOP|WS_VSCROLL|CBS_DROPDOWNLIST|CBS_NOINTEGRALHEIGHT,
                            base+FAMILY,551,y+92,181,160);
            if(!r->last||!r->family||!family_options(s,i))return 0;
        }
        HWND fields[]={r->edit,r->letter,r->last};
        for(int j=0;j<3;j++)if(fields[j]){
            SendMessageW(fields[j],EM_SETLIMITTEXT,j==1?1:TEXT_LIMIT+1,0);
            SendMessageW(fields[j],EM_SETMARGINS,EC_LEFTMARGIN|EC_RIGHTMARGIN,0);
        }
        if(!SetWindowSubclass(r->letter,initial_proc,2,(DWORD_PTR)i))return 0;
    }
    const wchar_t *source_title=b->pet?(de?L"Tiernamen":L"Pet names"):(de?L"Namensliste":L"Name list");
    if(!child(w,L"STATIC",source_title,label_style,SOURCE_LABEL,28,sourceY,200,36))return 0;
    s->source=child(w,L"COMBOBOX",L"",WS_TABSTOP|WS_VSCROLL|CBS_DROPDOWNLIST|CBS_NOINTEGRALHEIGHT,
                    SOURCE,235,sourceY,497,150);
    s->note=child(w,L"STATIC",L"",label_style,NOTE,28,foot,446,36);
    const wchar_t *ok=b->total>=3 && !b->offset?(de?L"Bestätigen und weiter":L"Confirm and continue"):
                            b->count>2?(de?L"Alle Namen bestätigen":L"Confirm all names"):
                            twins?(de?L"Beide Namen bestätigen":L"Confirm both names"):
                             (de?L"Namen bestätigen":L"Confirm name");
    s->accept=child(w,L"BUTTON",ok,WS_TABSTOP,ACCEPT,484,foot,248,36);
    if(!s->accept||!s->note||!s->source)return 0;
    reset_picks(s);
    source_labels(s);
    refresh(s);
    SendMessageW(w,DM_SETDEFID,ACCEPT,0);
    s->ready=1;
    SetForegroundWindow(w);set_focus(s->row[0].edit);
    return 1;
}
static INT_PTR CALLBACK choose_proc(HWND w,UINT m,WPARAM wp,LPARAM lp){
    INT_PTR reply;
    if(ui_dialog(w,m,wp,lp,&reply))return reply;
    Window *s=(Window*)GetWindowLongPtrW(w,GWLP_USERDATA);
    if(m==WM_INITDIALOG){
        s=(Window*)lp;
        SetWindowLongPtrW(w,GWLP_USERDATA,(LONG_PTR)s);
        s->w=w;
        if(!setup(s)){EndDialog(w,-1);return TRUE;}
        return FALSE;
    }
    if(!s || !s->ready || s->changing)return FALSE;
    /* Closing via Alt+F4 is an explicit escape hatch. It never accepts a
     * draft. Escape alone returns focus to the edit box. */
    if(m==WM_CLOSE){s->ready=0;EndDialog(w,-1);return TRUE;}
    if(m==WM_APP+42){switch_source(s,(int)wp);return TRUE;}
    if(m!=WM_COMMAND)return FALSE;
    int id=LOWORD(wp),code=HIWORD(wp);
    if(id==IDCANCEL){SetFocus(s->row[0].edit);return TRUE;}
    if(id==SOURCE && code==CBN_SELENDOK){
        /* Defer the file picker until the native drop-down has closed. */
        int selection=(int)SendMessageW(s->source,CB_GETCURSEL,0,0);
        if(!PostMessageW(w,WM_APP+42,(WPARAM)selection,0))switch_source(s,selection);
        return TRUE;
    }
    if((id==ACCEPT || id==IDOK) && code==BN_CLICKED){
        for(int i=0;i<s->birth->count;i++)
            if(GetFocus()==s->row[i].letter){roll(s,i,0);return TRUE;}
        s->changing++;commit(s);s->changing--;return TRUE;
    }
    if(id<FIRST || id>=FIRST+s->birth->count*STRIDE)return FALSE;
    int i=(id-FIRST)/STRIDE,kind=(id-FIRST)%STRIDE;
    Row *r=&s->row[i];
    if(s->birth->pet && (kind==FAMILY || kind==LAST))return FALSE;
    if(kind==FAMILY && code==CBN_DROPDOWN){r->before=r->selected;return TRUE;}
    if(kind==FAMILY && (code==CBN_SELCHANGE || code==CBN_SELENDOK || code==CBN_SELENDCANCEL)){
        if(code==CBN_SELENDCANCEL)SendMessageW(r->family,CB_SETCURSEL,r->before,0);
        int choice=(int)SendMessageW(r->family,CB_GETCURSEL,0,0);
        if(choice!=r->selected){display_family(s,i,choice);refresh(s);}
        if(code==CBN_SELENDOK && custom(r))set_focus(r->last);
        return TRUE;
    }
    if(kind==LAST && code==EN_CHANGE && s->birth->family[i].readable){
        GetWindowTextW(r->last,r->custom,TEXT_LIMIT+2);
        if(!custom(r)){
            r->selected=r->options-1;
            SendMessageW(r->family,CB_SETCURSEL,r->selected,0);
            InvalidateRect(r->family,NULL,FALSE);
        }
        refresh(s);return TRUE;
    }
    if((kind==EDIT_NAME || kind==LETTER) && code==EN_CHANGE){refresh(s);return TRUE;}
    if((kind==ROLL || kind==RANDOM) && code==BN_CLICKED){
        roll(s,i,kind==RANDOM);
        if(kind==ROLL)set_focus(r->edit);
        return TRUE;
    }
    if(kind==BACK && code==BN_CLICKED){undo(s,i);return TRUE;}
    return FALSE;
}
int name_dialog(HINSTANCE module,HWND owner,Birth *birth){
    struct {DLGTEMPLATE dialog;WORD menu,klass,title;} layout={
        {DS_CENTER|WS_POPUP|WS_CLIPCHILDREN,0,0,0,0,380,120},0,0,0};
    g_instance=module;
    state.birth=birth; /* Static zero initialization, cleared after each dialog. */
    sources_open(&state.lists,module,(unsigned)birth->language,birth->pet!=HUMAN);
    die_begin();
    if(birth->log){
        birth->log(die.image?"CAS dice image loaded.\r\n":"Using built-in dice button.\r\n");
        birth->log(state.lists.use_custom?"Selected custom names.\r\n":
            (state.lists.stock[0].count||state.lists.stock[1].count)?
            "Selected game names.\r\n":"No automatic list. Manual input available.\r\n");
    }
    ui_cursor_begin();
    unsigned visibility=1;
    while(ShowCursor(TRUE)<0 && visibility<16)++visibility;
    INT_PTR result=DialogBoxIndirectParamW(module,&layout.dialog,owner,choose_proc,(LPARAM)&state);
    for(unsigned i=0;i<visibility;i++)ShowCursor(FALSE);
    ui_end();ui_cursor_end();die_end();sources_close(&state.lists);
    memset(&state,0,sizeof(state));
    return result==1;
}
