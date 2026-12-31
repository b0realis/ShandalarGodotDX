/* The duel on the screen: the whole table, the hand always open, a question box when the game asks. */
#include <stdlib.h>
#include "ui.h"
#include <stdio.h>
#include <string.h>
typedef struct{int16_t id,x,y,w,h;uint8_t row,n;bool tight;}Spot;
enum{R_HAND,R_MYLAND,R_MYCRE,R_OPCRE,R_OPLAND};
static Spot sp[260];static int ns,cur=-1;static List*legal;static char msg[96];static bool fast,concede;
static List picked;static int note_t,mc[2],aim_src=-1;
static bool has(List*l,int i){for(int k=0;k<l->n;k++)if(l->c[k]==i)return true;return false;}
static int tw(void){return opt_big?182:SW;}
static bool plain(int i){for(int k=0;k<G.bf.n;k++)if(G.c[G.bf.c[k]].host==i)return false;return true;}
static void row(int p,bool cre,int y,int r){
	static int id[MAXC],cnt[MAXC];int n=0;
	for(int k=0;k<G.bf.n;k++){
		int i=G.bf.c[k];Card*c=&G.c[i];if(c->ctl!=p||((c->types&T_C)!=0)!=cre)continue;
		if(!cre&&c->host>=0&&G.c[c->host].zone==Z_BF)continue;               /* shown on its host */
		int j=n;if(!cre&&plain(i)&&!has(&picked,i))for(int q=0;q<n;q++)if(G.c[id[q]].def==c->def&&G.c[id[q]].tapped==c->tapped&&plain(id[q])&&cnt[q]){j=q;break;}
		if(j<n)cnt[j]++;else{id[n]=i;cnt[n++]=1;}
	}
	int w=cre?44:28,step=w+3,room=tw()-6;if(n>1&&n*step>room)step=(room-w)/(n-1);
	for(int k=0;k<n&&ns<255;k++)sp[ns++]=(Spot){(int16_t)id[k],(int16_t)(4+k*step),(int16_t)y,(int16_t)w,(int16_t)(cre?30:20),(uint8_t)r,(uint8_t)cnt[k],n>1&&step<w&&k<n-1};
}
static void lay(void){
	int was=cur>=0&&cur<ns?sp[cur].id:-1,wr=cur>=0&&cur<ns?sp[cur].row:0,wx=cur>=0&&cur<ns?sp[cur].x:0;ns=0;
	int n=G.hand[0].n,step=47,room=tw()-6;if(n>1&&n*step>room)step=(room-44)/(n-1);
	for(int k=0;k<n;k++)sp[ns++]=(Spot){G.hand[0].c[k],(int16_t)(4+k*step),178,44,30,R_HAND,1,false};
	row(0,false,141,R_MYLAND);row(0,true,106,R_MYCRE);row(1,true,50,R_OPCRE);row(1,false,18,R_OPLAND);
	cur=-1;for(int k=0;k<ns;k++)if(sp[k].id==was)cur=k;
	if(cur<0){int b=99999;for(int k=0;k<ns;k++){int d=(sp[k].row!=wr)*2000+(sp[k].x>wx?sp[k].x-wx:wx-sp[k].x);if(d<b){b=d;cur=k;}}}
}
static void bar(int p,int y,uint32_t col){
	char b[64];int w=tw();(void)col;stone(0,y,w,13,MATC[mc[p]],1);snprintf(b,64,"%d",G.life[p]);
	static const char*h=".x.x.xxxxxxxxxx.xxx...x..";for(int j=0;j<5;j++)for(int i=0;i<5;i++)if(h[j*5+i]=='x')scr[(y+4+j)*SW+4+i]=C_RED;
	int x=texth(12,y+1,b,0xffe840)+5;x=textn(x,y+2,opt_big?54:120,p?G.name[1]:"You",G.turn==p?0xffe840:0xffffff)+6;
	snprintf(b,64,opt_big?"H%d L%d G%d":"Hand %d  Lib %d  Grave %d",G.hand[p].n,G.lib[p].n,G.gy[p].n);x=text(x,y+2,b,0xe8e0d0);
	if(G.poison[p]){snprintf(b,64,opt_big?" P%d":"  Poison %d",G.poison[p]);text(x,y+2,b,C_GREEN);}
	int q=w-9;for(int c=5;c>=0;c--)for(int k=0;k<G.pool[p][c]&&k<8;k++){pip(q,y+3,c<5?"WUBRG"[c]:'1');q-=8;}
}
static void draw_spot(int k,bool dimmed){
	Spot*s=&sp[k];Card*c=&G.c[s->id];int x=s->x,y=s->y-(c->atk?(c->ctl?-5:5):0);bool on=c->zone==Z_BF;
	uint32_t edge=0x0c0a0e;if(has(&picked,s->id))edge=C_RED;else if(legal&&has(legal,s->id))edge=C_GREEN;
	if(k==cur)edge=C_GOLD;
	rect(x-1,y-1,s->w+2,s->h+2,edge);
	if(s->w==44){tile(c->def,x,y);if(on&&c->tapped)art(c->def,x+2,y+2,false,1);}
	else{rect(x,y,28,20,frame_col(c->def));static uint32_t t[40*26];(void)t;
		/* the middle of the small picture */
		uint32_t save[30][44];for(int j=0;j<30;j++)for(int i=0;i<44;i++)save[j][i]=scr[(200+j)*SW+i];
		art(c->def,0,200,false,c->tapped);uint32_t cut[18][26];for(int j=0;j<18;j++)for(int i=0;i<26;i++)cut[j][i]=scr[(204+j)*SW+7+i];
		for(int j=0;j<30;j++)for(int i=0;i<44;i++)scr[(200+j)*SW+i]=save[j][i];
		for(int j=0;j<18;j++)for(int i=0;i<26;i++)if(x+1+i<SW)scr[(y+1+j)*SW+x+1+i]=cut[j][i];}
	char b[16];
	if(on&&c->types&T_C&&c->sick&&!c->tapped&&s->w==44)swirl(x+6,y+3);
	if(on&&c->types&T_C){snprintf(b,16,"%d/%d",c->p,c->t-c->dmg);int w=(int)strlen(b)*6+2,q=s->tight?x+1:x+s->w-w-1;rect(q,y+s->h-11,w,10,0x180e14);text(q+1,y+s->h-11,b,c->dmg?C_RED:c->sick&&c->ctl==G.turn?C_DIM:0xffffff);}
	if(s->n>1){snprintf(b,16,"%d",s->n);int w=(int)strlen(b)*6+2;rect(x+s->w-w,y+s->h-10,w,10,0x180e14);text(x+s->w-w+1,y+s->h-10,b,C_GOLD);}
	if(on&&c->tapped){int q=s->w==44?y+1:y+s->h-10;static const uint8_t t[9]={0x38,0x44,0x82,0x82,0x80,0x95,0x4e,0x3c,0x08};rect(x+1,q,9,9,0x180e14);for(int j=0;j<9;j++)for(int i=0;i<8;i++)if(t[j]>>i&1)rect(x+1+i,q+j,1,1,C_GOLD);}
	int au=0;if(on)for(int q=0;q<G.bf.n;q++)if(G.c[G.bf.c[q]].host==s->id){rect(x+11+au*6,y+2,5,5,0x0c0a0e);rect(x+12+au*6,y+3,3,3,G.c[G.bf.c[q]].ctl==c->ctl?C_GREEN:C_RED);au++;}
	if(on&&c->regen){rect(x+s->w-8,y+2,6,6,C_BG);rect(x+s->w-7,y+3,4,4,0x80e0ff);}
	if(on&&c->ctr>0){rect(x+s->w-8,y+9,6,6,C_BG);rect(x+s->w-7,y+10,4,4,C_GOLD);}
	if(!on&&s->id>=0){int cw=(int)strlen(D[c->def].cost)*8;rect(x+44-cw-1,y+1,cw+1,8,0x0c0a0e);cost_draw(x+44,y+1,D[c->def].cost);}
	if(dimmed)for(int j=0;j<s->h;j++)for(int i=0;i<s->w&&x+i<SW;i++)scr[(y+j)*SW+x+i]=scr[(y+j)*SW+x+i]>>1&0x7f7f7f;
}
static void paint(const char*help){
	lay();int w=tw();
	static uint32_t bk[SW*SH];static int was=-1;int now=mc[0]*10+mc[1]*2+opt_big+1;      /* the two stone tables, drawn once */
	if(was!=now){was=now;rect(0,0,SW,SH,0x08080c);mat(0,13,w,79,mc[1],MATC[mc[1]]);mat(0,103,w,60,mc[0],MATC[mc[0]]);stone(0,176,w,36,0x241c20,0);memcpy(bk,scr,sizeof bk);}
	memcpy(scr,bk,sizeof bk);bar(1,0,C_OPP);bar(0,163,C_ME);
	/* the strip of the phases: gold signs in their turn, blue in yours */
	rect(0,92,w,11,0x08080c);static const char*ph[]={"Upkeep","Draw","Main","Attack","Block","Main 2","End"};
	static const uint8_t ic[7][9]={{0x3e,0x41,0x40,0x40,0x44,0x4e,0x5f,0x44,0x38},{0x20,0x34,0x36,0x36,0x36,0x7f,0x7f,0x3e,0x1c},{0x1c,0x38,0x70,0x70,0x70,0x70,0x70,0x38,0x1c},{0x08,0x1c,0x1c,0x1c,0x1c,0x1c,0x7f,0x08,0x1c},{0x7f,0x77,0x77,0x41,0x77,0x77,0x36,0x1c,0x08},{0x1c,0x0e,0x07,0x07,0x07,0x07,0x07,0x0e,0x1c},{0x7f,0x41,0x22,0x14,0x08,0x14,0x2a,0x5d,0x7f}};
	int st_=opt_big?18:36,px_=4;for(int i=0;i<7;i++){bool on=i==G.phase;uint32_t c=G.turn?0xd09030:0x4890d0;int cw=on?opt_big?64:84:st_;if(on){stone(px_-2,92,cw-2,11,G.turn?0xf0c860:0xa8d8f8,1);c=0x181008;text(px_+12,93,ph[i],c);}for(int j=0;j<9;j++)for(int q=0;q<8;q++)if(ic[i][j]>>q&1)rect(px_+q+(on?1:(cw-8)/2),93+j,1,1,c);px_+=cw;}
	for(int k=0;k<ns;k++)if(k!=cur)draw_spot(k,false);
	for(int k=0;k<G.bf.n;k++){int b=G.bf.c[k],a=G.c[b].blk;if(a<0)continue;int x0=-1,x1=-1,y0=0,y1=0;for(int q=0;q<ns;q++){if(sp[q].id==b){x0=sp[q].x+22;y0=sp[q].y;}if(sp[q].id==a){x1=sp[q].x+22;y1=sp[q].y;}}
		if(x0<0||x1<0)continue;
		int ya=y0<y1?y0+30:y1+30,yb=y0<y1?y1:y0,xa=y0<y1?x0:x1,xb=y0<y1?x1:x0,my=97;rect(xa,ya,2,my-ya,C_GOLD);rect(xa<xb?xa:xb,my,(xa<xb?xb-xa:xa-xb)+2,2,C_GOLD);rect(xb,my,2,yb-my,C_GOLD);}
	if(cur>=0)draw_spot(cur,false);
	if(aim_src>=0&&cur>=0){Spot*b=&sp[cur];int x1=b->x+b->w/2,y1=b->y+b->h/2;for(int k=0;k<ns;k++)if(sp[k].id==aim_src&&k!=cur&&legal&&has(legal,b->id)){int x0=sp[k].x+sp[k].w/2,y0=sp[k].y+sp[k].h/2,n=abs(x1-x0)>abs(y1-y0)?abs(x1-x0):abs(y1-y0);for(int i=0;i<=n&&n;i++)rect(x0+(x1-x0)*i/n,y0+(y1-y0)*i/n,1,1,0xffe840);}
		if(legal&&has(legal,b->id))bullseye(x1,y1);}
	/* the line under the hand: the chosen card, or what just happened */
	rect(0,212,w,15,0x0c0a10);
	if(note_t>0){note_t--;textn(4,214,w-6,msg,C_GOLD);}
	else if(cur>=0){Def*d=DF(sp[cur].id);int x=textn(4,214,opt_big?178:140,d->name,C_INK);if(!opt_big){char b[300];void rules(int,char*,size_t);rules(d-D,b,sizeof b);textn(x+8,214,SW-x-12,b,C_DIM);}}
	if(opt_big){rect(w,0,SW-w,228,0x0c0a10);rect(w,0,1,228,C_LINE);int d=cur>=0?G.c[sp[cur].id].def:-1;char b[16];if(d>=0){Card*c=&G.c[sp[cur].id];snprintf(b,16,"%d/%d",c->p,c->t-c->dmg);card(d,183,6,216,c->zone==Z_BF&&c->types&T_C?b:0);}}
	if(G.ns&&!legal){Item*s=&G.st[G.ns-1];char b[80];snprintf(b,80,"%s: %s",s->p?G.name[1]:"You",D[s->def].name);int bw=(int)strlen(b)*6+14;if(bw>w-8)bw=w-8;int bx=(w-bw)/2;panel(bx,86,bw,20);textn(bx+7,91,bw-10,b,C_INK);}
	keys(help);
}
static void nav(int k){
	if(cur<0||!ns)return;Spot*s=&sp[cur];int b=-1,bd=99999;
	#define OK(q) (!legal||has(legal,sp[q].id))
	if(k&(B_LEFT|B_RIGHT)){int dir=k&B_LEFT?-1:1;for(int q=0;q<ns;q++){int d=(sp[q].x-s->x)*dir;if(q!=cur&&sp[q].row==s->row&&OK(q)&&d>0&&d<bd){bd=d;b=q;}}}
	else{int dir=k&(B_UP|B_L)?1:-1;for(int q=0;q<ns;q++){int r=(sp[q].row-s->row)*dir;if(r<=0||!OK(q))continue;int d=r*1000+(sp[q].x>s->x?sp[q].x-s->x:s->x-sp[q].x);if(d<bd){bd=d;b=q;}}}
	if(b>=0)cur=b;
}
static void look_at(void){if(cur<0)return;Card*c=&G.c[sp[cur].id];char b[16];snprintf(b,16,"%d/%d",c->p,c->t-c->dmg);read_card(c->def,c->zone==Z_BF&&c->types&T_C?b:0);
	for(int k=0;k<G.bf.n;k++)if(G.c[G.bf.c[k]].host==sp[cur].id&&c->zone==Z_BF)read_card(G.c[G.bf.c[k]].def,0);}
