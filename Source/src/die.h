/* Resolve the CAS randomisation button from the installed UI package.
 * The plugin contains no image data from Additional CAS Options. */
#include <stdlib.h>
static struct { HICON image; int width,height,frames; } die;
static unsigned png_word(const unsigned char *p){
    return ((unsigned)p[0]<<24)|((unsigned)p[1]<<16)|((unsigned)p[2]<<8)|p[3];
}
static int sprite_frames(unsigned w,unsigned h){
    if(w>1024 || w<8 || h<8 || h>256)return 0;
    if(w%4==0 && w>=h*4)return 4;
    if(w%3==0 && w>=h*3)return 3;
    if(w%2==0 && w>h*2)return 2;
    return w<=h*2?1:0;
}
/* For TrueVision resources build a 32-bit Windows icon DIB. */
static HICON tga_icon(const unsigned char *p,unsigned size,unsigned w,unsigned h){
    if((p[16]!=24 && p[16]!=32)||p[1]||(p[2]!=2 && p[2]!=10))return NULL;
    unsigned bytes=p[16]/8,at=18u+p[0],n=w*h,done=0,total=40+4*n+((w+31)/32)*4*h;
    BITMAPINFOHEADER *dib=calloc(1,total);
    if(!dib)return NULL;
    dib->biSize=40;dib->biWidth=w;dib->biHeight=h*2;dib->biPlanes=1;dib->biBitCount=32;
    unsigned char *pixels=(unsigned char*)(dib+1);
    HICON icon=NULL;
    while(done<n){
        unsigned packet=0;
        if(p[2]==10){if(at>=size)goto end;packet=p[at++];}
        unsigned count=(packet&127)+1;
        if(count>n-done)goto end;
        for(unsigned k=0;k<count;k++,done++){
            if(at>size || size-at<bytes)goto end;
            unsigned x=done%w,y=done/w;
            if(p[17]&16)x=w-1-x;
            if(p[17]&32)y=h-1-y;
            unsigned char *dest=pixels+(y*w+x)*4;
            dest[0]=p[at];dest[1]=p[at+1];dest[2]=p[at+2];dest[3]=bytes==4?p[at+3]:255;
            if(!(packet&128)||k+1==count)at+=bytes;
        }
    }
    icon=CreateIconFromResourceEx((PBYTE)dib,total,TRUE,0x30000,w,h,LR_DEFAULTCOLOR);
end:
    free(dib);return icon;
}
static void die_begin(void){
    Resource r={0};
    if(!dice_load(&r))return;
    const unsigned char *p=r.bytes;
    unsigned w=0,h=0;
    int png=r.size>=33 && png_word(p)==0x89504e47 && png_word(p+4)==0x0d0a1a0a &&
        png_word(p+8)==13 && png_word(p+12)==0x49484452;
    if(png){w=png_word(p+16);h=png_word(p+20);}
    else if(r.size>=18){w=p[12]+256u*p[13];h=p[14]+256u*p[15];}
    die.frames=sprite_frames(w,h);
    if(die.frames){
        die.width=w/die.frames;die.height=h;
        die.image=png?CreateIconFromResourceEx(r.bytes,r.size,TRUE,0x30000,w,h,LR_DEFAULTCOLOR):
            tga_icon(p,r.size,w,h);
    }
    free(r.bytes);
}
static void die_end(void){
    if(die.image)DestroyIcon(die.image);
    memset(&die,0,sizeof(die));
}
static void die_button(const DRAWITEMSTRUCT *item){
    HDC dc=item->hDC;
    RECT rect=item->rcItem;
    int disabled=(item->itemState&ODS_DISABLED)!=0,pressed=(item->itemState&ODS_SELECTED)!=0;
    int hover=g_ui.hover==item->hwndItem;
    int cx=(rect.left+rect.right)/2,cy=(rect.top+rect.bottom)/2;
    FillRect(dc,&rect,g_ui.paper);
    int drawn=0;
    if(die.image){
        /* TS2 strips start with the disabled image, followed by idle,
         * highlighted and pressed. A single bitmap serves every state. */
        int frame=disabled?0:pressed?3:hover?2:1;
        if(frame>=die.frames)frame=die.frames>1?1:0;
        int w=ui_px(40),h=MulDiv(w,die.height,die.width);
        if(h>ui_px(32)){h=ui_px(32);w=MulDiv(h,die.width,die.height);}
        int x=cx-w/2,y=cy-h/2,save=SaveDC(dc);
        if(save){
            if(IntersectClipRect(dc,x,y,x+w,y+h)!=ERROR)
                drawn=DrawIconEx(dc,x-w*frame,y,die.image,w*die.frames,h,0,NULL,DI_NORMAL);
            RestoreDC(dc,save);
        }
    }
    if(!drawn){
        /* Own five-dot fallback when the local bitmap cannot be displayed. */
        int active=pressed || hover;
        COLORREF ink=disabled?UI_MUTED:active?UI_ACCENT:UI_INK;
        COLORREF edge=!disabled && (active || (item->itemState&ODS_FOCUS))?UI_ACCENT:UI_BORDER;
        COLORREF fill=disabled?UI_DISABLED:pressed?UI_PRESSED:hover?UI_HOVER:UI_BUTTON;
        rect.right--;rect.bottom--;
        ui_round(dc,rect,fill,edge,ui_px(1),ui_px(10));
        if(pressed){cx+=ui_px(1);cy+=ui_px(1);}
        int half=ui_px(11);
        RECT face={cx-half,cy-half,cx+half,cy+half};
        COLORREF face_color=g_ui.look==LOOK_CLASSIC?RGB(241,245,255):UI_PAPER;
        ui_round(dc,face,disabled?UI_DISABLED:face_color,ink,ui_px(1),ui_px(6));
        for(int i=0;i<5;i++){
            int x=cx+(i==4?0:i&1?ui_px(5):-ui_px(5));
            int y=cy+(i==4?0:i&2?ui_px(5):-ui_px(5));
            RECT dot={x-ui_px(2),y-ui_px(2),x+ui_px(2),y+ui_px(2)};
            ui_round(dc,dot,ink,ink,ui_px(1),ui_px(4));
        }
    }
    if(item->itemState&ODS_FOCUS){InflateRect(&rect,-ui_px(2),-ui_px(2));DrawFocusRect(dc,&rect);}
}
