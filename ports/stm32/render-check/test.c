#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <stdio.h>
typedef struct {float x,y,w,h;} SDL_FRect;
typedef struct {float x,y;} SDL_FPoint;
typedef struct {uint8_t r,g,b,a;int blend;} SDL_Renderer;
typedef struct {int w,h;const uint16_t*rle;uint16_t*pixels;uint8_t r,g,b,a;} SDL_Texture;
static uint16_t framebuffer[320*240],reference[320*240];
static const uint16_t *DA_Unpack(const uint16_t*p){return p;}
static void pixel(int x,int y,uint8_t r,uint8_t g,uint8_t b,uint8_t a){if((unsigned)x>=320||(unsigned)y>=240)return;uint16_t*d=&framebuffer[y*320+x];if(a==255){*d=((r>>3)<<11)|((g>>2)<<5)|(b>>3);return;}if(a==0)return;if(a<255){r=(r*a+((*d>>11)*255/31)*(255-a))/255;g=(g*a+(((*d>>5)&63)*255/63)*(255-a))/255;b=(b*a+((*d&31)*255/31)*(255-a))/255;}*d=((r>>3)<<11)|((g>>2)<<5)|(b>>3);}
void OLD_RenderFillRect(SDL_Renderer*r,const SDL_FRect*q){int x0=fmaxf(0,floorf(q->x)),y0=fmaxf(0,floorf(q->y)),x1=fminf(320,ceilf(q->x+q->w)),y1=fminf(240,ceilf(q->y+q->h));if(!r->blend||r->a==255){uint16_t c=((r->r>>3)<<11)|((r->g>>2)<<5)|(r->b>>3);for(int y=y0;y<y1;y++){uint16_t*p=framebuffer+y*320;for(int x=x0;x<x1;x++)p[x]=c;}return;}for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++)pixel(x,y,r->r,r->g,r->b,r->a);}
void SDL_RenderFillRect(SDL_Renderer*r,const SDL_FRect*q){/* Clip before integer conversion; ceil only the positive end coordinates. */
if(q->w<=0||q->h<=0||q->x>=320||q->y>=240||q->x+q->w<=0||q->y+q->h<=0)return;
int x0=q->x>0?(int)q->x:0,y0=q->y>0?(int)q->y:0;
float right=q->x+q->w,bottom=q->y+q->h;
int x1=right>=320?320:(int)right+(right>(int)right),y1=bottom>=240?240:(int)bottom+(bottom>(int)bottom);
if(!r->blend||r->a==255){uint16_t c=((r->r>>3)<<11)|((r->g>>2)<<5)|(r->b>>3);for(int y=y0;y<y1;y++){uint16_t*p=framebuffer+y*320;for(int x=x0;x<x1;x++)p[x]=c;}return;}for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++)pixel(x,y,r->r,r->g,r->b,r->a);}
void OLD_RenderTextureRotated(SDL_Renderer*r,SDL_Texture*t,const SDL_FRect*source,const SDL_FRect*d,double degrees,const SDL_FPoint*pivot,int flip){
 if(!t||d->w<=0||d->h<=0)return;
 SDL_FRect s=source?*source:(SDL_FRect){0,0,t->w,t->h};
 /* Story backgrounds use full-size, untranslated-in-X RLE textures. Stream
    their runs directly to the framebuffer, avoiding a second full frame. */
 if(t->rle&&degrees==0&&!source&&d->w==t->w&&d->h==t->h){
  const uint16_t *run=t->rle+4;uint32_t index=0,total=t->w*t->h;
  while(index<total){unsigned count=*run++;uint16_t col=*run++;if(!count||count>total-index)break;
   uint8_t cr=((col>>11)*255/31)*t->r/255,cg=(((col>>5)&63)*255/63)*t->g/255,cb=((col&31)*255/31)*t->b/255;
   while(count--){pixel((int)d->x+index%t->w,(int)d->y+index/t->w,cr,cg,cb,t->a);index++;}
  }return;
 }
 const uint16_t*p=t->rle?DA_Unpack(t->rle):t->pixels;float a=degrees*0.01745329252f,c=cosf(a),sn=sinf(a),cx=pivot?pivot->x:d->w/2,cy=pivot?pivot->y:d->h/2;
 float radius=hypotf(d->w,d->h);int x0=fmaxf(0,floorf(d->x+cx-radius)),x1=fminf(320,ceilf(d->x+cx+radius)),y0=fmaxf(0,floorf(d->y+cy-radius)),y1=fminf(240,ceilf(d->y+cy+radius));
 if(degrees==0){x0=fmaxf(0,floorf(d->x));x1=fminf(320,ceilf(d->x+d->w));y0=fmaxf(0,floorf(d->y));y1=fminf(240,ceilf(d->y+d->h));}
 for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++){float dx=x+0.5f-d->x-cx,dy=y+0.5f-d->y-cy,u=dx*c+dy*sn+cx,v=-dx*sn+dy*c+cy;if(u<0||v<0||u>=d->w||v>=d->h)continue;int tx=s.x+u*s.w/d->w,ty=s.y+v*s.h/d->h;if((unsigned)tx>=(unsigned)t->w||(unsigned)ty>=(unsigned)t->h)continue;uint16_t col=p[ty*t->w+tx];if(!t->rle&&col==0x07e0)continue;pixel(x,y,((col>>11)*255/31)*t->r/255,(((col>>5)&63)*255/63)*t->g/255,((col&31)*255/31)*t->b/255,t->a);}
}
void SDL_RenderTextureRotated(SDL_Renderer*r,SDL_Texture*t,const SDL_FRect*source,const SDL_FRect*d,double degrees,const SDL_FPoint*pivot,int flip){
 if(!t||d->w<=0||d->h<=0)return;
 SDL_FRect s=source?*source:(SDL_FRect){0,0,t->w,t->h};
 /* Fast path for opaque, unscaled atlas tiles. Preserve green color key. */
 if(!t->rle && t->pixels && degrees==0 && t->a==255 &&
    t->r==255 && t->g==255 && t->b==255 && s.w==d->w && s.h==d->h &&
    d->x>=-320 && d->x<=320 && d->y>=-240 && d->y<=240 &&
    s.x>=0 && s.y>=0 && s.x+s.w<=t->w && s.y+s.h<=t->h &&
    d->x==(int)d->x && d->y==(int)d->y && s.x==(int)s.x && s.y==(int)s.y &&
    d->w==(int)d->w && d->h==(int)d->h){
  int dx=(int)d->x,dy=(int)d->y,w=(int)d->w,h=(int)d->h;
  int left=dx<0?-dx:0,top=dy<0?-dy:0;
  if(dx+w>320)w=320-dx;if(dy+h>240)h=240-dy;
  for(int y=top;y<h;y++){
   const uint16_t *src=t->pixels+((int)s.y+y)*t->w+(int)s.x;
   for(int x=left;x<w;x++){uint16_t col=src[x];if(col!=0x07e0)framebuffer[(dy+y)*320+dx+x]=col;}
  }
  return;
 }
 /* Story backgrounds use full-size, untranslated-in-X RLE textures. Stream
    their runs directly to the framebuffer, avoiding a second full frame. */
 if(t->rle&&degrees==0&&!source&&d->w==t->w&&d->h==t->h){
  const uint16_t *run=t->rle+4;uint32_t index=0,total=t->w*t->h;
  while(index<total){unsigned count=*run++;uint16_t col=*run++;if(!count||count>total-index)break;
   uint8_t cr=((col>>11)*255/31)*t->r/255,cg=(((col>>5)&63)*255/63)*t->g/255,cb=((col&31)*255/31)*t->b/255;
   while(count--){pixel((int)d->x+index%t->w,(int)d->y+index/t->w,cr,cg,cb,t->a);index++;}
  }return;
 }
 const uint16_t*p=t->rle?DA_Unpack(t->rle):t->pixels;float a=degrees*0.01745329252f,c=cosf(a),sn=sinf(a),cx=pivot?pivot->x:d->w/2,cy=pivot?pivot->y:d->h/2;
 float radius=hypotf(d->w,d->h);int x0=fmaxf(0,floorf(d->x+cx-radius)),x1=fminf(320,ceilf(d->x+cx+radius)),y0=fmaxf(0,floorf(d->y+cy-radius)),y1=fminf(240,ceilf(d->y+cy+radius));
 if(degrees==0){x0=fmaxf(0,floorf(d->x));x1=fminf(320,ceilf(d->x+d->w));y0=fmaxf(0,floorf(d->y));y1=fminf(240,ceilf(d->y+d->h));}
 for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++){float dx=x+0.5f-d->x-cx,dy=y+0.5f-d->y-cy,u=dx*c+dy*sn+cx,v=-dx*sn+dy*c+cy;if(u<0||v<0||u>=d->w||v>=d->h)continue;int tx=s.x+u*s.w/d->w,ty=s.y+v*s.h/d->h;if((unsigned)tx>=(unsigned)t->w||(unsigned)ty>=(unsigned)t->h)continue;uint16_t col=p[ty*t->w+tx];if(!t->rle&&col==0x07e0)continue;pixel(x,y,((col>>11)*255/31)*t->r/255,(((col>>5)&63)*255/63)*t->g/255,((col&31)*255/31)*t->b/255,t->a);}
}

