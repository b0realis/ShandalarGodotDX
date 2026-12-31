/* Shandalar: an island of five colors, towns, roaming mages and five castles. */
#include "ui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define WN 72
#define TOWNS 14
enum{WATER,PLAIN,SAND,SWAMP,HILL,WOODS};
static uint8_t map[WN][WN],reg[WN][WN],road[WN][WN];static struct{int8_t x,y;}town[TOWNS],cas[5];
static struct{uint32_t seed;int x,y,gold,life,level,won,lost,castles,job,jobn,jobtown;bool on,done;Pile own,deck;}H;
typedef struct{int x,y,col,tier,dir;bool on;}Mob;static Mob mob[7];
static const char*TN[]={"Ardenvale","Brook","Candlewick","Dunmere","Elmsworth","Fallow","Greywater","Hollin","Ironford","Juniper","Kestrel","Lowmoor","Mistral","Northwatch"};
static const char*FOE[5][3]={{"Squire","Priestess","High Paladin"},{"Apprentice","Sea Witch","Tide Lord"},{"Grave Robber","Necromancer","Vampire Lord"},{"Goblin Chief","Fire Mage","Dragon Lord"},{"Druid","Beast Master","Elder of the Woods"}};
static const char*LORD[]={"Lord of Light","Lord of the Sea","Lord of Bones","Lord of Fire","Lord of the Wild"},*CN[]={"white","blue","black","red","green"};
static const int DX[]={0,0,-1,1},DY[]={-1,1,0,0};
/* the pixels: one letter one color */
static const char*S_HERO[]={"................",".....aaaaa......","....aaaaaaa.....","....acccca......","....cbccbc......","....cccccc......",".....cccc.......","...ddddddddd....","..dddeddeddd....","..cddeddeddc....","..cddddddddc....","....dddddd......","....dd..dd......","....ff..ff......","...fff..fff.....","................"};
static const char*S_MAGE[]={"................","......dd........",".....dddd.......","....dddddd......","...dddddddd.....","....gbggbg......","....gggggg...h..","...dddddddd..h..","..dddddddddd.h..","..ddededdeddch..","..cdddddddddch..","...dddddddd..h..","...dddddddd..h..","..dddddddddd.h..","..dddddddddd....","................"};
static const char*S_TREE[]={"................",".......a........","......aba.......",".....abaaa......",".....aaaba......","....abaaaaa.....","....aaabaaa.....","...aabaaaaba....","...aaaaabaaa....","..aabaaaaaaaa...","..aaaaabaaaba...",".......c........",".......c........","......ccc.......","................","................"};
static const char*S_HILL[]={"................","................","......b.........",".....bbb........",".....bbab.......","....bbaab.......","....baaaab..b...","...bbaaaaa.bbb..","...baaaaaaabbab.","..bbaacaaaabaaa.","..baaaacaaaaaaca",".bbaacaaaacaaaaa",".baaaaaacaaaacaa","................","................","................"};
static const char*S_REED[]={"................","................","....a...........","....a..a........","....a..a...b....",".....a.a..b.....",".....aa..b......","......a.b.......","..cccccccccc....",".cccdddcccccc...","..cccccccddcc...","....cccccc......","................","................","................","................"};
static const char*S_PALM[]={"................","................","................",".......aa.......","....aaaaaa......","...aa.abaaaa....","...a..bb..aa....","......b....a....",".....bb.........",".....b..........",".....b..........","....bb..........","...ccccc........","................","................","................"};
static uint32_t hsh(int x,int y,uint32_t s){uint32_t h=(uint32_t)x*374761393u+(uint32_t)y*668265263u+s*2246822519u;h=(h^h>>13)*1274126177u;return h^h>>16;}
static int vn(int x,int y,int g,uint32_t s){int a=x/g,b=y/g,u=x%g,v=y%g,p=(int)(hsh(a,b,s)&255),q=(int)(hsh(a+1,b,s)&255),r=(int)(hsh(a,b+1,s)&255),t=(int)(hsh(a+1,b+1,s)&255);return((p*(g-u)+q*u)*(g-v)+(r*(g-u)+t*u)*v)/(g*g);}
static void make_map(void){
	uint32_t s=H.seed;struct{int x,y,c;}v[20];for(int k=0;k<20;k++){v[k].x=6+(int)(hsh(k,1,s)%(WN-12));v[k].y=6+(int)(hsh(k,2,s)%(WN-12));v[k].c=k%5;}
	for(int y=0;y<WN;y++)for(int x=0;x<WN;x++){
		int dx=x-WN/2,dy=y-WN/2,e=(vn(x,y,12,s)*3+vn(x,y,5,s+1)*2)/5-(dx*dx+dy*dy)*150/(WN*WN/4)+42,b=1<<30,c=0;
		for(int k=0;k<20;k++){int d=(x-v[k].x)*(x-v[k].x)+(y-v[k].y)*(y-v[k].y)+(int)(hsh(x,y,s+3)%9);if(d<b){b=d;c=v[k].c;}}
		reg[y][x]=(uint8_t)c;map[y][x]=e<62||x<2||y<2||x>WN-3||y>WN-3?WATER:(uint8_t)(PLAIN+c);
	}
	/* the largest land only: everything on it can be walked to */
	static int16_t id[WN][WN],st[WN*WN];memset(id,0,sizeof id);int best=0,bn=0,n=0;
	for(int y=0;y<WN;y++)for(int x=0;x<WN;x++)if(map[y][x]&&!id[y][x]){int sp=0,c=0;n++;id[y][x]=(int16_t)n;st[sp++]=(int16_t)(y*WN+x);while(sp){int p=st[--sp];c++;for(int d=0;d<4;d++){int q=p%WN+DX[d],r=p/WN+DY[d];if(q>=0&&r>=0&&q<WN&&r<WN&&map[r][q]&&!id[r][q]){id[r][q]=(int16_t)n;st[sp++]=(int16_t)(r*WN+q);}}}if(c>bn){bn=c;best=n;}}
	for(int y=0;y<WN;y++)for(int x=0;x<WN;x++)if(id[y][x]!=best)map[y][x]=WATER;
	int nt=0,far=8;
	for(uint32_t k=0;nt<TOWNS+5&&k<40000;k++){
		if(k%4000==3999&&far>3)far--;
		int x=(int)(hsh((int)k,7,s)%WN),y=(int)(hsh((int)k,8,s)%WN);if(!map[y][x])continue;
		if(nt<5&&reg[y][x]!=nt&&k<20000)continue;
		bool ok=true;for(int q=0;q<nt;q++){int tx=q<5?cas[q].x:town[q-5].x,ty=q<5?cas[q].y:town[q-5].y;if((tx-x)*(tx-x)+(ty-y)*(ty-y)<far*far)ok=false;}
		if(!ok)continue;
		if(nt<5){cas[nt].x=(int8_t)x;cas[nt].y=(int8_t)y;}else{town[nt-5].x=(int8_t)x;town[nt-5].y=(int8_t)y;}
		nt++;
	}
	/* a road from each place to the nearest one before it */
	memset(road,0,sizeof road);static int16_t from[WN*WN],qu[WN*WN];
	for(int k=0;k<TOWNS+5;k++){
		int sx=k<TOWNS?town[k].x:cas[k-TOWNS].x,sy=k<TOWNS?town[k].y:cas[k-TOWNS].y,a=0,b=0,hit=-1;memset(from,-1,sizeof from);qu[b++]=(int16_t)(sy*WN+sx);from[sy*WN+sx]=(int16_t)(sy*WN+sx);
		while(k&&a<b&&hit<0){int p=qu[a++];for(int d=0;d<4;d++){int q=p%WN+DX[(d+(int)(hsh(p,1,s)&3))%4],t=p/WN+DY[(d+(int)(hsh(p,1,s)&3))%4];if(q<0||t<0||q>=WN||t>=WN||!map[t][q]||from[t*WN+q]>=0)continue;from[t*WN+q]=(int16_t)p;qu[b++]=(int16_t)(t*WN+q);if(road[t][q]){hit=t*WN+q;break;}}}
		road[sy][sx]=1;while(hit>=0&&from[hit]!=hit){road[hit/WN][hit%WN]=1;hit=from[hit];}
	}
}
static bool land(int px_,int py){int x=px_/16,y=py/16;return px_>=0&&py>=0&&x<WN&&y<WN&&map[y][x];}
static bool footing(int x,int y){return land(x-4,y)&&land(x+4,y)&&land(x-4,y+4)&&land(x+4,y+4);}
static int cards_owned(void);
static void draw_world(int fr,int face){
	static const uint32_t G1[]={0x204878,0x5c9c48,0xc4ac68,0x4c5444,0x8c7850,0x347838},G2[]={0x28588c,0x74b058,0xd4bc78,0x58604c,0x9c8860,0x3c8440};
	static const int8_t wob[16]={0,0,1,1,1,1,0,0,0,0,-1,-1,-1,-1,0,0};
	int cx=H.x-SW/2,cy=H.y-114;if(cx<0)cx=0;if(cy<0)cy=0;if(cx>WN*16-SW)cx=WN*16-SW;if(cy>WN*16-228)cy=WN*16-228;
	for(int y=0;y<228;y++)for(int x=0;x<SW;x++){
		int wx=cx+x,wy=cy+y,t=map[wy/16][wx/16];uint32_t h=hsh(wx>>1,wy>>1,5);uint32_t c=G1[t];
		if(t==WATER){if(((wx>>2)+(wy>>1)*3+(fr>>4))%23==0)c=G2[0];if(wy>=16&&map[wy/16-1][wx/16]&&wy%16<3)c=0x183860;}
		else{if(h%11==0)c=G2[t];if(t==PLAIN&&h%97==0)c=0xf0e070;if(!map[(wy+2)/16<WN?(wy+2)/16:wy/16][wx/16])c=0xd8c890;}
		int tx=wx/16,ty=wy/16;
		if(t&&road[ty][tx]){int u=wx&15,w=(wy&15)+wob[wx>>1&15],q=(wx&15)+wob[wy>>1&15];     /* the roads */
			if((q-8)*(q-8)+(w-8)*(w-8)<9||(abs(w-8)<3&&((u<8&&tx&&road[ty][tx-1])||(u>=8&&tx<WN-1&&road[ty][tx+1])))||(abs(q-8)<3&&(((wy&15)<8&&ty&&road[ty-1][tx])||((wy&15)>=8&&ty<WN-1&&road[ty+1][tx]))))c=h%5==0?0x74502c:h%7==0?0xb08c58:0x966c40;}
		scr[y*SW+x]=c;}
	static const uint32_t PT[]={0x286830,0x409848,0x583820},PH[]={0x786448,0xc0ac88,0x54442c},PR[]={0x88a048,0xa8b860,0x30444c,0x506870},PP[]={0x3c8c40,0x7c5830,0xb09858};
	for(int y=cy/16;y<=(cy+227)/16;y++)for(int x=cx/16;x<=(cx+319)/16;x++){
		int t=map[y][x];uint32_t h=hsh(x,y,H.seed+9);int sx=x*16-cx,sy=y*16-cy;bool site=false;
		for(int k=0;k<TOWNS;k++)if(abs(town[k].x-x)<2&&town[k].y-y>=-1&&town[k].y-y<2)site=true;
		for(int k=0;k<5;k++)if(abs(cas[k].x-x)<2&&cas[k].y-y>=-1&&cas[k].y-y<3)site=true;
		if(road[y][x])site=true;
		if(site)continue;
		if(t==WOODS&&h%5<3)sprite(sx,sy,S_TREE,PT,h&64);else if(t==HILL&&h%5<2)sprite(sx,sy,S_HILL,PH,h&64);else if(t==SWAMP&&h%5<2)sprite(sx,sy,S_REED,PR,h&64);else if(t==SAND&&h%6<1)sprite(sx,sy,S_PALM,PP,h&64);else if(t==PLAIN&&h%14==0)sprite(sx,sy,S_TREE,PT,false);
	}
	/* red roofs for a town, straw for a village; a beaten castle has lost its color */
	for(int k=0;k<TOWNS;k++){int id=k%3==2?P_VILLAGE:P_TOWN;blit(id,town[k].x*16-cx+8-spr_w(id)/2,town[k].y*16-cy+20-spr_h(id),false);}
	for(int k=0;k<5;k++){int x0=cas[k].x*16-cx-16,y0=cas[k].y*16-cy-32;blit(P_CASTLE_W+k,x0,y0,false);if(H.castles>>k&1)for(int j=0;j<50;j++)for(int i=0;i<48;i++){int X=x0+i,Y=y0+j;if(X>=0&&Y>=0&&X<SW&&Y<228&&(i^j)&1)scr[Y*SW+X]=scr[Y*SW+X]>>1&0x7f7f7f;}}
	for(int k=0;k<7;k++)if(mob[k].on){uint32_t p[]={0,0x181018,0xd8a880,COLR[mob[k].col]+0x202020,C_GOLD,0,mob[k].tier?0x302830:0xd8a880,0xc8b080};if(mob[k].col==2)p[3]=0x6c5c80;sprite(mob[k].x-8-cx,mob[k].y-12-cy-((fr>>3)+k)%2,S_MAGE,p,mob[k].dir<0);}
	uint32_t hp[]={0x70401c,0x181018,0xe8b888,0x3858a8,C_GOLD,0x402818};sprite(H.x-8-cx,H.y-12-cy,S_HERO,hp,face<0);
	stone(0,0,SW,13,0x1c242c,1);char b[96];snprintf(b,96,"Life %d   Gold %d   Cards %d",H.life,H.gold,cards_owned());text(4,2,b,C_INK);
	for(int k=0;k<5;k++){if(H.castles>>k&1)rect(SW-47+k*9,2,9,9,C_GOLD);pip(SW-46+k*9,3,"WUBRG"[k]);}
}
static void overview(void){
	rect(0,0,SW,228,C_BG);static const uint32_t c[]={0x204878,0x74b058,0xd4bc78,0x58604c,0x9c8860,0x347838};
	for(int y=0;y<216;y++)for(int x=0;x<216;x++)scr[(y+6)*SW+6+x]=road[y/3][x/3]&&x%3==1&&y%3==1?0x7c5028:c[map[y/3][x/3]];
	for(int k=0;k<TOWNS;k++)rect(6+town[k].x*3-1,6+town[k].y*3-1,5,5,0xe05040);
	for(int k=0;k<5;k++){rect(6+cas[k].x*3-2,6+cas[k].y*3-2,8,8,0);rect(6+cas[k].x*3-1,6+cas[k].y*3-1,6,6,H.castles>>k&1?C_DIM:COLR[k]+0x202020);}
	rect(6+H.x*3/16-2,6+H.y*3/16-2,5,5,0xffffff);texth(230,8,"Shandalar",C_GOLD);rect(232,30,5,5,0xffffff);text(242,28,"You",C_INK);rect(232,42,5,5,0xe05040);text(242,40,"Town",C_INK);
	for(int k=0;k<5;k++){rect(232,56+k*12,6,6,COLR[k]+0x202020);text(242,54+k*12,H.castles>>k&1?"beaten":CN[k],C_INK);}
	char b[40];snprintf(b,40,"Won %d",H.won);text(232,124,b,C_DIM);snprintf(b,40,"Lost %d",H.lost);text(232,136,b,C_DIM);
	if(H.jobn){text(232,156,"Work: beat",C_GOLD);snprintf(b,40,"%d %s",H.jobn,CN[H.job]);text(232,168,b,C_INK);text(232,180,H.jobn>1?"mages":"mage",C_INK);}
	keys("B Back");for(;;){int k=key();if(k&(B_A|B_B|B_X|B_Y|B_START|B_SEL))return;}
}
/* ------------------------------------------------------------ the save: plain text */
static void free_lands(void){for(int i=0;i<ND;i++)if(D[i].kw&K_BASIC)H.own.n[i]=60;}   /* basic lands cost nothing */
static int cards_owned(void){int n=0;for(int i=0;i<ND;i++)if(!(D[i].kw&K_BASIC))n+=H.own.n[i];return n;}
static void save(void){
	char p[400],q[400];snprintf(p,400,"%s/shandalar.new",home);snprintf(q,400,"%s/shandalar.sav",home);FILE*f=fopen(p,"w");if(!f){say("Not saved","The game's folder can't be written to.");return;}
	fprintf(f,"SHANDALARGODOT-DX 1\n%u %d %d %d %d %d %d %d %d %d %d %d %d\n",H.seed,H.x,H.y,H.gold,H.life,H.level,H.won,H.lost,H.castles,H.job,H.jobn,H.jobtown,H.done);
	for(int i=0;i<ND;i++)if(H.own.n[i])fprintf(f,"%d %d %s\n",H.own.n[i],H.deck.n[i],D[i].name);
	bool ok=!ferror(f);if(fclose(f))ok=false;
	if(!ok||rename(p,q))say("Not saved","The game could not be written. Is the card full?");
}
static bool load(void){
	char q[400],l[160],nm[80];snprintf(q,400,"%s/shandalar.sav",home);FILE*f=fopen(q,"r");if(!f)return false;int a,b,dn=0;memset(&H,0,sizeof H);
	bool ok=fgets(l,160,f)&&(!strncmp(l,"SHANDALARGODOT-DX 1",19)||!strncmp(l,"SHANDALAR-RETRO 1",17))&&fgets(l,160,f)&&sscanf(l,"%u %d %d %d %d %d %d %d %d %d %d %d %d",&H.seed,&H.x,&H.y,&H.gold,&H.life,&H.level,&H.won,&H.lost,&H.castles,&H.job,&H.jobn,&H.jobtown,&dn)==13;
	if(ok&&(H.level<0||H.level>2||H.job<0||H.job>4||H.jobn<0||H.jobn>9||H.life<1||H.life>99||H.x<0||H.y<0||H.x>=WN*16||H.y>=WN*16))ok=false;
	while(ok&&fgets(l,160,f))if(sscanf(l,"%d %d %79[^\r\n]",&a,&b,nm)==3){int d=card_find(nm);if(d>=0&&a>0&&a<200){H.own.n[d]=(uint8_t)a;H.deck.n[d]=(uint8_t)(b<0?0:b>a?a:b);}}
	fclose(f);H.done=dn;H.on=ok;free_lands();if(ok){make_map();if(!footing(H.x,H.y)){H.x=town[0].x*16+8;H.y=town[0].y*16+8;}}
	return ok;
}
/* ------------------------------------------------------------ duels for a card */
static int basic(int c){static const char*b[]={"Plains","Island","Swamp","Mountain","Forest"};return card_find(b[c]);}
static int stake(const int*d,int n){for(int k=0;k<200;k++){int c=d[rn(n)];if(!(D[c].kw&K_BASIC))return c;}return d[0];}
static bool fight(const char*foe,int cols,int power,int life,bool ante,int castle){
	static int me[400],op[80];int n=pile_list(&H.deck,me),cn=0;while(n<40){int c=0;for(int k=0;k<9;k++){c=cn++%5;bool in=false;for(int q=0;q<n;q++)if(D[me[q]].color>>c&1)in=true;if(in)break;}me[n++]=basic(c);}
	int m=deck_make(cols,40,power,op),mine=stake(me,n),his=stake(op,m);
	if(ante){
		wood();rect(0,0,SW,14,C_BLUE);texth(4,0,foe,C_GOLD);text(20,20,"You stake",C_INK);text(180,20,"They stake",C_INK);card(mine,8,34,190,0);card(his,176,34,190,0);char b[24];snprintf(b,24,"Life %d",life);text(SW-4-(int)strlen(b)*6,2,b,C_RED);
		centerh(96,"VS",C_GOLD);keys("A Duel  X Read theirs");for(;;){int k=key();if(k&B_X)read_card(his,0);if(k&B_A)break;}
	}
	save();quitting=0;                         /* switched off in a duel: it never happened */
	if(ante){duel_stake[0]=mine;duel_stake[1]=his;}
	bool won=duel_screen(me,n,op,m,H.life,life,foe,H.level);quitting=save;duel_stake[0]=duel_stake[1]=-1;
	/* who goes home with what: the stakes, and what cards did to them */
	char got[100]="",gone[100]="";int ng=0,nl=0;
	if(ante)for(int i=0;i<G.nc;i++){Card*c=&G.c[i];int d=c->odef,h=holder(i);if(h>1)h=c->own0;if(D[d].kw&(K_TOKEN|K_BASIC)||h==c->own0)continue;
		char*b=h?gone:got;int*k=h?&nl:&ng;if(++*k<3){if(*b)strncat(b,", ",99-strlen(b));strncat(b,D[d].name,99-strlen(b));}
		if(!h){if(H.own.n[d]<200)H.own.n[d]++;}else if(H.own.n[d]){H.own.n[d]--;if(H.deck.n[d]>H.own.n[d])H.deck.n[d]=H.own.n[d];}}
	if(ng>2)strncat(got," and more",99-strlen(got));if(nl>2)strncat(gone," and more",99-strlen(gone));
	if(!won&&G.winner==2){say(foe,"A draw. You both go your way.");save();return false;}
	if(won){H.won++;int g=15+power*20+rn(20);H.gold+=g;char b[260];
		if(*got)snprintf(b,260,"You win %s and %d gold.%s%s%s",got,g,*gone?" You lose ":"",gone,*gone?".":"");else snprintf(b,160,"You win %d gold.",g);
		say(foe,b);
		if(castle<0&&H.jobn&&cols>>H.job&1&&!--H.jobn){H.life++;H.gold+=60;snprintf(b,160,"The work for %s is done: 60 gold and 1 more life.",TN[H.jobtown]);say("Well done",b);}
	}else{H.lost++;if(*gone){char b[120];snprintf(b,120,"You lose %s.",gone);say(foe,b);}
		else say(foe,"You are driven off.");}
	save();return won;
}
static int price(int d){
	static const char*top[]={"Black Lotus","Mox ","Ancestral","Time Walk","Timetwister","Sol Ring","Mind Twist","Balance","Wheel of","Demonic Tutor","Braingeyser","Mana Vault",0};
	if(D[d].types&T_L)return D[d].kw&K_BASIC?5:90;
	for(int k=0;top[k];k++)if(!strncmp(D[d].name,top[k],strlen(top[k])))return k<5?400:180;
	int w=def_worth(d);return w*4+w*w/4;}
