/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: draws the power-on picture, app/boot_picture.h (app/boot.c plays it): a record in one brush stroke, as if
 * photocopied too many times. make boot-picture
 *   boot_image 2000 0    the finished picture on paper (1200: the stroke part way round; a second argument 1: on black)
 *                        as 240 x 240 bytes, 1 ink. With a third argument: the header. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "mo_font.h"
static uint8_t px[240][240];
static uint32_t h2(int a, int b){ uint32_t h=(uint32_t)a*374761393u+(uint32_t)b*668265263u; h=(h^h>>13)*1274126177u; return h^h>>16; }
static float rnd(int a,int b){ return (h2(a,b)&0xFFFF)/65535.0f; }
static float sm(float t){ return t*t*(3-2*t); }
static float clampf(float v,float a,float b){ return v<a?a:v>b?b:v; }
static float n1(float x,int s){ int i=(int)floorf(x); return rnd(i,s)+(rnd(i+1,s)-rnd(i,s))*sm(x-i); }
static float n2(float x,float y,int s){ int j=(int)floorf(y); float f=sm(y-j); return n1(x,s+j*57)*(1-f)+n1(x,s+(j+1)*57)*f; }
static void text2(int x,int y,const char*t,int sc,int v){ for(;*t;t++,x+=6*sc) for(int r=0;r<7;r++)for(int c=0;c<5;c++) if(MO_FONT[*t-32][r]>>(4-c)&1) for(int a=0;a<sc;a++)for(int b=0;b<sc;b++) px[y+r*sc+a][x+c*sc+b]=v; }

static uint8_t etch[240][240];
static void etchtext(const char*t,float mid,float R,float pitch){ int n=strlen(t); for(int i=0;i<n;i++)for(int r=0;r<7;r++)for(int c=0;c<5;c++) if(MO_FONT[t[i]-32][r]>>(4-c)&1){
  float a=mid*6.2831853f+((i-(n-1)/2.0f)*pitch+(c-2)+0.25f*(rnd(i,3)-0.5f)*(r-3))/R, q=R+3-r+1.2f*(rnd(i,8)-0.5f); int X=(int)(120+q*sinf(a)),Y=(int)(120-q*cosf(a)); etch[Y][X]=1; } }