int main(void){
 static uint16_t atlas[64*32];for(int i=0;i<64*32;i++)atlas[i]=i%7?rand():0x07e0;
 SDL_Texture t={64,32,0,atlas,255,255,255,255};SDL_Renderer r={120,75,230,255,0};
 for(int i=0;i<2000;i++){
  SDL_FRect src={rand()%49,rand()%17,16,16};
  SDL_FRect d={(rand()%360)-20,(rand()%280)-20,16,16};
  if(i%4==0)d.x+=0.25f;if(i%5==0)d.w=23;
  t.a=i%3?255:120;t.r=i%7?255:180;
  memset(framebuffer,0x42,sizeof framebuffer);
  OLD_RenderTextureRotated(&r,&t,&src,&d,0,0,0);memcpy(reference,framebuffer,sizeof framebuffer);
  memset(framebuffer,0x42,sizeof framebuffer);
  SDL_RenderTextureRotated(&r,&t,&src,&d,0,0,0);assert(!memcmp(reference,framebuffer,sizeof framebuffer));
  d.x+=0.3f;d.y+=0.7f;d.w=1+(rand()%40);d.h=1+(rand()%30);r.blend=i%2;r.a=i%3?255:125;
  memset(framebuffer,0x42,sizeof framebuffer);OLD_RenderFillRect(&r,&d);memcpy(reference,framebuffer,sizeof framebuffer);
  memset(framebuffer,0x42,sizeof framebuffer);SDL_RenderFillRect(&r,&d);assert(!memcmp(reference,framebuffer,sizeof framebuffer));
 }
 puts("PASS: 2000 texture and 2000 rectangle comparisons match pixel-for-pixel.");
}
