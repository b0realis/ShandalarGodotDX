/* soak SEED DUELS: the computer against itself, with every card in some deck. */
#include "ai.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int cast[MAXDEF],w[3];static long evs;
static void ev(int e,int a,int b,const char*s){if(evs>399960)printf("%d %s %d %s\n",e,e==EV_PHASE||a<0||a>=1000?"":D[G.c[a].def].name,b,s?s:"");if(e==EV_CAST)cast[G.c[a].def]++;if(++evs>400000){printf("STUCK turn %d phase %d stack %d\n",G.turnno,G.phase,G.ns);exit(1);}
	int n=0;for(int p=0;p<2;p++)n+=G.lib[p].n+G.hand[p].n+G.gy[p].n+G.ante[p].n;
	n+=G.bf.n;if(n>MAXC){puts("ZONES");exit(1);}}
/* the fool: any legal thing at all, at random, so that every line of the rules runs */
static bool play_x(int p,int i,int k,Act*a){
	Eff*e=k<0?spell_eff(i):abil(i,k);char c[40];cost_of(p,i,k,c);a->x=0;a->tgt=-1;if(strchr(c,'X'))a->x=(int16_t)rn(max_x(p,c,-1,false)+1);
	if((k<0&&D[G.c[i].def].aura)||needs_target(e)){static List l;targets(p,i,k<0&&D[G.c[i].def].aura?0:e,a->x,&l);if(!l.n)return false;a->tgt=l.c[rn(l.n)];}
	return true;}
static Act f_act(int p){
	static List l;Act a={A_PASS,0,-1,0,-1};if(!playable(p,&l)||!l.n||!rn(4))return a;
	for(int t=0;t<6;t++){int i=l.c[rn(l.n)];if(G.c[i].zone==Z_HAND){if(can_play(p,i)&&play_x(p,i,-1,&a)){a.kind=A_PLAY;a.card=(int16_t)i;return a;}}
		else{int k=rn(nabil(i));if(can_use(p,i,k)&&rn(3)&&play_x(p,i,k,&a)){a.kind=A_AB;a.card=(int16_t)i;a.ab=(int8_t)k;return a;}}}
	a.kind=A_PASS;return a;}
static void f_attack(int p,List*o){(void)p;o->n=0;for(int k=0;k<G.bf.n;k++)if(can_attack(G.bf.c[k])&&rn(3))o->c[o->n++]=G.bf.c[k];}
static void f_block(int p){for(int k=0;k<G.bf.n;k++){int b=G.bf.c[k];if(G.c[b].ctl==p)for(int q=0;q<G.bf.n;q++)if(G.c[G.bf.c[q]].atk&&rn(2)&&can_block(b,G.bf.c[q])){if(G.c[b].blk<0)G.c[b].blk=G.bf.c[q];else if(HT(&D[G.c[b].def],two))G.c[b].blk2=G.bf.c[q];}}}
static int f_pick(int p,const char*w,List*l,bool o){(void)p;(void)w;return !l->n||(o&&!rn(4))?-1:l->c[rn(l->n)];}
static bool f_yes(int p,const char*w,int i){(void)p;(void)w;(void)i;return rn(2);}
static int f_color(int p,const char*w){(void)p;(void)w;return rn(5);}
static int f_aim(int p,int s,Eff*e,int x,List*l,bool o){(void)s;(void)e;(void)x;return f_pick(p,"",l,o);}
static int f_num(int p,const char*w,int m,int c){(void)p;(void)w;(void)c;return rn(m+1);}
static int f_name(int p,const char*w){(void)p;(void)w;int d;do d=rn(ND);while(D[d].kw&K_TOKEN);return d;}
static Agent FOOL={f_act,f_attack,f_block,f_pick,f_yes,f_color,f_aim,f_num,f_name};
int main(int c,char**v){
	int seed=c>1?atoi(v[1]):1,n=c>2?atoi(v[2]):200,lib[80],o[80];long turns=0,life=0;FILE*f=fopen("data/cards.txt","rb");static char t[300000];t[fread(t,1,sizeof t-1,f)]=0;fclose(f);cards_load(t);
	G.a[0]=G.a[1]=&AI;G.ev=ev;G.name[0]=G.name[1]="AI";
	if(getenv("FOOL"))G.a[0]=G.a[1]=&FOOL;
	for(int k=0;k<n;k++){
		rseed((uint32_t)(seed*7919+k));
		int A_,B_;
		if(k&1){A_=deck_make(1<<rn(5)|1<<rn(5),40,1,lib);B_=deck_make(1<<rn(5)|1<<rn(5),40,2,o);}
		else for(int q=0;q<2;q++){int*d=q?o:lib,m=0;static const char*L[]={"Tundra","Underground Sea","Badlands","Taiga","Savannah","Scrubland","Volcanic Island","Bayou","Plateau","Tropical Island"};
			while(m<20)d[m++]=card_find(L[rn(10)]);
			while(m<50){int x=rn(ND);if(!(D[x].kw&K_TOKEN))d[m++]=x;}A_=B_=50;}
		evs=0;duel(lib,A_,o,B_,20,20,k&1);w[G.winner]++;turns+=G.turnno;life+=G.winner<2?G.life[G.winner]:0;
	}
	int never=0;for(int k=0;k<ND;k++)if(!cast[k]&&!(D[k].kw&K_TOKEN)){never++;if(c>3)printf("%s; ",D[k].name);}
	printf("\nduels %d: %d-%d, %.1f turns, winner's life %.1f, never cast %d of %d\n",n,w[0],w[1],(double)turns/n,(double)life/n,never,ND);
}
