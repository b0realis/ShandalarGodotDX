/* No screen: DX_KEYS="A,A,-20,!name,DOWN" presses buttons, waits, takes pictures; DX_MONKEY=n presses n at random. */
#include "ui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char*K;static const uint32_t*P;static int wait_,now,monkey,up;static uint32_t r=1;
bool pf_init(void){K=getenv("DX_KEYS");const char*m=getenv("DX_MONKEY");monkey=m?atoi(m):0;m=getenv("DX_MSEED");r=m?(uint32_t)atoi(m)*7919u+1:1;return true;}
static void shot(const char*n){char b[300];const char*d=getenv("DX_SHOTS");snprintf(b,300,"%s/%s.ppm",d?d:".",n);FILE*f=fopen(b,"wb");if(!f)return;fprintf(f,"P6 %d %d 255\n",SW,SH);for(int i=0;i<SW*SH;i++){fputc(P[i]>>16&255,f);fputc(P[i]>>8&255,f);fputc(P[i]&255,f);}fclose(f);}
void pf_show(const uint32_t*p){
	P=p;
	if(monkey){static int cn,ev=-1;if(ev<0){const char*e=getenv("DX_EVERY");ev=e?atoi(e):0;}if(ev&&++cn%ev==0){char b[40];snprintf(b,40,"m%03d",cn/ev);shot(b);}
		if(--monkey<=0){printf("monkey done: life %d turn %d\n",G.life[0],G.turnno);exit(0);}r^=r<<13;r^=r>>17;r^=r<<5;static const int w[]={B_A,B_A,B_A,B_A,B_Y,B_Y,B_UP,B_DOWN,B_LEFT,B_RIGHT,B_UP,B_DOWN,B_X,B_B,B_L,B_R,B_SEL,B_START};now=(up^=1)?w[r>>8&15?(r>>12)%16:(r>>12)%18]:0;return;}
	if(up){up=0;now=0;return;}
	if(wait_>0){wait_--;return;}
	now=0;if(!K||!*K)exit(0);
	char t[64]={0};int n=0;while(*K&&*K!=','&&n<63)t[n++]=*K++;if(*K)K++;
	if(*t=='-'){wait_=atoi(t+1);return;}
	if(*t=='!'){shot(t+1);return;}
	if(*t=='+'){static const char*d[]={"UP","DOWN","LEFT","RIGHT"};char*c=strchr(t,'*');wait_=c?atoi(c+1):10;if(c)*c=0;for(int i=0;i<4;i++)if(!strcmp(t+1,d[i]))now=1<<i;return;}
	static const char*nm[]={"UP","DOWN","LEFT","RIGHT","A","B","X","Y","L","R","SEL","START"};for(int i=0;i<12;i++)if(!strcmp(t,nm[i])){now=1<<i;up=1;}
}
int pf_keys(void){return now;} void pf_done(void){}
