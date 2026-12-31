/* Decks: a pile is how many of each card. The builder: pictures left, the list right. */
#include "ui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int pile_size(const Pile*p){int n=0;for(int i=0;i<ND;i++)n+=p->n[i];return n;}
int pile_list(const Pile*p,int*o){int n=0;for(int i=0;i<ND;i++)for(int k=0;k<p->n[i]&&n<400;k++)o[n++]=i;return n;}
static char*path(const char*f){static char b[400];snprintf(b,400,"%s/%s",home,f);return b;}
bool pile_save(const Pile*p,const char*f){FILE*o=fopen(path(f),"w");if(!o)return false;for(int i=0;i<ND;i++)if(p->n[i])fprintf(o,"%d %s\n",p->n[i],D[i].name);return fclose(o)==0;}
bool pile_load(Pile*p,const char*f){
	memset(p,0,sizeof*p);FILE*o=fopen(path(f),"r");if(!o)return false;char l[128],nm[80];int n;
	while(fgets(l,128,o))if(sscanf(l,"%d %79[^\r\n]",&n,nm)==2){int d=card_find(nm);if(d>=0&&n>0&&n<200)p->n[d]=(uint8_t)n;}
	fclose(o);return true;
}
void pile_auto(Pile*dk,const Pile*own,int cols,int size){       /* the best of what is there, with 2 lands in 5 */
	static const char*bas[]={"Plains","Island","Swamp","Mountain","Forest"};memset(dk,0,sizeof*dk);int left=size-size*2/5,cre=size*2/5;
	for(int pass=0;pass<2;pass++)while(left>0&&(pass||cre>0)){
		int b=-1,bs=0;for(int i=0;i<ND;i++){Def*d=&D[i];if(d->types&T_L||dk->n[i]>=own->n[i]||dk->n[i]>=4||d->color&~cols||(!pass&&!(d->types&T_C)))continue;
			int s=def_worth(i)*4-(d->cmc>4?(d->cmc-4)*9:0)-dk->n[i]*6;if(s>bs){bs=s;b=i;}}
		if(b<0)break;
		dk->n[b]++;left--;if(D[b].types&T_C)cre--;}
	int nc=0,cl[5];for(int c=0;c<5;c++)if(cols>>c&1)cl[nc++]=c;
	if(!nc)cl[nc++]=4;
	for(int k=0,n=pile_size(dk);n<size;n++,k++)dk->n[card_find(bas[cl[k%nc]])]++;
}
static int byname(const void*a,const void*b){const Def*x=&D[*(const int*)a],*y=&D[*(const int*)b];int l=((x->types&T_L)!=0)-((y->types&T_L)!=0);if(l)return l;return x->cmc!=y->cmc?x->cmc-y->cmc:strcmp(x->name,y->name);}
static void curve(const Pile*dk){
	int h[8]={0},cr=0,la=0,ot=0;for(int i=0;i<ND;i++)if(dk->n[i]){if(D[i].types&T_L)la+=dk->n[i];else{h[D[i].cmc>7?7:D[i].cmc]+=dk->n[i];if(D[i].types&T_C)cr+=dk->n[i];else ot+=dk->n[i];}}
	panel(50,30,220,170);texth(60,37,"The deck's curve",C_GOLD);int m=1;for(int k=0;k<8;k++)if(h[k]>m)m=h[k];
	for(int k=0;k<8;k++){int v=h[k]*90/m;rect(66+k*24,165-v,16,v,k%2?0x3c68b0:0x5c88d0);char b[8];snprintf(b,8,"%d",h[k]);text(68+k*24,154-v,b,C_INK);snprintf(b,8,k==7?"7+":"%d",k);text(70+k*24,167,b,C_DIM);}
	char b[64];snprintf(b,64,"%d creatures  %d others  %d lands",cr,ot,la);text(60,184,b,C_INK);keys("B Back");for(;;){int k=key();if(k&(B_A|B_B|B_START|B_Y))return;}
}
void deck_builder(Pile*dk,const Pile*own,const char*title){
	static int all[MAXDEF],ls[MAXDEF];int at=0,la=0,col=-1,side=0;
	for(;;){
		int n=0,m=0;for(int i=0;i<ND;i++){if(own->n[i]&&(col<0||(col==5?!D[i].color&&!(D[i].types&T_L):col==6?D[i].types&T_L:D[i].color>>col&1)))all[n++]=i;if(dk->n[i])ls[m++]=i;}
		qsort(all,(size_t)n,sizeof*all,byname);qsort(ls,(size_t)m,sizeof*ls,byname);
		if(at>=n)at=n?n-1:0;
		if(la>=m)la=m?m-1:0;
		if(!m)side=0;
		wood();rect(0,0,SW,14,C_BLUE);text(4,2,title,C_GOLD);char b[80];int x=4+(int)strlen(title)*6+8;
		for(int c=0;c<5;c++){if(col==c)rect(x-1,2,9,10,C_GOLD);pip(x,3,"WUBRG"[c]);x+=10;}
		text(x+2,2,col<0?"All":col==5?"Artifacts":col==6?"Lands":"",C_INK);int sz=pile_size(dk);snprintf(b,80,"%d cards",sz);text(SW-4-(int)strlen(b)*6,2,b,sz<40?C_RED:C_INK);
		int top=at/4/5*5;
		for(int i=top*4;i<n&&i<top*4+20;i++){int q=5+i%4*48,y=19+(i/4-top)*36;if(i==at)rect(q-2,y-2,48,34,side?C_DIM:C_GOLD);tile(all[i],q,y);if(dk->n[all[i]]){snprintf(b,80,"%d",dk->n[all[i]]);int w=(int)strlen(b)*6+2;rect(q+43-w,y+19,w,10,0x180e14);text(q+44-w,y+19,b,C_GOLD);}}
		panel(198,16,120,184);int lt=la/17*17;
		for(int i=lt;i<m&&i<lt+17;i++){int y=21+(i-lt)*10;if(side&&i==la)rect(201,y,114,10,0x5c4828);snprintf(b,80,"%d",dk->n[ls[i]]);text(203,y,b,C_GOLD);int r=cost_draw(315,y+1,D[ls[i]].cost);textn(dk->n[ls[i]]>9?218:212,y,r-(dk->n[ls[i]]>9?218:212),D[ls[i]].name,side&&i==la?0xffffff:C_INK);}
		int c=side?(m?ls[la]:-1):(n?all[at]:-1);rect(0,202,SW,25,0x0c0a10);
		if(c>=0){int q=text(4,204,D[c].name,C_INK);cost_draw(q+6+(int)strlen(D[c].cost)*8,205,D[c].cost);snprintf(b,80,"%d of %d",dk->n[c],own->n[c]);text(SW-4-(int)strlen(b)*6,204,b,C_GOLD);char t[300];void rules(int,char*,size_t);rules(c,t,sizeof t);textn(4,215,312,t,C_DIM);}
		keys("A Add  B Remove  X Read  Y Colors  L/R Page  START");int k=key();
		if(!side){if(k&B_LEFT&&at>0)at--;if(k&B_RIGHT){if((at%4==3||at>=n-1)&&m)side=1;else if(at<n-1)at++;}if(k&B_UP&&at>3)at-=4;if(k&B_DOWN)at=at+4<n?at+4:n?n-1:0;}
		else{if(k&B_UP&&la>0)la--;if(k&B_DOWN&&la<m-1)la++;if(k&B_LEFT)side=0;}
		if(k&B_L){if(side)la=la>17?la-17:0;else at=at>19?at-20:0;}
		if(k&B_R){if(side)la=la+17<m?la+17:m-1;else at=at+20<n?at+20:n?n-1:0;}
		if(k&B_A&&c>=0){if(dk->n[c]<own->n[c]&&(dk->n[c]<4||D[c].kw&K_BASIC))dk->n[c]++;}
		if(k&B_B&&c>=0&&dk->n[c])dk->n[c]--;
		if(k&B_X&&c>=0)read_card(c,0);
		if(k&(B_Y|B_SEL)){col=col==6?-1:col+1;at=0;}
		if(k&B_START){static const char*it[]={"Done","Curve","Build it for me","Empty the deck"};int r=menu("Deck",it,4,0);
			if(r==0)return;
			if(r==1)curve(dk);
			if(r==3&&ask("Take every card out of this deck?",-1))memset(dk,0,sizeof*dk);
			if(r==2){static const char*cn[]={"White","Blue","Black","Red","Green"};int a=menu("First color",cn,5,0);if(a<0)continue;int e=menu("Second color",cn,5,a);if(e<0)e=a;pile_auto(dk,own,1<<a|1<<e,40);}}
	}
}
