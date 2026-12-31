/* Miyoo Mini and Mini Plus: straight to the screen's memory, straight from the buttons. No libraries.
   The panel hangs upside down in the case, so the picture is turned by 180 degrees; DX_TURN=0 leaves it. */
#include "ui.h"
#include <fcntl.h>
#include <linux/fb.h>
#include <linux/input.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
static int fb=-1,in=-1,kept=-1,down;static uint8_t*mem;static size_t len;static struct fb_var_screeninfo v;static struct fb_fix_screeninfo fx;
static bool turn=true;static volatile sig_atomic_t stop;static void on_stop(int s){(void)s;stop=1;}
bool pf_init(void){
	const char*t=getenv("DX_TURN");if(t&&*t=='0')turn=false;
	fb=open("/dev/fb0",O_RDWR);if(fb<0||ioctl(fb,FBIOGET_FSCREENINFO,&fx)||ioctl(fb,FBIOGET_VSCREENINFO,&v))return false;
	if(v.bits_per_pixel!=32||v.xres<SW||v.yres<SH)return false;
	v.yoffset=0;ioctl(fb,FBIOPUT_VSCREENINFO,&v);len=fx.smem_len;mem=mmap(0,len,PROT_READ|PROT_WRITE,MAP_SHARED,fb,0);if(mem==MAP_FAILED)return false;
	in=open("/dev/input/event0",O_RDONLY|O_NONBLOCK);if(in<0)return false;
	memset(mem,0,len);signal(SIGTERM,on_stop);signal(SIGINT,on_stop);return true;
}
void pf_show(const uint32_t*p){
	static uint32_t old[SW*SH];static struct timespec nx;static int age;
	if(!age--||memcmp(old,p,sizeof old)){   /* a still picture costs no battery */
		age=30;memcpy(old,p,sizeof old);int z=(int)(v.xres/SW<v.yres/SH?v.xres/SW:v.yres/SH),ox=((int)v.xres-SW*z)/2,oy=((int)v.yres-SH*z)/2;static uint32_t ln[4096];if(SW*z>4096)return;
		for(int y=0;y<SH;y++){
			const uint32_t*s=p+(turn?SH-1-y:y)*SW;int n=0;for(int x=0;x<SW;x++){uint32_t c=s[turn?SW-1-x:x];c=(c>>16&255)<<v.red.offset|(c>>8&255)<<v.green.offset|(c&255)<<v.blue.offset;if(v.transp.length)c|=255u<<v.transp.offset;else c|=~(255u<<v.red.offset|255u<<v.green.offset|255u<<v.blue.offset);for(int k=0;k<z;k++)ln[n++]=c;}
			for(int k=0;k<z;k++){size_t at=(size_t)(oy+y*z+k)*fx.line_length+(size_t)ox*4;if(at+(size_t)n*4<=len)memcpy(mem+at,ln,(size_t)n*4);}}
	}
	struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);if(t.tv_sec>nx.tv_sec||(t.tv_sec==nx.tv_sec&&t.tv_nsec>nx.tv_nsec))nx=t;
	else clock_nanosleep(CLOCK_MONOTONIC,TIMER_ABSTIME,&nx,0);
	nx.tv_nsec+=33333333;if(nx.tv_nsec>=1000000000){nx.tv_nsec-=1000000000;nx.tv_sec++;}
}
int pf_keys(void){
	static const struct{uint16_t c;uint16_t b;}m[]={{KEY_UP,B_UP},{KEY_DOWN,B_DOWN},{KEY_LEFT,B_LEFT},{KEY_RIGHT,B_RIGHT},{KEY_SPACE,B_A},{KEY_LEFTCTRL,B_B},{KEY_LEFTSHIFT,B_X},{KEY_LEFTALT,B_Y},{KEY_E,B_L},{KEY_T,B_R},{KEY_TAB,B_L},{KEY_BACKSPACE,B_R},{KEY_RIGHTCTRL,B_SEL},{KEY_ENTER,B_START},{KEY_ESC,B_START}};
	struct input_event e;int hit=0;kept=0;
	while(read(in,&e,sizeof e)==(ssize_t)sizeof e)if(e.type==EV_KEY)for(unsigned i=0;i<sizeof m/sizeof*m;i++)if(m[i].c==e.code){if(e.value){down|=m[i].b;hit|=m[i].b;}else down&=~m[i].b;}
	kept=down|hit;return stop?B_QUIT:kept;         /* a tap shorter than a frame still counts */
}
void pf_done(void){if(mem&&mem!=MAP_FAILED)memset(mem,0,len);}
