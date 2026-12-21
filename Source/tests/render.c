/* Offscreen UI proof. Uses the mod's actual drawing layout and embedded face.
 * Compile on Linux against libcairo.so.2 and libfreetype.so.6. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <locale.h>
#include <string.h>
#include <math.h>
#include "ui_font_data.h"
typedef struct {double x,y,w,h,dx,dy;} Extent;
extern int FT_Init_FreeType(void **);
extern int FT_New_Memory_Face(void*,const unsigned char*,long,long,void**);
extern void *cairo_ft_font_face_create_for_ft_face(void*,int);
extern void cairo_set_font_face(void*,void*);
extern void cairo_set_font_size(void*,double);
extern void cairo_text_extents(void*,const char*,Extent*);
extern void *cairo_image_surface_create(int,int,int);
extern void *cairo_create(void*);
extern void cairo_scale(void*,double,double);
extern void cairo_move_to(void*,double,double);
extern void cairo_line_to(void*,double,double);
extern void cairo_set_line_width(void*,double);
extern void cairo_new_sub_path(void*);
extern void cairo_arc(void*,double,double,double,double,double);
extern void cairo_close_path(void*);
extern void cairo_set_source_rgb(void*,double,double,double);
extern void cairo_set_source_surface(void*,void*,double,double);
extern void cairo_paint(void*);
extern void cairo_fill_preserve(void*);
extern void cairo_stroke(void*);
extern void cairo_show_text(void*,const char*);
extern int cairo_surface_write_to_png(void*,const char*);
/* Offscreen replay of compiled Windows paint calls captured by test_asi.py. */
extern void cairo_save(void*),cairo_restore(void*),cairo_clip(void*);
extern void cairo_translate(void*,double,double);
extern void *cairo_image_surface_create_from_png(const char*);
extern int cairo_image_surface_get_width(void*),cairo_image_surface_get_height(void*);
/* Optional illustration only. The CAS11 gallery image at 1183 x 665 is
 * an external reference. The ASI never reads or ships this screenshot. */
static int draw_reference(void *c,int x,int y,int w,int h){
    static void *screen;
    if(!screen){
        const char *path=getenv("CAS_REFERENCE");
        if(!path)return 0;
        screen=cairo_image_surface_create_from_png(path);
        if(cairo_image_surface_get_width(screen)!=1183 ||
           cairo_image_surface_get_height(screen)!=665)return 0;
    }
    cairo_save(c);
    cairo_translate(c,x,y);
    cairo_scale(c,w/25.,h/16.);
    /* Clip to the pair of dice beside the household name in the reference. */
    static const double edge[][2]={
        {.5,6.1},{6.6,.7},{8.9,.7},{10.4,1.9},{11.6,1.5},
        {21.6,1.5},{23.4,2.1},{24.4,3.8},{24.4,12.1},
        {23.5,13.7},{21.7,14.4},{11.4,14.4},{10,13.8},
        {8.4,15.4},{6.6,15.3},{.5,9.3}};
    cairo_move_to(c,edge[0][0],edge[0][1]);
    for(unsigned i=1;i<sizeof(edge)/sizeof(edge[0]);i++)cairo_line_to(c,edge[i][0],edge[i][1]);
    cairo_close_path(c);cairo_clip(c);
    cairo_set_source_surface(c,screen,-127.5,-636.5);
    cairo_paint(c);cairo_restore(c);
    return 1;
}
static void color(void *c,unsigned v){
    cairo_set_source_rgb(c,(v&255)/255.,((v>>8)&255)/255.,((v>>16)&255)/255.);
}
int main(int argc,char **argv){
 if(argc!=2)return 1;
 setlocale(LC_ALL,"C.UTF-8");
 void *lib,*ft; if(FT_Init_FreeType(&lib)||FT_New_Memory_Face(lib,genesis_ui_font,sizeof(genesis_ui_font),0,&ft))return 2;
 void *font=cairo_ft_font_face_create_for_ft_face(ft,0);
 int w,h;
 if(scanf("%d %d",&w,&h)!=2)return 1;
 void *sheet=cairo_image_surface_create(0,w*2,h*2);
 void *c=cairo_create(sheet);
 cairo_scale(c,2,2);
 cairo_set_font_face(c,font);
 int x,y,X,Y;char op[20];
 while(scanf("%19s %d %d %d %d",op,&x,&y,&X,&Y)==5){
  int diameter,weight,sz,flags;unsigned fill,edge;
  if(!strcmp(op,"round")){
   if(scanf("%d %u %u %d",&diameter,&fill,&edge,&weight)!=4)return 2;
   double r=diameter*.5,p=M_PI/2;
   cairo_new_sub_path(c);
   cairo_arc(c,X-r,y+r,r,-p,0);cairo_arc(c,X-r,Y-r,r,0,p);
   cairo_arc(c,x+r,Y-r,r,p,2*p);cairo_arc(c,x+r,y+r,r,2*p,3*p);
   cairo_close_path(c);color(c,fill);cairo_fill_preserve(c);
   color(c,edge);cairo_set_line_width(c,weight);cairo_stroke(c);
  }else if(!strcmp(op,"dice")){
   int frame;
   if(scanf("%d",&frame)!=1 || frame!=1 || !draw_reference(c,x,y,X-x,Y-y))return 7;
  }else if(!strcmp(op,"line")){
   if(scanf("%u %d",&edge,&weight)!=2)return 3;
   color(c,edge);cairo_set_line_width(c,weight);cairo_move_to(c,x,y);cairo_line_to(c,X,Y);cairo_stroke(c);
  }else if(!strcmp(op,"text")){
   char text[400];
   if(scanf("%u %d %d %399[^\n]",&fill,&sz,&flags,text)!=4)return 4;
   cairo_set_font_size(c,sz);Extent e;
   cairo_text_extents(c,text,&e);
   if(e.dx>X-x+1 || e.h>Y-y+1){fprintf(stderr,"Overflow %s\n",text);return 5;}
   double a=(flags&1)?(x+X-e.dx)/2:x,b=(y+Y)*.5+sz*.34;
   color(c,fill);cairo_move_to(c,a,b);cairo_show_text(c,text);
  }else if(!strcmp(op,"focus")){
   color(c,0x710605);cairo_set_line_width(c,.8);
   for(int a=x;a<X;a+=2){cairo_move_to(c,a,y);cairo_line_to(c,a+1,y);cairo_move_to(c,a,Y);cairo_line_to(c,a+1,Y);}
   for(int a=y;a<Y;a+=2){cairo_move_to(c,x,a);cairo_line_to(c,x,a+1);cairo_move_to(c,X,a);cairo_line_to(c,X,a+1);}
   cairo_stroke(c);
  }else return 6;
 }
 int status=cairo_surface_write_to_png(sheet,argv[1]);
 return status;
}
