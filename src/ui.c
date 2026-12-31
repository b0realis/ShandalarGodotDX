#include "ui.h"
#include "gen.h"
#include "look.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
uint32_t scr[SW*SH];bool opt_big;char home[256]=".";
const uint32_t COLR[7]={0xd8d0b4,0x3c68b0,0x5c5464,0xb44830,0x3c8444,0x94846c,0x7c6444};
void rect(int x,int y,int w,int h,uint32_t c){if(x<0){w+=x;x=0;}if(y<0){h+=y;y=0;}if(x+w>SW)w=SW-x;if(y+h>SH)h=SH-y;for(int j=0;j<h;j++)for(int i=0;i<w;i++)scr[(y+j)*SW+x+i]=c;}
void frame(int x,int y,int w,int h,uint32_t c){rect(x,y,w,1,c);rect(x,y+h-1,w,1,c);rect(x,y,1,h,c);rect(x+w-1,y,1,h,c);}
void panel(int x,int y,int w,int h){stone(x,y,w,h,0x1c1a26,0);frame(x,y,w,h,C_LINE);frame(x+2,y+2,w-4,h-4,0x3c3240);rect(x,y,2,2,C_GOLD);rect(x+w-2,y,2,2,C_GOLD);rect(x,y+h-2,2,2,C_GOLD);rect(x+w-2,y+h-2,2,2,C_GOLD);}
/* ------------------------------------------------------------ stone, as on the tables of 1997 */
const uint32_t MATC[5]={0x5c5648,0x2c4460,0x403c48,0x5c3428,0x304a30};
uint32_t lum(uint32_t c,int l){int r=(int)(c>>16&255)*l/100,g=(int)(c>>8&255)*l/100,b=(int)(c&255)*l/100;return(uint32_t)(r>255?255:r)<<16|(uint32_t)(g>255?255:g)<<8|(uint32_t)(b>255?255:b);}
void stone(int x,int y,int w,int h,uint32_t c,int up){
	static uint8_t gr[64][64];if(!gr[0][0])for(uint32_t k=0;k<4096;k++){uint32_t v=k*2654435761u;v^=v>>15;v*=2246822519u;v^=v>>13;gr[k/64][k%64]=(uint8_t)(91+v%15+(v>>9)%9);}
	for(int j=0;j<h;j++)for(int i=0;i<w;i++){int X=x+i,Y=y+j;if(X<0||Y<0||X>=SW||Y>=SH)continue;int l=gr[Y&63][X&63];if(up){if(!j||!i)l+=up*42;else if(j==h-1||i==w-1)l-=up*42;}scr[Y*SW+X]=lum(c,l);}
}
void mat(int x,int y,int w,int h,int k,uint32_t c){
	for(int Y=y;Y<y+h;Y++)for(int X=x;X<x+w;X++){int r=Y/40,u=X+(r&1)*20,s=k<0?(u/40+r*2)%5:k;scr[Y*SW+X]=lum(c,LMAT[s][Y%40*40+u%40]);}
}
int spr_w(int id){return LSPR[id].w;}int spr_h(int id){return LSPR[id].h;}
void blit(int id,int x,int y,bool f){
	static uint8_t sh[96*SW];static bool ok;if(!ok){int o=0;for(size_t i=0;i+1<sizeof LSHEET;i+=2)for(int n=LSHEET[i];n--&&o<96*SW;)sh[o++]=LSHEET[i+1];ok=true;}
	int w=LSPR[id].w,h=LSPR[id].h;for(int j=0;j<h;j++){int Y=y+j;if(Y<0||Y>=SH)continue;const uint8_t*q=sh+(LSPR[id].y+j)*SW+LSPR[id].x;for(int i=0;i<w;i++){int X=x+i,v=q[f?w-1-i:i];if(v!=255&&X>=0&&X<SW)scr[Y*SW+X]=LPAL[v];}}
}
void title_bar(const char*s){stone(0,0,SW,15,0x24304c,1);texth(5,2,s,C_GOLD);}
void bullseye(int x,int y){for(int j=-6;j<=6;j++)for(int i=-6;i<=6;i++){int d=i*i+j*j;if(d<=42&&x+i>=0&&x+i<SW&&y+j>=0&&y+j<SH)scr[(y+j)*SW+x+i]=d>32?0x180808:d>20?0xe83820:d>11?0x180808:d>3?0xe83820:0xffe040;}}
void swirl(int x,int y){for(int j=0;j<24;j++)for(int i=0;i<32;i++)if(LSWIRL[j]>>i&1&&x+i>=0&&x+i<SW&&y+j>=0&&y+j<SH){uint32_t*p=&scr[(y+j)*SW+x+i];*p=(*p>>2&0x3f3f3f);}}
static void px(int x,int y,uint32_t c){if(x>=0&&y>=0&&x<SW&&y<SH)scr[y*SW+x]=c;}
/* the next letter: the names on the cards have a few with accents */
static int letter(const char**s){int c=(unsigned char)*(*s)++;if((c==0xc2||c==0xc3)&&**s){c=(c&3)<<6|(*(*s)++&63);}return c>32&&(c<127||(c>160&&c<256))?c-32:0;}
int text(int x,int y,const char*s,uint32_t c){while(*s){int k=letter(&s);if(k)for(int j=0;j<10;j++)for(int i=0;i<6;i++)if(F6[k][j]>>i&1)px(x+i,y+j,c);x+=6;}return x;}
int headw(const char*s){int w=0;for(const char*p=s;*p;p++){if((unsigned char)*p>127)return(int)strlen(s)*8;w+=LW[*p-32];}return w;}
/* the blackletter; names with accents keep the plain letters */
int texth(int x,int y,const char*s,uint32_t c){
	for(const char*p=s;*p;p++)if((unsigned char)*p>127)return textb(x,y,s,c);
	for(;*s;s++){int k=*s-32;if(k<0)continue;for(int j=0;j<15;j++)for(int i=0;i<16;i++)if(LF[k][j]>>i&1)px(x+i,y+j-1,c);x+=LW[k];}
	return x;
}
int textb(int x,int y,const char*s,uint32_t c){while(*s){int k=letter(&s);if(k)for(int j=0;j<13;j++)for(int i=0;i<8;i++)if(F8[k][j]>>i&1)px(x+i,y+j,c);x+=8;}return x;}
int textn(int x,int y,int w,const char*s,uint32_t c){char b[64];int m=w/6;if(m>62)m=62;snprintf(b,(size_t)m+1,"%s",s);if((int)strlen(s)>m&&m>1)b[m-1]='.';return text(x,y,b,c);}
void center(int y,const char*s,uint32_t c){text((SW-(int)strlen(s)*6)/2,y,s,c);}
void centerh(int y,const char*s,uint32_t c){texth((SW-headw(s))/2,y,s,c);}
int wrap(int x,int y,int w,int maxy,const char*s,uint32_t c){
	int m=w/6;
	while(*s&&y+10<=maxy){int n=(int)strlen(s);if(n>m){n=m;while(n>0&&s[n]!=' ')n--;if(!n)n=m;}char b[64];snprintf(b,(size_t)(n<62?n:62)+1,"%s",s);text(x,y,b,c);y+=10;s+=n;while(*s==' ')s++;}
	return y;
}
void sprite(int x,int y,const char*const*r,const uint32_t*pal,bool flip){for(int j=0;j<16&&r[j];j++)for(int i=0;i<16&&r[j][i];i++){char c=r[j][flip?15-i:i];if(c!='.')px(x+i,y+j,pal[c-'a']);}}
void pip(int x,int y,char c){
	static const char*sh=".xxxxx.xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx.xxxxx.";
	const char*k=strchr("WUBRG",c);uint32_t col=k?(uint32_t[]){0xf8f0c0,0x78b8f8,0x8c8494,0xf07850,0x78c878}[k-"WUBRG"]:0xb8b0a0;
	for(int j=0;j<7;j++)for(int i=0;i<7;i++)if(sh[j*7+i]=='x')px(x+i,y+j,col);
	static const char*g[]={"..x.....x...xxxxx..xxx..x...x","..x....x...xxx..xxx...x...", 0};(void)g;
	if(!k){static const uint8_t dg[11][5]={{7,5,5,5,7},{2,3,2,2,7},{7,4,7,1,7},{7,4,6,4,7},{5,5,7,4,4},{7,1,7,4,7},{7,1,7,5,7},{7,4,4,2,2},{7,5,7,5,7},{7,5,7,4,7},{5,5,2,5,5}};int d=c=='X'?10:c-'0';if(d>=0&&d<11)for(int j=0;j<5;j++)for(int i=0;i<3;i++)if(dg[d][j]>>i&1)px(x+2+i,y+1+j,0x201820);}
	else{static const uint8_t sy[5][5]={{4,21,14,21,4},{4,4,14,14,4},{14,21,31,14,10},{4,6,14,15,6},{4,14,31,4,4}};for(int j=0;j<5;j++)for(int i=0;i<5;i++)if(sy[k-"WUBRG"][j]>>i&1)px(x+1+i,y+1+j,0x201820);}
}
int cost_draw(int r,int y,const char*c){int n=(int)strlen(c),x=r-n*8;for(int i=0;i<n;i++)pip(x+i*8,y,c[i]);return x;}
void wood(void){static uint32_t b[SW*SH];static bool ok;if(!ok){mat(0,0,SW,SH,-1,0x2c3c5c);memcpy(b,scr,sizeof b);ok=true;}memcpy(scr,b,sizeof b);}     /* the blue table of the deck builder */
/* ------------------------------------------------------------ pictures */
typedef struct{char name[40];uint8_t pal[48],small[520],big[5888];}Pic;
static Pic*pics;static int16_t picof[MAXDEF];
void art_load(const char*path){
	for(int i=0;i<ND;i++)picof[i]=-1;
	FILE*f=fopen(path,"rb");char m[4];uint32_t n;if(!f)return;
	if(fread(m,1,4,f)==4&&!memcmp(m,"SRA1",4)&&fread(&n,4,1,f)==1&&n<=MAXDEF&&(pics=malloc(n*sizeof(Pic)))){n=(uint32_t)fread(pics,sizeof(Pic),n,f);for(uint32_t k=0;k<n;k++){pics[k].name[39]=0;int d=card_find(pics[k].name);if(d>=0)picof[d]=(int16_t)k;}}
	fclose(f);
}
uint32_t frame_col(int d){Def*x=&D[d];if(x->types&T_L)return COLR[6];for(int c=0;c<5;c++)if(x->color==1<<c)return COLR[c];return x->color?0xc8a83c:COLR[5];}
static uint32_t dimc(uint32_t c,int d){return d?(c>>1&0x7f7f7f):c;}
void art(int d,int x,int y,bool big,int dim){
	int w=big?128:40,h=big?92:26,k=picof[d];
	if(k<0){   /* no picture: a sign of what it is */
		uint32_t a=dimc(frame_col(d),1),b=frame_col(d);int s=big?3:1;
		for(int j=0;j<h;j++)for(int i=0;i<w;i++)px(x+i,y+j,dimc((i*5/w+j*4/h+(i*j/(7*s))%3)&1?a:(j*2>h?dimc(b,1):b),dim));
		char c[2]={D[d].name[0],0};if(big){rect(x+54,y+36,20,20,C_BG);texth(x+60,y+40,c,C_INK);}else{rect(x+14,y+7,12,13,C_BG);text(x+17,y+9,c,C_INK);}
		return;
	}
	Pic*p=&pics[k];const uint8_t*q=big?p->big:p->small;
	for(int j=0;j<h;j++)for(int i=0;i<w;i++){int o=j*w+i,v=(q[o>>1]>>((o&1)*4)&15)*3;px(x+i,y+j,dimc((uint32_t)p->pal[v]<<16|(uint32_t)p->pal[v+1]<<8|p->pal[v+2],dim));}
}
void tile(int d,int x,int y){uint32_t c=frame_col(d);rect(x,y,44,30,lum(c,55));rect(x,y,43,29,lum(c,150));rect(x+1,y+1,42,28,c);art(d,x+2,y+2,false,0);}
static const char*typeline(int d,char*b){
	Def*x=&D[d];b[0]=0;if(x->types&T_A)strcat(b,x->types&T_C?"Artifact ":"Artifact");if(x->types&T_C){strcat(b,"Creature");if(*x->sub){strcat(b,", ");strcat(b,x->sub);}}
	if(x->types&T_E)strcat(b,x->aura?(x->aura=='c'?"Enchant Creature":x->aura=='l'?"Enchant Land":"Enchant Artifact"):"Enchantment");
	if(x->types&T_I)strcat(b,"Instant");
	if(x->types&T_S)strcat(b,"Sorcery");
	if(x->types&T_L)strcat(b,x->kw&K_BASIC?"Basic Land":"Land");
	return b;
}
void rules(int d,char*b,size_t n){
	static const struct{uint64_t k;const char*n;}kn[]={{K_FLY,"Flying"},{K_REACH,"Can block flying"},{K_FIRST,"First strike"},{K_TRAMPLE,"Trample"},{K_VIGIL,"Attacking doesn't tap it"},{K_HASTE,"Haste"},{K_DEF,"Can't attack"}};static const char*cn[]={"white","blue","black","red","green"},*wn[]={"Plainswalk","Islandwalk","Swampwalk","Mountainwalk","Forestwalk"};
	Def*x=&D[d];b[0]=0;if(x->types&T_C){for(int k=0;k<7;k++)if(x->kw&kn[k].k&&!(k==5&&*x->text)&&!(k==4&&strstr(x->text,"tap"))){strncat(b,kn[k].n,n-strlen(b)-1);strncat(b,". ",n-strlen(b)-1);}
		for(int c=0;c<5;c++){if(x->pro>>c&1){strncat(b,"Protection from ",n-strlen(b)-1);strncat(b,cn[c],n-strlen(b)-1);strncat(b,". ",n-strlen(b)-1);}if(x->walk>>c&1){strncat(b,wn[c],n-strlen(b)-1);strncat(b,". ",n-strlen(b)-1);}}}
	strncat(b,x->text,n-strlen(b)-1);
}
/* the card to read: 136 wide */
void card(int d,int x,int y,int h,const char*pt){
	Def*q=&D[d];uint32_t f=frame_col(d),ink=q->color==1?0x201810:C_INK;char b[300];int cw=(int)strlen(q->cost)*8;
	rect(x-1,y-1,138,h+2,0x08080c);stone(x,y,136,h,f,1);textn(x+4,y+3,128-cw,q->name,ink);cost_draw(x+133,y+4,q->cost);
	rect(x+3,y+13,130,94,lum(f,55));art(d,x+4,y+14,true,0);textn(x+4,y+107,128,typeline(d,b),ink);stone(x+4,y+118,128,h-122,q->types&T_L?0xe0d0ac:q->color==1?0xf0ead8:q->color==2?0xc8d8e8:q->color==4?0xc8c0c8:q->color==8?0xecc8b0:q->color==16?0xc8dcb8:0xe4d8bc,-1);
	rules(d,b,sizeof b);wrap(x+6,y+120,126,y+h-4,b,0x281c14);
	if(!pt&&q->types&T_C){static char s[12];snprintf(s,12,"%d/%d",q->p,q->t);pt=s;}
	if(pt&&q->types&T_C){int w=(int)strlen(pt)*8+6;rect(x+134-w,y+h-16,w,14,0x201418);frame(x+134-w,y+h-16,w,14,f);textb(x+137-w,y+h-15,pt,0xffffff);}
}
void keys(const char*s){
	rect(0,228,SW,12,0x0c0a10);int x=4;
	while(*s){char k[24]={0},v[40]={0};int n=0;while(*s&&*s!=' '&&n<23)k[n++]=*s++;while(*s==' ')s++;n=0;while(*s&&!(s[0]==' '&&s[1]==' ')&&n<39)v[n++]=*s++;while(*s==' ')s++;
		int w=(int)strlen(k)*6+3;rect(x,229,w,10,C_GOLD);text(x+2,229,k,0x201408);x=text(x+w+3,229,v,C_INK)+7;}
}
/* ------------------------------------------------------------ buttons */
static int last,rep;void(*quitting)(void);
int key(void){
	pf_show(scr);int k=pf_keys(),e=k&~last;
	if(k&15&&(k&15)==(last&15)){if(++rep>9&&rep%3==0)e|=k&15;}else rep=0;
	last=k;if(k&B_QUIT){if(quitting)quitting();pf_done();exit(0);}
	return e;
}
void hold(int n){while(n-->0){int k=key();if(k&(B_A|B_B|B_Y))return;}}
int menu(const char*title,const char*const*it,int n,int at){
	static uint32_t bak[SW*SH];memcpy(bak,scr,sizeof bak);int w=headw(title);for(int i=0;i<n;i++){int l=(int)strlen(it[i])*6+16;if(l>w)w=l;}
	w+=20;if(w>312)w=312;
	int h=n*13+30,x=(SW-w)/2,y=(228-h)/2;if(at<0||at>=n)at=0;
	for(;;){
		memcpy(scr,bak,sizeof bak);panel(x,y,w,h);texth(x+10,y+6,title,C_GOLD);
		for(int i=0;i<n;i++){if(i==at)rect(x+6,y+22+i*13,w-12,12,0x5c4828);textn(x+18,y+23+i*13,w-26,it[i],i==at?0xffffff:C_INK);if(i==at)text(x+9,y+23+i*13,">",C_GOLD);}
		keys("A Choose  B Back");int k=key();
		if(k&B_UP)at=(at+n-1)%n;
		if(k&B_DOWN)at=(at+1)%n;
		if(k&B_A){memcpy(scr,bak,sizeof bak);return at;}
		if(k&B_B){memcpy(scr,bak,sizeof bak);return -1;}
	}
}
bool ask(const char*q,int def){
	static uint32_t bak[SW*SH];memcpy(bak,scr,sizeof bak);int at=0;
	for(;;){
		memcpy(scr,bak,sizeof bak);int x=def>=0?10:40,w=def>=0?160:240;panel(x,80,w,70);wrap(x+10,90,w-20,126,q,C_INK);if(def>=0)card(def,176,20,200,0);
		for(int i=0;i<2;i++){rect(x+10+i*50,128,44,14,i==at?C_GOLD:0x403848);text(x+(i?25:20)+i*50,130,i?"No":"Yes",i==at?0x201408:C_INK);}
		keys("A Choose  B No");int k=key();
		if(k&(B_LEFT|B_RIGHT))at^=1;
		if(k&B_A){memcpy(scr,bak,sizeof bak);return !at;}
		if(k&B_B){memcpy(scr,bak,sizeof bak);return false;}
	}
}
void say(const char*t,const char*s){
	static uint32_t bak[SW*SH];memcpy(bak,scr,sizeof bak);int n=((int)strlen(s)/42+1)*10+42;panel(26,(228-n)/2,268,n);texth(36,(228-n)/2+7,t,C_GOLD);wrap(36,(228-n)/2+24,250,228,s,C_INK);keys("A Go on");
	for(;;){int k=key();if(k&(B_A|B_B|B_Y|B_START))break;}
	memcpy(scr,bak,sizeof bak);
}
void read_card(int d,const char*pt){
	static uint32_t bak[SW*SH];memcpy(bak,scr,sizeof bak);for(int i=0;i<SW*SH;i++)scr[i]=scr[i]>>2&0x3f3f3f;
	card(d,92,4,220,pt);keys("B Back");for(;;){int k=key();if(k&(B_A|B_B|B_X|B_Y))break;}
	memcpy(scr,bak,sizeof bak);
}
int number(const char*q,int max){
	static uint32_t bak[SW*SH];memcpy(bak,scr,sizeof bak);int v=max;
	for(;;){memcpy(scr,bak,sizeof bak);panel(90,86,140,54);text(100,94,q,C_INK);char b[24];snprintf(b,24,"< %d >",v);centerh(112,b,C_GOLD);keys("A Choose  B Back  L/R By five");int k=key();
		if(k&(B_RIGHT|B_UP)&&v<max)v++;
		if(k&(B_LEFT|B_DOWN)&&v>0)v--;
		if(k&B_R)v=v+5<max?v+5:max;
		if(k&B_L)v=v>5?v-5:0;
		if(k&B_A){memcpy(scr,bak,sizeof bak);return v;}
		if(k&B_B){memcpy(scr,bak,sizeof bak);return -1;}}
}
/* a choice among cards: pictures left, the chosen one to read right */
int grid(const char*title,const int*d,int n,bool opt){
	static uint32_t bak[SW*SH];memcpy(bak,scr,sizeof bak);int at=0,r=-1;
	while(n>0){
		wood();title_bar(title);char b[32];snprintf(b,32,"%d of %d",at+1,n);text(SW-5-(int)strlen(b)*6,3,b,C_INK);
		int top=at/3/5*5;
		for(int i=top*3;i<n&&i<top*3+15;i++){int x=6+i%3*56,y=20+(i/3-top)*41;if(i==at)rect(x-2,y-2,48,34,C_GOLD);tile(d[i],x,y);}
		card(d[at],178,18,206,0);keys(opt?"A Choose  B None":"A Choose");int k=key();
		if(k&B_LEFT&&at>0)at--;
		if(k&B_RIGHT&&at<n-1)at++;
		if(k&B_UP&&at>2)at-=3;
		if(k&B_DOWN)at=at+3<n?at+3:n-1;
		if(n>90&&k&(B_L|B_R)){int c=*D[d[at]].name;          /* a long list: L and R go by first letter */
			if(k&B_R){while(at<n-1&&*D[d[at]].name==c)at++;}else{while(at>0&&*D[d[at]].name==c)at--;c=*D[d[at]].name;while(at>0&&*D[d[at-1]].name==c)at--;}}
		else{if(k&B_L)at=at>15?at-15:0;if(k&B_R)at=at+15<n?at+15:n-1;}
		if(k&B_A){r=at;break;}
		if(opt&&k&B_B)break;
	}
	memcpy(scr,bak,sizeof bak);return r;
}
