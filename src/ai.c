/* The computer player: one number for each thing it could do, the best one wins. */
#include <stdio.h>
#include "ai.h"
#include <string.h>
int ai_skill[2]={2,2};
int def_worth(int k){
	Def*d=&D[k];if(d->types&T_L)return 5+(d->kw&K_BASIC?0:3);
	int v=3+d->cmc;
	if(d->types&T_C){v+=d->p*2+d->t;if(d->kw&K_FLY)v+=3;if(d->kw&(K_TRAMPLE|K_FIRST|K_VIGIL))v+=1;if(d->kw&K_DEF)v-=3;v+=d->nab*2;if(d->tagged)v+=2;}
	return v;
}
int worth(int i){
	Card*c=&G.c[i];if(!(c->types&T_C)||c->zone!=Z_BF)return def_worth(c->def);
	int v=3+c->p*2+c->t;if(c->kw&K_FLY)v+=3;if(c->kw&(K_TRAMPLE|K_FIRST|K_VIGIL))v++;if(c->kw&K_DEF)v-=3;v+=DF(i)->nab*2;if(DF(i)->tagged)v+=2;return v;
}
static int left(int i){return G.c[i].t-G.c[i].dmg;}
static bool shielded(int i){return G.c[i].regen>0;}
/* does x, fighting y, kill it */
static bool kills(int x,int y){
	Card*a=&G.c[x],*b=&G.c[y];if(b->pro&a->color||a->p<=0)return false;
	if(b->kw&K_FIRST&&!(a->kw&K_FIRST)&&b->p>=left(x)&&!(a->pro&b->color))return false;
	return (tag(x,S_basilisk)&&!strstr(DF(y)->sub,"Wall"))||a->p>=left(y)+b->prev;
}
static int cre(int p,bool(*f)(int)){int n=0;for(int k=0;k<G.bf.n;k++){int i=G.bf.c[k];if(G.c[i].ctl==p&&G.c[i].types&T_C&&(!f||f(i)))n++;}return n;}
static bool aura_good(Def*d){
	if(HT(d,brainwash)||HT(d,imprison)||HT(d,kelp))return false;
	if(HT(d,paralyze)||HT(d,bond)||HT(d,control)||HT(d,venom)||HT(d,presence)||HT(d,terrain))return false;
	for(int k=0;k<d->nab;k++){Eff*e=&d->ab[k];if(e->when==E_AURA&&(e->n+e->n2<0||e->n2<0||e->arg&(KW(noatk)|KW(nocd)|KW(nofly))))return false;
		if(e->when==E_UP&&e->who==2&&(e->op==O_erosion||e->op==O_cursea||(e->op==O_perm&&!d->ab[0].n)))return false;
		if(e->when==E_ON&&(e->ev==V_tap||e->ev==V_atap||e->op==O_gold||e->op==O_leech||e->op==O_earthbind))return false;if(e->when==E_UP&&e->who==2&&e->op==O_dmg)return false;}
	return true;
}
static int total(int p){int n=0;for(int k=0;k<G.bf.n;k++){Card*c=&G.c[G.bf.c[k]];if(c->ctl==p&&c->types&T_C&&!c->tapped&&!(c->kw&K_DEF))n+=c->p;}return n;}
/* The gain of effect e on target t. Below 1: leave it. */
static int score(int p,Eff*e,int src,int x,int t);
/* an effect on every card it fits, and the effects that follow */
static int full(int p,Def*d,int k,int src,int x,int t){
	Eff*e=&d->ab[k];int s=0;
	if(e->all==1){bool any=false;for(int q=0;q<G.bf.n;q++){int i=G.bf.c[q];Eff z=*e;z.all=0;static List l;(void)l;bool ok=e->tgt==TG_art?G.c[i].types&T_A:e->tgt==TG_land?G.c[i].types&T_L:G.c[i].types&T_C;if(!ok||!match(p,src,i,e->f,x))continue;int v=e->op==O_destroy||e->op==O_bury?(G.c[i].ctl==p?-worth(i):worth(i)):score(p,&z,src,x,i);if(v>-50&&v!=-9&&v!=-5){s+=v;any=true;}}if(!any||s<4)return -9;}
	else if(e->all==2){static List l;Eff z=*e;z.all=0;targets(p,src,&z,x,&l);List o=l;int n=e->cnt==99?x:e->cnt,b=0;for(int q=0;q<o.n&&n>0;q++){int v=score(p,&z,src,x,o.c[q]);if(v>0){b+=v;n--;}}s=b>0?b:-9;}
	else s=score(p,e,src,x,t);
	if(s<=-9)return s;
	for(k++;k<d->nab&&d->ab[k].when==E_AND;k++){Eff*q=&d->ab[k];int n=amount(q->n,src,x,t);if(q->op==O_dmg&&q->tgt==TG_you){if(G.life[p]<=n+2&&s<900)return -9;s-=n;}else if(q->op==O_life&&q->tgt==TG_you)s+=n/2;}
	return s;
}
static int score(int p,Eff*e,int src,int x,int t){
	if(t<0)t=e->tgt==TG_opp?PL(!p):e->tgt==TG_you?PL(p):e->tgt==TG_self?src:e->tgt==TG_host?G.c[src].host:t;
	if(t<0&&e->tgt!=TG_none)return -9;
	int o=!p,n=amount(e->n,src,x,t);Card*c=t>=0&&t<1000?&G.c[t]:0;bool foe=c?c->ctl==o:ISPL(t)?t-1000==o:true;
	int w=c&&c->zone==Z_BF?worth(t):c?def_worth(c->def):0,cb=G.phase==P_ATTACK||G.phase==P_BLOCK;
	switch(e->op){
	case O_dmg:case O_psi:case O_artil:case O_drain:case O_disint:
		if(!foe)return -50;
		if(ISPL(t)){if(e->op==O_artil&&G.life[p]<=4)return -9;if(n>=G.life[o])return 1000;return e->when==E_AB?(e->op==O_artil?(G.life[p]>12?2:-1):3):(G.life[o]<=2*n?6:G.hand[p].n>5?2:0)-(e->op==O_drain?-n:0);}
		return shielded(t)&&e->op!=O_disint?-5:c->types&T_C&&!(c->kw&(KW(nodmg)|KW(nodmgsp)))&&left(t)+c->prev<=n?w*2-(n-left(t)):-5;
	case O_life:return !foe?(G.life[p]<8?4+n:n>2?2:1):-9;
	case O_draw:if(foe&&ISPL(t))return n>=G.lib[o].n?900:-20;
		if(e->tgt==TG_none)return 5;return G.lib[p].n>n+3?6+n*3-(e->when==E_AB?4:0):-9;
	case O_destroy:case O_bury:return foe?(shielded(t)&&e->op==O_destroy?-5:w*2-(c->types&T_L?4:0)):-w;
	case O_swords:return foe?w*2-c->p:-20;
	case O_bounce:return foe?w-2:-9;
	case O_counter:case O_spellblast:case O_sink:case O_blast:
		if(ISST(t)){Item*s=&G.st[t-2000];return s->p==o?def_worth(s->def)*2-6:-9;}
		return e->op==O_blast&&foe?w*2:-9;
	case O_pump:case O_whelp:{
		if(e->n<0)return foe&&c&&left(t)<=1?w:-9;
		int i=e->tgt==TG_self?src:e->tgt==TG_host?G.c[src].host:t;if(i<0||!cb)return -9;c=&G.c[i];if(c->ctl!=p)return -9;
		if(e->op==O_whelp&&c->uses>=3)return -9;
		int n2=e->n2==XN?x:e->n2;
		if(c->atk&&!c->blocked&&G.phase==P_BLOCK)return n>0?(n>=G.life[o]?900:e->when==E_AB?4+n:n>3?3:0):-1;
		for(int k=0;k<G.bf.n;k++){
			int j=G.bf.c[k];if(!(c->blk==j||G.c[j].blk==i))continue;
			bool k0=kills(i,j),d0=kills(j,i);c->p+=n;c->t+=n2;bool k1=kills(i,j),d1=kills(j,i);c->p-=n;c->t-=n2;
			int g=(k1&&!k0?worth(j):0)+(d0&&!d1&&!shielded(i)?worth(i):0);
			if(!g&&e->when==E_AB){int m=mana_now(p);c->p+=n*m;c->t+=n2*m;bool kk=kills(i,j)&&!k0,dd=d0&&!kills(j,i);c->p-=n*m;c->t-=n2*m;if(kk||dd)g=3;}
			if(g)return g;
		}
		return -9;}
	case O_regen:{
		int i=e->tgt==TG_self?src:e->tgt==TG_host?G.c[src].host:t;if(i<0||G.c[i].ctl!=p||shielded(i)||!(G.c[i].types&T_C))return -9;
		if(G.ns){Item*s=&G.st[G.ns-1];if(s->p==o&&s->tgt==i){Eff*q=s->ab<0?spell_eff(s->card):abil(s->card,s->ab);if(q&&(q->op==O_destroy||((q->op==O_dmg||q->op==O_psi||q->op==O_artil||q->op==O_drain)&&(q->n==XN?s->x:q->n)>=left(i))))return worth(i);}
			if(s->p==o&&s->ab<0){Eff*q=spell_eff(s->card);if(q&&q->op==O_wipe&&q->arg=='D')return worth(i);}return -9;}
		if(G.phase==P_BLOCK)for(int k=0;k<G.bf.n;k++){int j=G.bf.c[k];if((G.c[i].blk==j||G.c[j].blk==i)&&kills(j,i))return worth(i);}
		return -9;}
	case O_gain:{
		if(e->arg&K_UNBLOCK)return !foe&&c->p>0&&can_attack(t)&&cre(o,0)&&G.phase==P_MAIN1&&!(c->kw&K_UNBLOCK)?c->p+1:-9;
		int i=e->tgt==TG_self?src:t;return i>=0&&G.c[i].ctl==p&&e->arg&K_FLY&&!(G.c[i].kw&K_FLY)&&G.phase==P_MAIN1&&can_attack(i)&&cre(o,0)?G.c[i].p:-9;}
	case O_prevent:case O_salve:{
		if(ISPL(t))return e->op==O_salve&&!foe?(G.life[p]<9?5:1):-9;
		if(foe||!c)return -9;
		if(G.phase==P_BLOCK)for(int k=0;k<G.bf.n;k++){int j=G.bf.c[k];if((c->blk==j||G.c[j].blk==t)&&kills(j,t)){int v=left(t)+c->prev-G.c[j].p;return v<=0&&v+n>0?w:-9;}}
		return -9;}
	case O_preventme:return G.phase==P_BLOCK&&G.turn==o&&!G.prev[p]?2:-9;
	case O_cop:{
		if(e->n2=='p'||e->n2=='f')return -9;
		if(shielded_from(p,(int)e->arg))return -9;
		if(G.ns){Item*s=&G.st[G.ns-1];if(s->p==o&&s->tgt==PL(p)&&(e->arg&64||D[s->def].color&e->arg||(e->arg&32&&D[s->def].types&T_A))){Eff*q=s->ab<0?spell_eff(s->card):abil(s->card,s->ab);if(q&&(q->op==O_dmg||q->op==O_psi||q->op==O_drain||q->op==O_disint||q->op==O_artil))return 9;}return -9;}
		if(G.phase==P_BLOCK&&G.turn==o)for(int k=0;k<G.bf.n;k++){Card*a=&G.c[G.bf.c[k]];if(a->atk&&!a->blocked&&(e->arg&64?a->p>2:a->color&e->arg||(e->arg&32&&a->types&T_A)))return 3+a->p;}
		return -9;}
	case O_mana:{   /* only for something that needs exactly this */
		if(e->when==E_AB&&!e->sac&&G.phase==P_MAIN1&&!(DF(src)->kw&K_NOUNTAP))return -9;
		if(G.phase!=P_MAIN1||G.ns)return -9;
		int m=mana_now(p),best=0;for(int k=0;k<G.hand[p].n;k++){Def*d=&D[G.c[G.hand[p].c[k]].def];int nc=0;for(const char*q=d->cost;*q;q++)if(strchr("WUBRG",*q))nc|=1<<(strchr("WUBRG",*q)-"WUBRG");
			(void)nc;if(d->types&(T_C|T_A)&&d->cmc>m&&d->cmc<=m+n-(e->when==E_DO)&&d->cmc>best)best=d->cmc;}
		return best>3?best:-9;}
	case O_tap:return foe&&!c->tapped&&c->types&T_C&&((G.turn==p&&G.phase==P_MAIN1)||(G.turn==o&&G.phase==P_UPKEEP))?c->p+2:-9;
	case O_twiddle:return foe&&!c->tapped&&c->types&T_C&&G.turn==p&&G.phase==P_MAIN1&&c->p>2?c->p:-9;
	case O_untap:{int i=e->tgt==TG_self?src:e->tgt==TG_host?G.c[src].host:t;return i>=0&&G.c[i].ctl==p&&G.c[i].tapped&&((e->tgt==TG_land)||(e->tgt==TG_host&&G.phase==P_MAIN2))?3:-9;}
	case O_discard:case O_discardr:return foe&&G.hand[o].n&&n>0?3+3*(n<G.hand[o].n?n:G.hand[o].n)-(n>G.hand[o].n?3*(n-G.hand[o].n):0):-20;
	case O_reanim:case O_animdead:return w+4;
	case O_raise:case O_regrow:return w>8?w-2:2;
	case O_tutor:return 14;
	case O_wipe:{int g=0;for(int k=0;k<G.bf.n;k++){int i=G.bf.c[k];Card*q=&G.c[i];int f=(int)e->arg,ty=q->types;
		if(i==src)continue;
		if(f=='C'?ty&T_C:f=='L'?ty&T_L:f=='E'?ty&T_E:f=='D'?ty&(T_C|T_A|T_E):f=='W'?ty&T_L&&q->land&1:ty&T_L&&q->land>>U&1)g+=q->ctl==o?worth(i):-worth(i);}return g>12?g:-9;}
	case O_quake:case O_hurricane:case O_pest:{
		if(n<1)return -9;
		if(n>=G.life[o]&&G.life[p]>n)return 1000;
		if(n>=G.life[p]-3)return -99;
		int g=-n;for(int k=0;k<G.bf.n;k++){int i=G.bf.c[k];Card*q=&G.c[i];if(!(q->types&T_C)||(e->op!=O_pest&&(e->op==O_hurricane)!=((q->kw&K_FLY)!=0)))continue;if(left(i)<=n)g+=q->ctl==o?worth(i):-worth(i);}
		return g>7||(e->op==O_pest&&g>3)?g:-9;}
	case O_walk:return 15;
	case O_twister:case O_wheel:return (G.hand[o].n-G.hand[p].n+4)*3-(7-G.hand[p].n<3?20:0);
	case O_berserk:return !foe&&c->atk&&!c->blocked&&G.phase==P_BLOCK&&c->p>=4?(2*c->p>=G.life[o]?900:c->p-6):-9;
	case O_fog:{if(G.phase!=P_BLOCK||G.turn!=o)return -9;int d=0;for(int k=0;k<G.bf.n;k++){Card*a=&G.c[G.bf.c[k]];if(a->atk&&!a->blocked)d+=a->p;}return d>=G.life[p]?200:d>5?d:-9;}
	case O_balance:{int l[2]={0},q[2]={0};for(int k=0;k<G.bf.n;k++){Card*a=&G.c[G.bf.c[k]];if(a->types&T_L)l[a->ctl]++;if(a->types&T_C)q[a->ctl]++;}int g=6*(l[o]-l[p])+9*(q[o]-q[p])+4*(G.hand[o].n-G.hand[p].n+1);return g>12?g:-9;}
	case O_manashort:return foe&&G.turn==o&&G.phase==P_UPKEEP?4:-9;
	case O_spuzzem:return foe&&c&&w>=5?w:-9;
	case O_exile:if(!c)return -9;return c->zone==Z_GY?(foe?2:-3):foe?w*2:-w;
	case O_ctr:if(e->tgt==TG_self)return e->when==E_AB&&G.phase==P_END&&G.turn==o&&G.c[src].ctr<9?3:e->when==E_AB?-9:3;return !foe&&c?6:-9;
	case O_perm:if(!c)return -9;return n+e->n2<0?(foe?(left(t)+e->n2<=0?w*2:3):-9):foe?-9:4;
	case O_setpt:return foe&&c->t>2&&G.phase==P_BLOCK?w/2:-9;
	case O_setpow:return foe&&c->atk&&!c->blocked&&c->p>1?c->p+2:-9;
	case O_steal:return foe&&c?w*2:-9;
	case O_gear:return !foe&&e->n2>=0&&G.phase==P_MAIN1?3:-9;
	case O_freeze:return foe&&c&&c->tapped&&c->types&T_C&&G.phase==P_END?c->p+1:-9;
	case O_grem:return foe&&!c->tapped?3:-9;
	case O_fight:return foe&&c&&G.c[src].p>=left(t)&&c->p<left(src)?w*2:-9;
	case O_mill:return foe&&(e->when==E_DO||G.phase==P_END)?(n>=G.lib[o].n?99:2):-9;
	case O_poison:return foe?5:-9;
	case O_jail:return foe?w*2:-9;
	case O_token:return G.phase==P_END||G.phase==P_MAIN2?7:-9;
	case O_siren:return foe&&c&&!c->tapped&&!c->sick&&cre(p,0)?w/2:-9;
	case O_tax:case O_taxm:if(ISST(t)&&t-2000<G.ns)return G.st[t-2000].p==o?def_worth(G.st[t-2000].def)*2-(mana_now(o)>=n?14:6):-9;return -9;
	case O_attorney:case O_contract:return e->op==O_contract?30-4*G.hand[p].n:-9;
	case O_wilds:case O_chain:return e->op==O_wilds?9:score(p,&(Eff){.when=e->when,.op=O_dmg,.tgt=TG_any,.n=3},src,x,t);
	case O_flash:return foe?w*2-4:-w;
	case O_volcano:return -9;
	case O_hellfire:{int g=-9;for(int k=0;k<G.bf.n;k++){int i=G.bf.c[k];Card*q=&G.c[i];if(q->types&T_C&&!(q->color>>B&1)){g+=q->ctl==o?worth(i):-worth(i);if(q->ctl==p||q->ctl==o)n++;}}return G.life[p]>n+4&&g>6?g:-9;}
	case O_jovial:{int k=0;for(int q=0;q<G.bf.n;q++){Card*z=&G.c[G.bf.c[q]];if(z->ctl==o&&z->types&T_C&&z->color&1)k++;}return k?(2*k>=G.life[o]?1000:k*4):-9;}
	case O_typhoon:case O_flame:{int k=0;for(int q=0;q<G.bf.n;q++){Card*z=&G.c[G.bf.c[q]];if(z->types&T_L&&(e->op==O_flame?z->ctl==p&&z->land>>R&1:z->ctl==o&&z->land>>U&1))k++;}return k>=G.life[o]?1000:k>2&&G.life[p]>k?k*2:-9;}
	case O_inquis:case O_amnesia:return foe&&G.hand[o].n>1?4+3*G.hand[o].n:-9;
	case O_mindbomb:return G.life[p]>6?2:-9;
	case O_tapmana:case O_meta:case O_north:case O_drainpower:return -9;
	case O_winterblast:return foe&&!c->tapped?(c->kw&K_FLY&&left(t)<3?w*2:G.phase==P_MAIN1?c->p:-9):-9;
	case O_callgrave:{int k=0;for(int q=0;q<2;q++)for(int z=0;z<G.gy[q].n;z++)if(DF(G.gy[q].c[z])->types&T_C)k++;return k&&G.life[p]>8?12:-9;}
	case O_random:return G.phase==P_MAIN2&&(e->when==E_AB||x>1)?3:-9;
	case O_catapult:{int k=cre(o,0)-cre(p,0);return k>0?k*3:-9;}
	case O_juxtapose:return cre(o,0)>cre(p,0)?6:-9;
	case O_cane:return G.lib[p].n<6&&G.gy[p].n>8?20:-9;
	case O_crypt:return -9;
	case O_mirror:return G.life[o]-G.life[p]>5?(G.life[o]-G.life[p])*3:-9;
	case O_polarity:return G.arth[p]>1?2*G.arth[p]:-9;
	case O_gobdrop:case O_touch:for(int k=0;k<G.hand[p].n;k++){Def*d=DF(G.hand[p].c[k]);if(e->op==O_touch?d->kw&K_BASIC&&d->land>>GR&1:strstr(d->sub,"Goblin")!=0)return 5;}return -9;
	case O_eater:return G.c[src].tapped&&G.phase==P_END?3:-9;
	case O_noreg:return foe&&G.ns==0&&G.phase==P_BLOCK&&shielded(t)?4:-9;
	case O_ragman:case O_wandith:return G.hand[o].n&&G.phase==P_MAIN2?5:-9;
	case O_preacher:return cre(o,0)?9:-9;
	case O_sindbad:return G.phase==P_END?4:-9;
	case O_arrange:case O_peek:return -9;
	case O_scare:case O_carpet:{if(G.phase!=P_BLOCK||G.turn!=o)return -9;int d=0;for(int k=0;k<G.bf.n;k++){Card*a=&G.c[G.bf.c[k]];if(a->atk&&!a->blocked&&(e->op==O_scare)==((a->kw&K_FLY)!=0))d+=a->p;}return d>2?d+2:-9;}
	case O_eve:{int k=0;for(int q=0;q<2;q++)for(int z=0;z<G.gy[q].n;z++)if(DF(G.gy[q].c[z])->types&T_C)k+=q==p?1:-1;return k>1?k*6:-9;}
	case O_arena:return -9;
	case O_become:return G.phase==P_MAIN1&&G.turn==p&&!G.c[src].ani&&!G.c[src].sick&&!G.c[src].tapped&&!cre(o,0)?4:-9;
	case O_simul:return !foe&&G.hurt[p]>4?G.hurt[p]-worth(t):-9;
	}
	return -9;                              /* the rest it leaves to people */
}
static int play_score(int p,int i,int x,int t){
	Def*d=DF(i);Eff*e=spell_eff(i);
	if(d->aura){
		Card*h=&G.c[t];bool good=aura_good(d);int w=worth(t);
		if(HT(d,control))return h->ctl!=p?w*2:-9;
		if(good!=(h->ctl==p))return -9;
		if(d->aura=='c'&&good){if(h->kw&K_DEF&&!(HT(d,lure)))return -1;bool dup=false;for(int k=0;k<G.bf.n;k++)if(G.c[G.bf.c[k]].host==t)dup=true;return 4+w/3-(dup?4:0);}
		if(!good){for(int k=0;k<d->nab;k++)if(d->ab[k].when==E_AURA&&h->t+d->ab[k].n2-h->dmg<=0)return w*2;
			for(int k=0;k<G.bf.n;k++)if(G.c[G.bf.c[k]].host==t&&!aura_good(DF(G.bf.c[k])))return -1;
			return d->aura=='c'?w-2:6;}
		return 3;
	}
	if(e)return full(p,d,(int)(e-d->ab),i,x,t)-(e->n==XN?x/2:0);
	for(int k=0;k<d->nab;k++)if(d->ab[k].when==E_ON&&d->ab[k].ev==V_enter&&d->ab[k].op==O_mold){int n=0;for(int q=0;q<G.bf.n;q++){Card*c=&G.c[G.bf.c[q]];if(c->ctl==p&&c->types&T_L&&c->land>>B&1)n++;}if(n<7)return -9;}
	if(HT(d,lich)||HT(d,wormst)||HT(d,vortex)||false)return -9;
	if(d->types&T_C){if(HT(d,hydra)&&x<3)return -9;if(HT(d,clone)){int b=0;for(int k=0;k<G.bf.n;k++)if(G.c[G.bf.c[k]].types&T_C&&worth(G.bf.c[k])>b)b=worth(G.bf.c[k]);return b>8?b+10:-9;}
		if(HT(d,island)&&!strchr(d->cost,'?')){int n=0;for(int k=0;k<G.bf.n;k++){Card*c=&G.c[G.bf.c[k]];if(c->ctl==p&&c->types&T_L&&c->land>>U&1)n++;}if(!n)return -9;}
		return 10+def_worth(G.c[i].def);}
	if(HT(d,stasis)||HT(d,conversion)||HT(d,sanctuary)||HT(d,fastingt)||HT(d,seasont)||(HT(d,moat)&&cre(p,0)>cre(!p,0))||HT(d,plane)||HT(d,bottle)||HT(d,flux)||HT(d,chains))return -9;
	if(HT(d,orb)||HT(d,smoke))return cre(p,0)<cre(!p,0)?3:-9;
	if(HT(d,barbs)||HT(d,ankh)||HT(d,dingus))return G.life[p]>G.life[!p]?6:-9;
	if(HT(d,gloom))for(int k=0;k<G.hand[p].n;k++)if(D[G.c[G.hand[p].c[k]].def].color&1)return -9;
	for(int k=0;k<G.bf.n;k++)if(G.c[G.bf.c[k]].ctl==p&&G.c[G.bf.c[k]].def==G.c[i].def&&d->tagged)return 1;
	return 7;
}
static Act ai_act(int p){
	Act best={A_PASS,0,-1,0,-1};int bs=0,o=!p;static List tl;
	bool mine=G.turn==p&&(G.phase==P_MAIN1||G.phase==P_MAIN2)&&!G.ns;
	if(G.ns&&G.st[G.ns-1].p==p)return best;
	if(mine)for(int k=0;k<G.hand[p].n;k++){       /* a land first: the color it has least of */
		int i=G.hand[p].c[k];if(!(DF(i)->types&T_L)||!can_play(p,i))continue;
		if(G.landplays[p]&&G.life[p]<10)continue;
		int have=0;for(int q=0;q<G.bf.n;q++){Card*c=&G.c[G.bf.c[q]];if(c->ctl==p&&c->types&T_L&&c->land&DF(i)->land)have++;}
		int s=100-have*4+(DF(i)->kw&K_BASIC?0:3);if(s>bs){bs=s;best=(Act){A_PLAY,0,(int16_t)i,0,-1};}
	}
	if(bs)return best;
	static int seen[2],uses[2];if(seen[p]!=G.turnno){seen[p]=G.turnno;uses[p]=0;}if(uses[p]>25)return best;   /* no endless loops */
	/* the instants wait: combat, an answer, or the end of their turn */
	bool late=G.turn==o&&G.phase==P_END;
	for(int k=0;k<G.hand[p].n;k++){
		int i=G.hand[p].c[k];if(!can_play(p,i)||DF(i)->types&T_L)continue;
		Def*d=DF(i);Eff*e=spell_eff(i);if(mine&&d->types&T_C&&G.phase==P_MAIN1&&cre(p,0)&&total(p)>0&&!(d->kw&K_HASTE)&&ai_skill[p]>1&&rn(3))continue;
		int x=0;char cs[40];cost_of(p,i,-1,cs);bool bx=HT(d,blackx);
		if(strchr(cs,'X'))x=max_x(p,cs,-1,bx);
		if(d->aura||needs_target(e)){
			targets(p,i,d->aura?0:e,x,&tl);List l=tl;
			for(int q=0;q<l.n;q++){
				int t=l.c[q],xx=x;
				if(e&&e->n==XN){if(ISST(t)){Item*s=&G.st[t-2000];xx=e->op==O_spellblast?D[s->def].cmc:x;if(xx>x)continue;}
					else if(t<1000&&G.c[t].zone==Z_BF&&e->op!=O_pump&&left(t)+G.c[t].prev<x)xx=left(t)+G.c[t].prev;
					else if(ISPL(t)&&e->op!=O_life&&e->op!=O_draw&&G.life[t-1000]<x&&G.life[t-1000]>0)xx=G.life[t-1000];
					if((e->op==O_discard||e->op==O_discardr)&&xx>G.hand[o].n)xx=G.hand[o].n;
					if(e->op==O_life&&xx<4)continue;
					if(xx<1&&e->op!=O_spellblast)continue;}
				int s=play_score(p,i,xx,t);if(s>bs){bs=s;best=(Act){A_PLAY,0,(int16_t)i,(int16_t)xx,(int16_t)t};}
			}
		}else for(int xx=x?1:0;xx<=x;xx++){int s=play_score(p,i,xx,-1);if(s>bs){bs=s;best=(Act){A_PLAY,0,(int16_t)i,(int16_t)xx,-1};}}
	}
	for(int k=0;k<G.bf.n;k++){
		int i=G.bf.c[k];if(G.c[i].ctl!=p)continue;
		for(int q=0;q<nabil(i);q++){
			if(!can_use(p,i,q))continue;
			Eff*e=abil(i,q);bool body=e->tap&&G.c[i].types&T_C;
			if(e->op==O_look||e->op==O_channel)continue;
			int ax=0,toll=e->life*2;char ac[40];cost_of(p,i,q,ac);if(strchr(ac,'X'))ax=max_x(p,ac,e->tap?i:-1,false);
			/* what else it costs: the cheapest thing that will do */
			if(e->req&(Q_SACC|Q_SACA|Q_SACF|Q_SACS|Q_SACG|Q_EXC)){int m=999;for(int z=0;z<G.bf.n;z++){int j=G.bf.c[z];Card*v=&G.c[j];if(v->ctl==p&&((e->req&(Q_SACC|Q_EXC|Q_SACG)&&v->types&T_C)||(e->req&Q_SACA&&v->types&T_A)||(e->req&(Q_SACF|Q_SACS)&&v->types&T_L))&&worth(j)<m)m=worth(j);}toll+=m;if(e->n==NS||e->n==NH)ax=2;}
			if(e->req&(Q_DISC|Q_DISR|Q_DISL))toll+=5;
			if(e->req&Q_FOE&&!shielded(i)&&G.phase!=P_BLOCK)continue;
			/* tome, pingers and the like: after combat, or at the end of their turn */
			if(!G.ns&&(e->op==O_draw||e->op==O_token||e->op==O_discard)&&!late&&!(mine&&G.phase==P_MAIN2))continue;
			if(body&&mine&&G.phase==P_MAIN1&&can_attack(i)&&G.c[i].p>1)continue;
			if(e->op==O_untap&&e->tgt==TG_self){if(late)goto mono;continue;}
			if(needs_target(e)){
				targets(p,i,e,0,&tl);List l=tl;
				for(int z=0;z<l.n;z++){int s=q<DF(i)->nab?full(p,DF(i),q,i,ax,l.c[z]):score(p,e,i,ax,l.c[z]);s-=toll;
					if(ISPL(l.c[z])&&(e->op==O_dmg||e->op==O_artil)&&s<900&&!late)continue;
					if(s>bs){bs=s;best=(Act){A_AB,(int8_t)q,(int16_t)i,(int16_t)ax,l.c[z]};}}
			}else{int s;
				if(0){mono:s=2;}else s=q<DF(i)->nab?full(p,DF(i),q,i,ax,-1):score(p,e,i,ax,-1);s-=toll;
				if(e->sac)s-=2;
				if(s>bs){bs=s;best=(Act){A_AB,(int8_t)q,(int16_t)i,(int16_t)ax,-1};}}
		}
	}
	if(!ai_skill[p]&&best.kind!=A_PASS&&bs<900&&!rn(4))best.kind=A_PASS;
	if(best.kind==A_AB)uses[p]++;
	return best;
}
static void ai_attack(int p,List*out){
	int o=!p,back=0,def=0;
	for(int k=0;k<G.bf.n;k++){int i=G.bf.c[k];Card*c=&G.c[i];if(!(c->types&T_C))continue;if(c->ctl==o&&!(c->kw&K_DEF))back+=c->p;if(c->ctl==p)def++;}
	int all=0,nb=0;for(int k=0;k<G.bf.n;k++){int i=G.bf.c[k];if(can_attack(i))all+=G.c[i].p;else if(G.c[i].ctl==o&&G.c[i].types&T_C&&!G.c[i].tapped)nb++;}
	bool rush=(nb==0&&all>=G.life[o])||all>=G.life[o]+nb*4;
	int stay=0;
	for(int k=0;k<G.bf.n;k++){
		int i=G.bf.c[k];if(!can_attack(i)||(G.c[i].p<=0))continue;
		int blockers=0,danger=0,bad=0;
		for(int q=0;q<G.bf.n;q++){int b=G.bf.c[q];if(!can_block(b,i))continue;blockers++;bool di=kills(b,i)&&!shielded(i),db=kills(i,b);
			if(di)danger++;
			if(di&&!db)bad++;else if(di&&db&&worth(i)>worth(b))bad++;}
		bool go=rush||!blockers||!danger||(!bad&&(ai_skill[p]>0||rn(2)));
		if(blockers>1&&!rush&&G.c[i].t<=2&&G.c[i].p<3&&danger)go=false;
		/* stay home when their counterattack would hurt more */
		if(go&&!rush&&!(G.c[i].kw&K_VIGIL)&&back>=G.life[p]-2&&ai_skill[p]>0&&def-stay<=nb+1){go=false;}
		if(!go)stay++;else out->c[out->n++]=(int16_t)i;
	}
}
static void ai_block(int p){
	int in=0;static List at;at.n=0;
	for(int k=0;k<G.bf.n;k++){int i=G.bf.c[k];if(G.c[i].atk){in+=G.c[i].p;at.c[at.n++]=(int16_t)i;}}
	for(int a=0;a<at.n;a++)for(int b=a+1;b<at.n;b++)if(worth(at.c[b])>worth(at.c[a])){int16_t t=at.c[a];at.c[a]=at.c[b];at.c[b]=t;}
	for(int pass=0;pass<2;pass++)for(int a=0;a<at.n;a++){
		int i=at.c[a],bb=-1,bs=0;bool done=false;for(int k=0;k<G.bf.n;k++)if(G.c[G.bf.c[k]].blk==i)done=true;
		if(done)continue;
		bool dying=in>=G.life[p],low=in>=G.life[p]-4;
		for(int k=0;k<G.bf.n;k++){
			int b=G.bf.c[k];if(G.c[b].blk>=0||!can_block(b,i))continue;
			bool kill=kills(b,i),die=kills(i,b)&&!shielded(b);int s=0;
			if(kill&&!die)s=40+worth(i)-worth(b)/2;else if(!die)s=20-worth(b)/4+G.c[i].p;else if(kill&&worth(i)>=worth(b))s=10+worth(i)-worth(b);
			else if(kill&&low)s=5;
			else if(pass&&dying&&!(G.c[i].kw&K_TRAMPLE))s=60-worth(b);
			if(!ai_skill[p]&&!rn(4)&&!dying)s=0;
			if(s>bs){bs=s;bb=b;}
		}
		if(bb>=0){G.c[bb].blk=(int16_t)i;in-=G.c[i].kw&K_TRAMPLE?left(bb):G.c[i].p;}
	}
}
static int ai_pick(int p,const char*w,List*l,bool opt){
	int b=-1,bs=-9999;bool give=!strncmp(w,"Give",4)||!strncmp(w,"Disc",4)||!strncmp(w,"Feed",4)||!strncmp(w,"Lose",4)||!strncmp(w,"Put back",8)||!strncmp(w,"Remove",6);
	if(!strncmp(w,"Band",4)||!strncmp(w,"Add which",9)||!strncmp(w,"Take which one",14))return -1;
	bool sides=!strncmp(w,"Destroy",7)||!strncmp(w,"Damage",6)||!strncmp(w,"Curse",5)||!strncmp(w,"Forestwalk",10)||!strncmp(w,"Kudzu",5);
	int land=0;for(int k=0;k<G.bf.n;k++){Card*c=&G.c[G.bf.c[k]];if(c->ctl==p&&c->types&T_L)land++;}
	for(int k=0;k<l->n;k++){
		int i=l->c[k],s=worth(i);Def*d=DF(i);
		if(!strncmp(w,"Disc",4)&&d->types&T_L)s=land<5?14:1;
		if(!strncmp(w,"Take",4)){if(d->types&T_L)s=land<3?40:0;else if(d->cmc>land+2)s-=10;}
		if(give)s=-s;
		if(sides&&G.c[i].ctl==p)s=-s;
		if(s>bs){bs=s;b=i;}
	}
	if(opt&&give&&!strncmp(w,"Give",4)&&worth(b)>14)return -1;
	if(opt&&sides&&bs<0)return -1;
	return b;
}
static bool ai_yes(int p,const char*w,int i){
	(void)i;int l=G.life[p];
	#define ASK(s) !strncmp(w,s,sizeof s-1)
	if(ASK("Left")||ASK("Send it"))return rn(2);
	if(ASK("Skip your turn"))return G.life[!p]<l;
	if(ASK("Skip your draw and"))return false;
	if(ASK("Skip your draw"))return l<8;
	if(ASK("Pay 4 life"))return l>14;
	if(ASK("Take this damage")||ASK("Put it on top")||ASK("Shuffle"))return false;
	if(ASK("Pay 10 life"))return l>18;
	if(ASK("Stake a card"))return l<10;
	if(ASK("Pay 2 life"))return l>10;
	if(ASK("Take 5 damage"))return l>12;
	if(ASK("Give up the artifact"))return l<6||worth(i)<6;
	if(ASK("Pay life to keep"))return l>12&&DF(i)->cmc<4;
	if(ASK("Give up two lands"))return false;
	if(ASK("Pay R to tap"))return G.turn==p&&cre(!p,0)>cre(p,0);
	return true;
}
static int ai_aim(int p,int src,Eff*e,int x,List*l,bool opt){
	int b=-1,bs=-99999;Eff z=*e;z.all=0;
	for(int k=0;k<l->n;k++){int s=score(p,&z,src,x,l->c[k]);if(s==-9||s==-5)s=-20+(l->c[k]==PL(!p)?3:l->c[k]<1000&&G.c[l->c[k]].ctl!=p?1:0);if(s>bs){bs=s;b=l->c[k];}}
	return opt&&bs<=0?-1:b;
}
static int ai_num(int p,const char*w,int max,int i){(void)i;if(!strncmp(w,"Life",4))return max<G.life[p]-6?max:G.life[p]>7?G.life[p]-7:0;return G.turn==p?max-2>0?max-2:max:max/2;}
static int ai_name(int p,const char*w){(void)w;(void)p;static const char*n[]={"Ancestral Recall","Demonic Tutor","Lightning Bolt","Serra Angel"};if(*w=='N'){int o=!p;(void)o;return G.lib[p].n?G.c[G.lib[p].c[rn(G.lib[p].n)]].def:0;}return card_find(n[rn(4)]);}
static int ai_color(int p,const char*w){
	int n[5]={0};(void)w;for(int k=0;k<G.hand[p].n;k++)for(const char*s=D[G.c[G.hand[p].c[k]].def].cost;*s;s++){const char*q=strchr("WUBRG",*s);if(q)n[q-"WUBRG"]++;}
	int b=0;for(int k=1;k<5;k++)if(n[k]>n[b])b=k;
	return b;
}
Agent AI={ai_act,ai_attack,ai_block,ai_pick,ai_yes,ai_color,ai_aim,ai_num,ai_name};
/* what the computer has no plan for: never in its decks */
static const char*LEFT=";Conversion;Purelace;Stasis;Thoughtlace;Deathlace;Sacrifice;Chaoslace;Channel;Lifelace;Animate Wall;Blaze of Glory;Island Sanctuary;Drain Power;Magical Hack;Sleight of Mind;Volcanic Eruption;Darkpact;Demonic Attorney;Lich;False Orders;Fork;Camouflage;Natural Selection;Morale;Visions;Energy Flux;Energy Tap;Hurkyl's Recall;Blood Lust;Mana Clash;Winds of Change;Rebirth;Metamorphosis;City in a Bottle;Drafna's Restoration;Transmute Artifact;Glyph of Life;Great Defender;Heaven's Gate;Indestructible Aura;Rapid Fire;Remove Enchantments;Enchantment Alteration;Glyph of Delusion;Part Water;Recall;Reverberation;Sea Kings' Blessing;Silhouette;Teleport;Chains of Mephistopheles;Glyph of Doom;Touch of Darkness;Transmutation;Backdraft;Disharmony;Dwarven Song;Feint;Glyph of Destruction;Avoid Fate;Eureka;Glyph of Reincarnation;Living Plane;Reincarnation;Subdue;Sylvan Paradise;Blood of the Martyr;Cleansing;Fasting;Festival;Fire and Brimstone;Martyr's Cry;Mana Vortex;Season of the Witch;Worms of the Earth;Sewers of Estark;";
/* A deck: lands by color, a curve of creatures, then spells. */
int deck_make(int cols,int size,int power,int*out){
	int n=0,lands=size*2/5,nc=0,cl[5];for(int c=0;c<5;c++)if(cols>>c&1)cl[nc++]=c;
	static const char*bas[]={"Plains","Island","Swamp","Mountain","Forest"};
	int used[MAXDEF];memset(used,0,sizeof used);
	for(int c=0;c<lands&&nc;c++)out[n++]=card_find(bas[cl[c%nc]]);
	int cre_=size*2/5,tries=0;
	while(n<size&&tries++<20000){
		int d=rn(ND);Def*x=&D[d];if(x->types&T_L||x->kw&K_TOKEN)continue;
		{char q[60];snprintf(q,60,";%s;",x->name);if(strstr(LEFT,q))continue;}
		if(x->color&~cols||(!x->color&&rn(4)))continue;
		bool c=x->types&T_C;if(c?cre_<=0:(cre_>0&&n<size-3))continue;
		int w=def_worth(d);if(c){if(power==0&&w>14)continue;if(power>1&&w<9&&rn(3))continue;if(x->cmc>5&&rn(2))continue;}
		else{
			if(HT(x,stasis)||HT(x,conversion)||HT(x,smoke)||HT(x,orb)||HT(x,gloom)||HT(x,barbs)||HT(x,terrain)||HT(x,wolf)||HT(x,fastbond)||HT(x,lich)||HT(x,wormst)||HT(x,vortex)||HT(x,seasont)||HT(x,fastingt)||HT(x,plane)||HT(x,flux)||HT(x,chains)||HT(x,sanctuary))continue;
			bool play=true;for(int k=0;k<x->nab;k++){int op=x->ab[k].op;if(op==O_lace||op==O_look||op==O_channel||op==O_cop||op==O_sacmana||op==O_simul||op==O_surge)play=false;if(power<2&&(op==O_wipe||op==O_balance))play=false;}
			if(!play)continue;
			if(power<3&&!*x->cost+(x->cmc==0))continue;
		}
		int lim=power>1?4:3;if(used[d]>=lim)continue;
		int k=1+rn(power>0?3:2);while(k-->0&&n<size&&used[d]<lim){used[d]++;out[n++]=d;if(c)cre_--;}
	}
	return n;
}