static void visit(int t){
	char b[160];static const char*it[]={"Buy cards","Sell cards","Edit deck","Ask for work","Leave"};int at=0;
	for(;;){
		wood();title_bar(TN[t]);snprintf(b,160,"Life %d  Gold %d",H.life,H.gold);text(SW-5-(int)strlen(b)*6,3,b,C_INK);
		at=menu("What will you do?",it,5,at);
		if(at<0||at==4){save();return;}
		if(at==0){
			for(;;){int of[13],n=0;uint32_t w=hsh(t,H.won/3,H.seed);for(uint32_t k=0;n<8&&k<400;k++){int d=(int)(hsh((int)k,(int)w,77)%(uint32_t)ND);if(D[d].kw&(K_TOKEN|K_BASIC))continue;of[n++]=d;}
				snprintf(b,160,"%d gold to spend",H.gold);int r=grid(b,of,n,true);if(r<0)break;int d=of[r];snprintf(b,160,"%s costs %d gold. Buy it?",D[d].name,price(d));
				if(H.gold<price(d))say(TN[t],"You don't have the gold for that.");else if(ask(b,d)&&H.own.n[d]<200){H.gold-=price(d);H.own.n[d]++;}}}
		if(at==1)for(;;){static int of[MAXDEF];int n=0;for(int i=0;i<ND;i++)if(H.own.n[i]>H.deck.n[i]&&!(D[i].kw&K_BASIC))of[n++]=i;if(!n){say(TN[t],"Every card you have is in your deck.");break;}
			snprintf(b,160,"%d gold",H.gold);int r=grid(b,of,n,true);if(r<0)break;int d=of[r];snprintf(b,160,"Sell %s for %d gold?",D[d].name,price(d)/2);if(ask(b,d)){H.gold+=price(d)/2;H.own.n[d]--;}}
		if(at==2){Pile all=H.own;deck_builder(&H.deck,&all,"Your deck");}
		if(at==3){if(H.jobn){snprintf(b,160,"First finish the work for %s: beat %d more %s.",TN[H.jobtown],H.jobn,CN[H.job]);say(TN[t],b);}
			else{int c=(int)(hsh(t,H.won,H.seed)%5),n=1+(int)(hsh(t,H.won,3)%2);snprintf(b,160,"Beat %d %s mage%s for us: 60 gold and 1 more life for good. Do it?",n,CN[c],n>1?"s":"");if(ask(b,-1)){H.job=c;H.jobn=n;H.jobtown=t;}}}
	}
}
static void meet(Mob*m){
	m->on=false;const char*n=FOE[m->col][m->tier];char b[96];int fee=20+m->tier*40;snprintf(b,96,"Pay %d gold to pass",fee);const char*it[]={"Duel","Pay to pass"};it[1]=b;
	panel(60,30,200,36);centerh(41,n,C_GOLD);int r=H.gold>=fee?menu("Your way is barred",it,2,0):0;
	if(r==1){H.gold-=fee;return;}
	foe_color=m->col;int cols=1<<m->col;if(m->tier)cols|=1<<((m->col+(rn(2)?1:4))%5);
	fight(n,cols,m->tier,8+m->tier*4+H.level*2,true,-1);foe_color=-1;
}
static void roam(void){
	for(int k=0;k<7;k++){
		Mob*m=&mob[k];int dx=H.x-m->x,dy=H.y-m->y,d=dx*dx+dy*dy;
		if(!m->on){if(rn(90))continue;for(int q=0;q<20;q++){int x=H.x+(rn(2)?1:-1)*(100+rn(160)),y=H.y+(rn(2)?1:-1)*(60+rn(140));if((x-H.x)*(x-H.x)+(y-H.y)*(y-H.y)<14000||!footing(x,y))continue;
			int c=0;for(int z=0;z<5;z++)c+=H.castles>>z&1;m->x=x;m->y=y;m->col=reg[y/16][x/16];m->tier=(rn(10)+c*2+H.won/6)/8;if(m->tier>2)m->tier=2;m->on=true;break;}
			continue;}
		if(d>420*420){m->on=false;continue;}
		int sx=0,sy=0;if(d<90*90){sx=dx>2?1:dx<-2?-1:0;sy=dy>2?1:dy<-2?-1:0;}else{int w=(int)(hsh(k,(m->x>>5)+(m->y>>5),H.seed)%5);if(w<4){sx=DX[w];sy=DY[w];}if(!rn(40)){sx=rn(3)-1;sy=rn(3)-1;}}
		if(footing(m->x+sx,m->y))m->x+=sx;
		if(footing(m->x,m->y+sy))m->y+=sy;
		if(sx)m->dir=sx;
	}
}
static void walk(void){
	int fr=0,face=1,inside=-1;for(int k=0;k<TOWNS;k++)if(town[k].x==H.x/16&&town[k].y==H.y/16)inside=k;
	memset(mob,0,sizeof mob);
	for(;;){
		int held=0;draw_world(fr,face);
		if(inside>=0){int w=headw(TN[inside])+24;panel((SW-w)/2,204,w,21);centerh(208,TN[inside],C_GOLD);}
		keys(inside>=0?"A Enter  X Map  START Menu":"X Map  Y Deck  START Menu");int k=key();held=pf_keys();fr++;
		int sp=2,dx=held&B_LEFT?-1:held&B_RIGHT?1:0,dy=held&B_UP?-1:held&B_DOWN?1:0;if(!road[H.y/16][H.x/16]&&(map[H.y/16][H.x/16]==SWAMP||map[H.y/16][H.x/16]==HILL))sp=fr&1?2:1;
		if(dx)face=dx;
		while(sp-->0){if(dx&&footing(H.x+dx,H.y))H.x+=dx;if(dy&&footing(H.x,H.y+dy))H.y+=dy;}
		if(dx||dy)roam();                      /* the world waits while you stand */
		if(k&B_X)overview();
		if(k&B_Y)deck_builder(&H.deck,&H.own,"Your deck");
		if(k&B_START){const char*it[]={"Go on","Save","Large card in duels","Save and leave"};int r=menu("Shandalar",it,4,0);if(r==1){save();say("Saved","Your adventure is safe.");}if(r==2){opt_big=!opt_big;say("Large card",opt_big?"On: the chosen card is shown beside the table.":"Off.");}if(r==3){save();return;}}
		int was=inside;inside=-1;for(int t=0;t<TOWNS;t++)if(town[t].x==H.x/16&&town[t].y==H.y/16)inside=t;
		if(inside>=0&&was!=inside)fr=0;
		if(inside>=0&&k&B_A){visit(inside);continue;}
		for(int c=0;c<5;c++)if(cas[c].x==H.x/16&&cas[c].y==H.y/16&&!(H.castles>>c&1)){
			char b[160];snprintf(b,160,"The castle of the %s. Challenge its master?",LORD[c]);
			foe_color=c;bool won=ask(b,-1)&&fight(LORD[c],1<<c|1<<(c+1)%5,3,24+H.level*4,false,c);foe_color=-1;if(won){H.castles|=1<<c;H.life+=2;say(LORD[c],"The castle falls. You have 2 more life for good.");save();
				if(H.castles==31&&!H.done){say("Arzakon","The seals are broken and Arzakon steps into Shandalar. Only you stand in the way.");
					if(fight("Arzakon",31,3,40+H.level*10,false,9)){H.done=true;H.castles=31;save();wood();centerh(80,"Shandalar is free",C_GOLD);center(104,"You are its greatest mage.",C_INK);snprintf(b,160,"%d duels won, %d lost",H.won,H.lost);center(124,b,C_DIM);keys("A Go on");for(;;){int q=key();if(q&B_A)break;}}
					else{H.castles&=~(1<<c);save();say("Arzakon","Arzakon withdraws, for now. One castle rises again.");}}}
			H.y=H.y/16*16+20;if(!footing(H.x,H.y)){H.y-=24;if(!footing(H.x,H.y)){H.y+=12;H.x+=16;if(!footing(H.x,H.y))H.x-=32;}}
			break;}
		if(inside<0)for(int q=0;q<7;q++)if(mob[q].on){int ax=mob[q].x-H.x,ay=mob[q].y-H.y;if(ax*ax+ay*ay<130){meet(&mob[q]);break;}}
	}
}
void world_menu(void){
	bool have=load();const char*it[]={"Go on","New adventure"};int r=have?menu("Shandalar",it,2,0):1;if(r<0)return;
	if(r==1){
		static const char*cn[]={"White","Blue","Black","Red","Green"},*lv[]={"Easy","Normal","Hard"};int c=menu("Your color",cn,5,4);if(c<0)return;int l=menu("How hard?",lv,3,1);if(l<0)return;
		if(have&&!ask("This replaces your saved adventure. Go on?",-1))return;
		memset(&H,0,sizeof H);H.seed=rnd();H.level=l;H.life=l==0?14:l==1?12:10;H.gold=l==0?250:l==1?180:120;H.on=true;make_map();
		H.x=town[0].x*16+8;H.y=town[0].y*16+8;int d[80],n=deck_make(1<<c|1<<(c+1)%5,40,1,d);for(int k=0;k<n;k++){H.own.n[d[k]]++;H.deck.n[d[k]]++;}
		int o[80];n=deck_make(1<<c,40,1,o);for(int k=0;k<n;k++)if(k%4==0&&!(D[o[k]].types&T_L))H.own.n[o[k]]++;
		free_lands();save();say("Shandalar","Five castles hold this land. Walk, duel for cards, make your deck strong, and take them all.");
	}
	quitting=save;walk();quitting=0;
}