/* copy MS DARK: the enso stroke made of grooves, photocopied too many times. 0 paper, 1 black */
#define START 0.555f
#define SPAN 0.955f
static float V[240][240],B[240][240];
static const int BY[4][4]={{0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}};
int main(int c,char**v){
  int ms=atoi(v[1]),dark=atoi(v[2]);
  float u=clampf((ms-200)/1150.0f,0,1),head=ms<200?-1:SPAN*1.05f*(0.30f*u+0.70f*(1-powf(1-u,1.7f)));
  float flood=ms>2100?(ms-2100)/260.0f:0;
  static uint8_t T[240][240]; text2(97,113,"REEL",2,1); memcpy(T,px,sizeof T);
  etchtext("RL-382 A",0.90f,51,6.6f); etchtext("ROUND AND ROUND",0.40f,51,6.4f);   /* (placeholders: Theo to choose) */
  for(int y=0;y<240;y++)for(int x=0;x<240;x++){
    float dx=x+.5f-120,dy=y+.5f-120,r=hypotf(dx,dy),th=atan2f(dx,-dy)/6.2831853f; if(th<0)th+=1;
    float s=th-START; if(s<0)s+=1; float d=0;                                   /* d: toner, 0..1 */
    float ro=111.5f-4.5f*powf(s,1.5f)+2.0f*(n1(s*9,11)-.5f), ri=44+16*powf(clampf((s-.6f)/.4f,0,1),1.6f)+6*(1-sm(clampf(s/0.04f,0,1)))+2*(n1(s*7,21)-.5f);
    int b=(int)(r+(111.5f-ro)*0.8f); float wet=rnd(b,5)*.55f+rnd(b/3,6)*.45f;
    float end=SPAN-0.13f*rnd(b/2,41)-0.05f*rnd(b,42), st=0.012f*rnd(b/3,51)+0.004f*rnd(b,52);
    float over=clampf((s-(0.30f+0.78f*wet))/0.30f,0,1);                          /* this bristle running dry */
    float sp=(r+th*4.6f)/4.6f; int lane=(int)floorf(sp); float in=(sp-lane)*4.6f;  /* the spiral groove, 4.6 px a turn */
    int band=r>59&&r<108, dot=((int)(th*6.2831853f*(lane*4.6f)/1.0f))%3;
    if(r>=ri&&r<=ro&&s>=st&&s<=end&&s<=head-0.012f*rnd(b/2,61)){
      if(!dark){
        d=1; float g=n2(s*70,b*.9f,31);
        if(over>0) d=g<over*1.05f?0.12f*(1-over):1-0.35f*over;
        if(s>.05f&&rnd(b,9)>.82f&&n1(s*14,100+b)>.5f-.25f*s) d=0.05f;             /* bristle hairlines */
        if(band&&in<1&&dot!=0) d=0;                                             /* the dotted groove, as the first mock */
        if(etch[y][x]) d=0;
      } else {                                                                  /* in light on black: grooves, and the brush as scuffs */
        d=0; if(band&&in<1&&dot!=0) d=1-0.55f*over;
        float g=n2(s*26,b*.45f,31), need=0.40f+0.40f*s+0.20f*(1-wet); if(s<0.10f) need-=0.30f*(1-s/0.10f);
        if(r>57&&g>need) d=1;
        if(etch[y][x]) d=1;
      } }
    V[y][x]=d; }
  /* the copier: soft focus, uneven exposure, halftone, dropped toner; what is faint breaks into the dither */
  for(int y=0;y<240;y++)for(int x=0;x<240;x++){ float a=0,w=0; for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){ int X=x+i,Y=y+j; if(X<0||Y<0||X>239||Y>239)continue; float k=(i||j)?((i&&j)?.04f:.09f):1; a+=k*V[Y][X]; w+=k; } B[y][x]=a/w; }
  for(int y=0;y<240;y++)for(int x=0;x<240;x++){
    float dx=x+.5f-120,dy=y+.5f-120,r=hypotf(dx,dy),th=atan2f(dx,-dy)/6.2831853f; if(th<0)th+=1;
    float blot=.6f*n2(x/27.0f,y/27.0f,71)+.4f*n2(x/8.0f,y/8.0f,171), g=rnd(x,y*3+1), by=(BY[y&3][x&3]+.5f)/16;
    float streak=n1(x/2.3f,901)*0.5f+n1(x/17.0f,902)*0.5f;                       /* the drum's vertical bands */
    float d=B[y][x], ex=(blot-.5f)*(dark?1.0f:1.5f)+(streak-.5f)*.35f;
    float th0=.5f+(by-.5f)*.75f+(g-.5f)*.45f; int ink;
    if(!dark){ float q=d>.02f?d*(.98f-clampf(ex,0,1)*1.15f):0; ink=q>th0*.93f; 
      if(d<.02f){ ink=g>0.9985f||(blot>.68f&&g>.965f)||(streak>.80f&&g>.97f); } }
    else { ink=d*(1.12f-clampf(ex,0,1)*1.1f)>th0*.95f; if(d<.02f) ink=g>0.9988f||(blot>.70f&&g>.975f)||(streak>.82f&&g>.985f); }
    if(r<=40.5f){ float lab=clampf((ms-1420)/130.0f,0,1); int on=lab>0&&g<=lab*1.01f;
      float p=.5f*n2(x/4.0f,y/2.5f,801)+.3f*g+.2f*by; int t=T[y][x]&&p<.84f, sh=(r>33&&blot+.35f*(1-by)>0.90f)||(r<=33&&blot>.62f&&g>.93f)||g>.988f;
      if(!dark) ink=on?(t||r<=3||(!T[y][x]&&sh)):0;
      else ink=on?!(t||r<=3||(!T[y][x]&&sh)):0; }
    if(flood>0&&!dark&&r>40.5f){ float f=r-110-flood*68+14*(n2(th*40,0,71)-.5f); if(r>104?(f<0||(f<9&&g<.4f)):g<flood*.8f) ink=1; }
    px[y][x]=dark?!ink:ink; }
  if(c>3){ printf("/* made by tools/boot_image.c (make boot-picture): 240 x 240, a bit a pixel, the left one the lowest, 1 ink */\nstatic const uint8_t BOOT_PICTURE[240 * 30] = {");
    for(int i=0;i<7200;i++){ int b=0; for(int k=0;k<8;k++) b|=px[i/30][(i%30)*8+k]<<k; printf("%s%d,",i%30?"":"\n    ",b); }
    printf("\n};\n"); return 0; }
  fwrite(px,1,sizeof px,stdout); return 0; }