static void pause_(void){
	const char*it[]={"Go on",opt_big?"Large card: on":"Large card: off",fast?"Computer: fast":"Computer: normal","Your graveyard","Their graveyard","Give up"};
	for(int at=0;;){it[1]=opt_big?"Large card: on":"Large card: off";it[2]=fast?"Computer: fast":"Computer: normal";at=menu("Duel",it,6,at);
		if(at==1){opt_big=!opt_big;paint("A Choose  B Back");}else if(at==2)fast=!fast;
		else if(at==3||at==4){static int d[MAXC];List*l=&G.gy[at-3];for(int k=0;k<l->n;k++)d[k]=G.c[l->c[l->n-1-k]].def;if(l->n)grid(at==3?"Your graveyard":"Their graveyard",d,l->n,true);}
		else if(at==5){if(ask("Give up this duel?",-1)){concede=true;return;}}else return;}
}
static bool common(int k){
	if(k&(B_UP|B_DOWN|B_LEFT|B_RIGHT|B_L|B_R))nav(k&(B_UP|B_DOWN|B_LEFT|B_RIGHT|B_L)?k:B_DOWN);
	if(k&B_X)look_at();
	if(k&B_SEL)opt_big=!opt_big;
	if(k&B_START)pause_();
	return concede;
}
/* C's question box: what is asked, the card that asks, players as buttons */
static int target(int src,List*l,const char*what){
	bool pl[2]={has(l,PL(0)),has(l,PL(1))};int st=-1;static List onb;onb.n=0;bool gy=false;
	for(int k=0;k<l->n;k++){int t=l->c[k];if(ISST(t)&&st<0)st=t;if(t<1000){if(G.c[t].zone==Z_BF)onb.c[onb.n++]=(int16_t)t;else gy=true;}}
	if(gy){static int d[MAXC];for(int k=0;k<l->n;k++)d[k]=G.c[l->c[k]].def;int r=grid(what,d,l->n,true);return r<0?-1:l->c[r];}
	int b=onb.n?-1:0;legal=&onb;lay();
	const char*bn[3];int bt[3],nb=0;if(st>=0){bn[nb]=D[G.st[st-2000].def].name;bt[nb++]=st;}
	if(pl[1]){bn[nb]=G.name[1];bt[nb++]=PL(1);}if(pl[0]){bn[nb]="You";bt[nb++]=PL(0);}
	if(onb.n){int fb=-1;for(int k=0;k<ns;k++)if(has(&onb,sp[k].id)){if(fb<0||G.c[sp[k].id].ctl>G.c[sp[fb].id].ctl)fb=k;}cur=fb;if(fb<0)b=0;}
	if(b>=0&&!nb){legal=0;return -1;}
	int r=-2,keepcur=cur;aim_src=src;
	while(r==-2){
		if(b<0)keepcur=cur;
		aim_src=b<0?src:-1;
		paint("A Choose  X Read  B Cancel");
		if(b>=0){Spot*s=keepcur>=0&&keepcur<ns?&sp[keepcur]:0;(void)s;}
		int w=tw();panel(2,166,w-4,60);textn(10,171,w-62,D[G.c[src].def].name,C_GOLD);textn(10,183,w-62,what,C_INK);if(!opt_big)tile(G.c[src].def,w-52,172);
		int x=10;for(int i=0;i<nb;i++){int bw=(int)strlen(bn[i])*6+10;if(bw>w/2)bw=w/2;rect(x,202,bw,15,i==b?C_GOLD:0x403848);textn(x+5,205,bw-6,bn[i],i==b?0x201408:C_INK);x+=bw+6;}
		if(cur>=0&&b<0)textn(x+2,205,w-x-8,D[G.c[sp[cur].id].def].name,C_INK);
		int k=key();
		if(k&B_A)r=b>=0?bt[b]:cur>=0&&has(&onb,sp[cur].id)?sp[cur].id:-2;
		else if(k&B_B)r=-1;
		else if(k&B_X){if(b<0)look_at();}
		else if(k&B_SEL)opt_big=!opt_big;
		else if(b>=0){if(k&B_LEFT&&b>0)b--;if(k&B_RIGHT&&b<nb-1)b++;if(k&(B_UP|B_L)&&onb.n)b=-1;}
		else if(k&15||k&(B_L|B_R)){int o=cur;nav(k&15?k:k&B_L?B_UP:B_DOWN);if(cur==o&&k&(B_DOWN|B_R)&&nb)b=0;}
		else if(k&B_Y&&nb)b=b<0?0:-1;
	}
	legal=0;aim_src=-1;return r;
}
static const char*what(Eff*e,Def*d){
	if(d&&d->aura)return "Enchant what?";
	switch(e->op){case O_dmg:case O_psi:case O_artil:case O_drain:case O_disint:return "Damage what?";case O_destroy:case O_bury:return "Destroy what?";case O_counter:case O_sink:case O_spellblast:return "Counter what?";default:return "Choose a target";}
}
/* one of several abilities, in a few words */
static void does(Eff*e,char*o,size_t n){
	static const struct{uint16_t op;const char*w;}V[]={{O_mana,"add mana"},{O_manax,"add mana"},{O_dmg,"damage"},{O_draw,"draw"},{O_destroy,"destroy"},{O_untap,"untap"},{O_tap,"tap it"},{O_regen,"regenerate"},{O_prevent,"prevent"},{O_cop,"prevent"},{O_bounce,"return it"},{O_ctr,"add a counter"},{O_unctr,"remove one"},{O_token,"make one"},{O_wind,"wind it up"},{O_become,"animate"},{O_life,"gain life"},{O_save,"save it"},{O_redir,"take it yourself"},{O_noreg,"no regeneration"},{O_kpump,"power"},{O_vault,"lay a card"},{O_vaultget,"take all"},{O_prism,"new color"}};
	char b[64];snprintf(b,64,"%s%s%s%s: ",e->cost,*e->cost&&e->tap?", ":"",e->tap?"tap":"",e->sac?*e->cost||e->tap?", give up":"give up":"");if(!strcmp(b,": "))strcpy(b,e->ctr?"-1 counter: ":"0: ");
	const char*w="use it";for(size_t k=0;k<sizeof V/sizeof*V;k++)if(V[k].op==e->op)w=V[k].w;
	char c[40];if(e->op==O_pump){snprintf(c,40,"%+d/%+d",e->n,e->n2);w=c;}
	if(e->op==O_gain){w=e->arg&KW(nowalk)?"no landwalk":e->arg&KW(nofirst)?"no first strike":e->arg&K_FLY?"flying":e->arg&K_FIRST?"first strike":e->arg&KW(noband)?"no banding":e->wk?"landwalk":e->pr?"protection":w;}
	snprintf(o,n,"%s%s",b,w);
}
static bool fill(int i,int k,Act*a){          /* X and the target; false: called off */
	Def*d=DF(i);Eff*e=k<0?spell_eff(i):abil(i,k);char c[40];cost_of(0,i,k,c);a->x=0;a->tgt=-1;
	if(strchr(c,'X')){int m=max_x(0,c,-1,HT(d,blackx));int x=number("X is",m);if(x<0)return false;a->x=(int16_t)x;}
	if((k<0&&d->aura)||needs_target(e)){static List l;targets(0,i,k<0&&d->aura?0:e,a->x,&l);if(!l.n){snprintf(msg,sizeof msg,"No target for that");note_t=40;return false;}
		int t=target(i,&l,what(e,k<0?d:0));if(t<0)return false;a->tgt=(int16_t)t;}
	return true;
}
static bool wants(void){                      /* does this moment need the player? */
	if(G.turn==0&&!G.ns&&(G.phase==P_MAIN1||G.phase==P_MAIN2))return true;
	if(G.ns&&G.st[G.ns-1].p==0)return false;
	if(!playable(0,0))return false;
	return G.ns||G.phase==P_ATTACK||G.phase==P_BLOCK||(G.phase==P_END&&G.turn==1);
}
static Act h_act(int p){
	Act a={A_PASS,0,-1,0,-1};if(concede){a.kind=A_CONCEDE;return a;}
	if(!wants())return a;
	static List ok;
	for(;;){
		playable(p,&ok);legal=0;
		bool mine=G.turn==0&&!G.ns&&(G.phase==P_MAIN1||G.phase==P_MAIN2);
		paint(mine?G.phase==P_MAIN1?"A Play  X Read  Y Attack  START Menu":"A Play  X Read  Y End turn  START Menu":G.ns?"A Respond  X Read  Y Let it happen":"A Play  X Read  Y Go on");
		for(int k=0;k<ns;k++)if(has(&ok,sp[k].id)&&k!=cur){Spot*s=&sp[k];int y=s->y-(G.c[s->id].atk?(G.c[s->id].ctl?-5:5):0);frame(s->x-1,y-1,s->w+2,s->h+2,C_GREEN);}
		int k=key();if(common(k)){a.kind=A_CONCEDE;return a;}
		if(k&B_Y)return a;
		if(!(k&B_A)||cur<0)continue;
		int i=sp[cur].id;Card*c=&G.c[i];
		if(c->zone==Z_HAND){
			if(!can_play(0,i)){snprintf(msg,sizeof msg,"%s",DF(i)->types&T_L&&G.landplays[0]?"One land each turn":!(DF(i)->types&T_I)&&!mine?"Only in your main phase":"You can't play that now");note_t=40;continue;}
			a.kind=A_PLAY;a.card=(int16_t)i;if(fill(i,-1,&a))return a;
			a.kind=A_PASS;continue;
		}
		int us[8],n=0;for(int q=0;q<nabil(i);q++)if(can_use(0,i,q))us[n++]=q;
		int aur[8];const char*it[8];int src[8];char lab[8][40];int m=0;
		for(int q=0;q<n&&m<8;q++){src[m]=i;aur[m]=us[q];snprintf(lab[m],40,"%s",DF(i)->text);it[m]=lab[m];m++;}
		for(int z=0;z<G.bf.n;z++){int j=G.bf.c[z];if(G.c[j].host==i&&G.c[j].ctl==0)for(int q=0;q<nabil(j)&&m<8;q++)if(can_use(0,j,q)){src[m]=j;aur[m]=q;snprintf(lab[m],40,"%s",D[G.c[j].def].name);it[m]=lab[m];m++;}}
		if(!m){if(G.channel[0]&&ask("Pay 1 life for 1 mana?",-1)){a.kind=A_AB;a.card=-1;return a;}snprintf(msg,sizeof msg,"Nothing to use there now");note_t=40;continue;}
		if(n>1)for(int q=0;q<n;q++){Eff*e=abil(i,us[q]);does(e,lab[q],40);}
		int w=m>1?menu(D[c->def].name,it,m,0):0;if(w<0)continue;
		a.kind=A_AB;a.card=(int16_t)src[w];a.ab=(int8_t)aur[w];if(fill(src[w],aur[w],&a))return a;
		a.kind=A_PASS;
	}
}
static void h_attack(int p,List*out){
	(void)p;static List can;can.n=0;picked.n=0;for(int k=0;k<G.bf.n;k++)if(can_attack(G.bf.c[k]))can.c[can.n++]=G.bf.c[k];
	if(concede||!can.n)return;
	legal=&can;lay();for(int k=0;k<ns;k++)if(has(&can,sp[k].id)){cur=k;break;}
	for(;;){
		legal=&can;paint("A Attack with it  X Read  Y Done  B None");
		int k=key();if(common(k))break;
		if(k&B_A&&cur>=0&&has(&can,sp[cur].id)){int i=sp[cur].id;if(has(&picked,i)){int n=0;for(int q=0;q<picked.n;q++)if(picked.c[q]!=i)picked.c[n++]=picked.c[q];picked.n=(int16_t)n;}else picked.c[picked.n++]=(int16_t)i;}
		if(k&B_B){picked.n=0;break;}
		if(k&B_Y)break;
	}
	*out=picked;picked.n=0;legal=0;
}
static void h_block(int p){
	static List can,at;can.n=0;if(concede)return;
	for(int k=0;k<G.bf.n;k++){int b=G.bf.c[k];if(G.c[b].ctl!=p)continue;for(int q=0;q<G.bf.n;q++)if(G.c[G.bf.c[q]].atk&&can_block(b,G.bf.c[q])){can.c[can.n++]=(int16_t)b;break;}}
	if(!can.n)return;
	legal=&can;lay();for(int k=0;k<ns;k++)if(has(&can,sp[k].id)){cur=k;break;}
	for(;;){
		legal=&can;paint("A Block with it  X Read  Y Done");int k=key();if(common(k))break;
		if(k&B_A&&cur>=0&&has(&can,sp[cur].id)){
			int b=sp[cur].id;bool more=HT(DF(b),two)&&G.c[b].blk>=0&&G.c[b].blk2<0;if(G.c[b].blk>=0&&!more){G.c[b].blk=G.c[b].blk2=-1;continue;}
			at.n=0;for(int q=0;q<G.bf.n;q++)if(G.c[G.bf.c[q]].atk&&G.bf.c[q]!=G.c[b].blk&&can_block(b,G.bf.c[q]))at.c[at.n++]=G.bf.c[q];
			if(!at.n){G.c[b].blk=G.c[b].blk2=-1;continue;}
			int t=at.n==1&&!more?at.c[0]:target(b,&at,"Block which attacker?");if(t>=0){if(more)G.c[b].blk2=(int16_t)t;else G.c[b].blk=(int16_t)t;}else if(more)G.c[b].blk=-1;
			legal=&can;lay();for(int q=0;q<ns;q++)if(sp[q].id==b)cur=q;
		}
		if(k&B_Y)break;
	}
	legal=0;
}
static int h_pick(int p,const char*w,List*l,bool opt){
	(void)p;if(concede)return l->n?l->c[0]:-1;static int d[MAXC];static List o;o=*l;
	if(!strncmp(w,"Take",4))for(int a=1;a<o.n;a++)for(int b=a;b>0&&strcmp(D[G.c[o.c[b]].def].name,D[G.c[o.c[b-1]].def].name)<0;b--){int16_t t=o.c[b];o.c[b]=o.c[b-1];o.c[b-1]=t;}
	for(int k=0;k<o.n;k++)d[k]=G.c[o.c[k]].def;
	int r=grid(w,d,o.n,opt);return r<0?(opt?-1:o.c[0]):o.c[r];
}
static bool h_yes(int p,const char*w,int i){(void)p;if(concede)return false;paint("");return ask(w,i>=0?G.c[i].def:-1);}
static int h_color(int p,const char*w){(void)p;static const char*n[]={"White: Plains","Blue: Island","Black: Swamp","Red: Mountain","Green: Forest"};int r=concede?0:menu(w,n,5,0);return r<0?0:r;}
static int h_aim(int p,int src,Eff*e,int x,List*l,bool opt){
	(void)p;(void)x;if(concede||!l->n)return opt||!l->n?-1:l->c[0];static List o;o=*l;
	char q[64];snprintf(q,64,"%s",what(e,0));int t=target(src,&o,q);while(t<0&&!opt&&!concede){t=target(src,&o,"You must choose one");if(t<0)t=o.c[0];}return t;
}
static int h_num(int p,const char*w,int max,int i){(void)p;(void)i;if(concede)return 0;paint("");int n=number(w,max);return n<0?0:n;}
static int by_name(const void*a,const void*b){return strcmp(D[*(const int*)a].name,D[*(const int*)b].name);}
static int h_name(int p,const char*w){(void)p;if(concede)return 0;static int d[MAXDEF];int n=0;for(int k=0;k<ND;k++)if(!(D[k].kw&K_TOKEN))d[n++]=k;qsort(d,(size_t)n,sizeof*d,by_name);int r=grid(w,d,n,false);return d[r<0?0:r];}
static Agent HUMAN={h_act,h_attack,h_block,h_pick,h_yes,h_color,h_aim,h_num,h_name};
static void note(const char*s,int t){snprintf(msg,sizeof msg,"%s",s);note_t=t;}
static void event(int e,int a,int b,const char*s){
	if(concede)return;char t[96];int slow=fast?14:36;
	switch(e){
	case EV_TURN:if(a)note("Their turn",30);else note("Your turn",40);paint("");hold(fast?4:16);break;
	case EV_CAST:case EV_ABILITY:{
		int p=G.ns&&b!=-1?G.st[G.ns-1].p:G.c[a].ctl;if(G.ns&&G.st[G.ns-1].card==a)p=G.st[G.ns-1].p;if(!p)break;
		if(D[G.c[a].def].types&T_L&&e==EV_CAST){paint("");hold(fast?4:12);break;}
		const char*on="";if(b>=0)on=ISPL(b)?(b==PL(0)?"you":G.name[1]):ISST(b)?D[G.st[b-2000].def].name:D[G.c[b].def].name;
		paint("A Go on");panel(6,40,148,64);textn(14,48,132,G.name[1],C_RED);text(14,60,e==EV_CAST?"casts":"uses",C_DIM);textn(14,71,132,D[G.c[a].def].name,C_INK);if(*on){char q[64];snprintf(q,64,"on %s",on);textn(14,84,132,q,C_GOLD);}
		card(G.c[a].def,178,8,214,0);hold(slow*2);break;}
	case EV_DAMAGE:if(ISPL(a)){if(a==PL(0))snprintf(t,96,"You take %d damage",b);else snprintf(t,96,"%s takes %d damage",G.name[1],b);note(t,40);
			paint("");int y=a==PL(0)?163:0;for(int q=0;q<13*SW;q++)if(q%SW<tw())scr[y*SW+q]=~scr[y*SW+q]&0xffffff;hold(fast?3:8);paint("");hold(fast?3:10);}
		else{for(int k=0;k<ns;k++)if(sp[k].id==a){paint("");Spot*q=&sp[k];for(int j=0;j<q->h;j++)for(int i=0;i<q->w&&q->x+i<SW;i++)scr[(q->y+j)*SW+q->x+i]^=0xff6060;hold(fast?2:6);break;}}break;
	case EV_DIE:snprintf(t,96,"%s is destroyed",D[G.c[a].def].name);note(t,40);paint("");hold(fast?4:14);break;
	case EV_SAY:if(a>=0)snprintf(t,96,"%s: %s",D[G.c[a].def].name,s);else snprintf(t,96,"%s",s);note(t,40);paint("");hold(fast?4:14);break;
	case EV_PHASE:if(a==P_ATTACK||a==P_BLOCK)break;paint("");hold(1);break;
	case EV_ATTACK:if(G.turn){snprintf(t,96,"%s attacks",D[G.c[a].def].name);note(t,30);paint("");hold(fast?5:16);}break;
	case EV_BLOCK:if(!G.turn){snprintf(t,96,"%s blocks",D[G.c[a].def].name);note(t,30);paint("");hold(fast?5:16);}break;
	case EV_LOOK:if(b==0){static int d[MAXC];List*l=&G.hand[a];for(int k=0;k<l->n;k++)d[k]=G.c[l->c[k]].def;if(l->n)grid("Their hand",d,l->n,true);}break;
	case EV_TOP:if(b<0)break;paint("A Go on");panel(6,40,148,40);textn(14,48,132,a?G.name[1]:"You",C_GOLD);textn(14,61,132,D[G.c[b].def].name,C_INK);card(G.c[b].def,178,8,214,0);hold(slow*2);break;
	default:break;}
}
int foe_color=-1;
bool duel_screen(const int*m,int nm,const int*o,int no,int lm,int lo,const char*foe,int skill){
	G.a[0]=&HUMAN;G.a[1]=&AI;ai_skill[1]=skill;G.ev=event;G.name[0]="You";G.name[1]=foe;concede=false;cur=-1;ns=0;legal=0;picked.n=0;note_t=0;
	for(int p=0;p<2;p++){int n[5]={0},b=0;const int*d=p?o:m;for(int k=0;k<(p?no:nm);k++)for(int c=0;c<5;c++)n[c]+=D[d[k]].color>>c&1;for(int c=1;c<5;c++)if(n[c]>n[b])b=c;mc[p]=p&&foe_color>=0?foe_color:b;}    /* each table wears its deck's color */
	duel(m,nm,o,no,lm,lo,rn(2));G.ev=0;bool won=!G.winner;concede=false;legal=0;
	paint("");panel(70,84,180,48);centerh(94,won?"You win!":G.winner==2?"A draw":"You lose",won?C_GOLD:C_RED);char b[48];snprintf(b,48,"Turn %d",G.turnno);center(112,b,C_DIM);keys("A Go on");for(int k=0;!(k&(B_A|B_B|B_Y|B_START));)k=key();
	return won;
}
