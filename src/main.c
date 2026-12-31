/* The title: Shandalar, Duel, Deck Builder, Exit. */
#include "ui.h"
#include "gen_cards.h"
#include "title.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
/* the picture of tools/title.py; the fire streams, the DX catches the light, a few stars and sparks move */
static void title(int at,int fr){
	static uint8_t pic[SW*SH];static bool ready;
	if(!ready){int o=0;for(size_t i=0;i+1<sizeof TPIC;i+=2)for(int n=TPIC[i];n--&&o<SW*SH;)pic[o++]=TPIC[i+1];ready=true;}
	int gl=fr*5%700-40;
	for(int y=0;y<SH;y++)for(int x=0;x<SW;x++){
		int v=pic[y*SW+x];uint32_t c=TPAL[v];
		if(v>=TFIRE){static const int8_t w[8]={0,1,1,0,-1,-2,-1,0};int k=(x*2+((y*7)&15)-fr*7)>>3;v+=w[k&7]+w[(k+y/3+fr/3)>>1&7]/2;c=TPAL[v<TFIRE?TFIRE:v>=TFIRE+NFIRE?TFIRE+NFIRE-1:v];}
		else if(x>210&&y>44&&y<92&&v>=TSTEEL&&v<TEMBER+5&&x-210+(y-44)/2>gl&&x-210+(y-44)/2<gl+9)c=0xffffff;
		scr[y*SW+x]=c;
	}
	for(int k=0;k<46;k++){int x=(k*97+31)%SW,y=44+(k*53)%112;if(pic[y*SW+x]<TSKY-2&&(fr/12+k)%9)scr[y*SW+x]=k%4?0x8078b0:0xf0f0ff;}
	for(int k=0;k<9;k++){int t=(fr+k*17)%70,x=172+k*17+t/2,y=112-t*(2+k%3)/3+(k*29)%23;if(x<SW&&y>42&&pic[y*SW+x]<TSKY)scr[y*SW+x]=t<40?0xffb040:0xb03818;}
	static const char*it[]={"Shandalar","Duel","Deck Builder","Exit"};
	rect(180,138,128,84,C_BG);frame(180,138,128,84,C_LINE);frame(182,140,124,80,0x3c3240);for(int k=0;k<4;k++)rect(k&1?306:180,k&2?220:138,2,2,C_GOLD);for(int k=0;k<4;k++){if(k==at){rect(186,145+k*18,116,16,0x6c2420);textb(190,146+k*18,">",C_GOLD);}textb(203,146+k*18,it[k],k==at?0xffffff:C_INK);}
	keys("A Choose");
}
static const char*DN[]={"Deck 1","Deck 2","Deck 3"},*DFN[]={"deck1.txt","deck2.txt","deck3.txt"};
static void everything(Pile*p){memset(p,0,sizeof*p);for(int i=0;i<ND;i++)if(!(D[i].kw&K_TOKEN))p->n[i]=D[i].kw&K_BASIC?60:4;}
static void own_deck(int k,Pile*p){if(!pile_load(p,DFN[k])||!pile_size(p)){static const int c[]={1<<3|1<<4,1<<0|1<<1,1<<2|1<<3};int d[80];memset(p,0,sizeof*p);rseed((uint32_t)k+77);int n=deck_make(c[k],40,2,d);for(int i=0;i<n;i++)p->n[d[i]]++;rseed((uint32_t)time(0));}}
static void build(void){for(int at=0;;){at=menu("Which deck?",DN,3,at);if(at<0)return;Pile p,all;own_deck(at,&p);everything(&all);deck_builder(&p,&all,DN[at]);if(!pile_save(&p,DFN[at]))say("Not saved","The game's folder can't be written to.");}}
static void single(void){
	static const char*mine[]={"Deck 1","Deck 2","Deck 3","A surprise"},*cn[]={"White","Blue","Black","Red","Green","A surprise"},*lv[]={"Easy","Normal","Hard"};static const char*foe[]={"White Mage","Blue Mage","Black Mage","Red Mage","Green Mage"};
	int a=menu("Your deck",mine,4,0);if(a<0)return;int c=menu("Against",cn,6,5);if(c<0)return;int l=menu("How hard?",lv,3,1);if(l<0)return;
	static int d[400],o[80];int n;if(a<3){Pile p;own_deck(a,&p);n=pile_list(&p,d);if(n<40){say("Duel","That deck needs at least 40 cards.");return;}}else n=deck_make(1<<rn(5)|1<<rn(5),40,2,d);
	if(c==5)c=rn(5);
	int m=deck_make(1<<c|1<<(c+1+rn(4))%5,40,1+l,o);foe_color=c;duel_screen(d,n,o,m,20,20,foe[c],l);foe_color=-1;
}
int main(int argc,char**argv){
	if(argc>1&&!strcmp(argv[1],"--version")){puts("ShandalarGodotDX " VERSION);return 0;}
	const char*h=getenv("DX_HOME");if(h)snprintf(home,sizeof home,"%s",h);
	cards_load(CARDS);char p[600];snprintf(p,600,"%s/art.bin",home);FILE*f=fopen(p,"rb");if(f)fclose(f);else{snprintf(p,500,"%s",argv[0]);char*s=strrchr(p,'/');if(s)strcpy(s+1,"art.bin");else strcpy(p,"art.bin");}
	art_load(p);if(!pf_init())return 1;
	const char*sd=getenv("DX_SEED");rseed(sd?(uint32_t)atoi(sd):(uint32_t)time(0)*2654435761u);int at=0,fr=0;
	if(getenv("DX_DUELS"))for(;;){static int d[80],o[80];int n=deck_make(rn(31)+1,40,rn(4),d),m=deck_make(rn(31)+1,40,rn(4),o);duel_screen(d,n,o,m,20,20,"Test Mage",rn(3));puts("duel over");}   /* tests */
	for(;;){title(at,fr++);int k=key();if(k&B_UP)at=(at+3)%4;if(k&B_DOWN)at=(at+1)%4;if(k&B_A){if(at==3){if(getenv("DX_MONKEY"))continue;break;}if(at==0)world_menu();if(at==1)single();if(at==2)build();}}
	pf_done();return 0;
}
