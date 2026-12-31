/* The rules. The two agents (a player at the screen, the computer) answer through G.a[]. */
#include "game.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
Game G; Def D[MAXDEF]; int ND,duel_stake[2]={-1,-1};
static uint32_t rs=12345;
void rseed(uint32_t s){rs=s?s:1;}
uint32_t rnd(void){rs^=rs<<13;rs^=rs>>17;rs^=rs<<5;return rs;}
int rn(int n){return n>0?(int)(rnd()%(uint32_t)n):0;}
/* ------------------------------------------------------------ the table */
#define X(a) #a,
static const char*opn[]={OPS 0},*tgn[]={TGTS 0},*tan_[]={TAGS 0},*kwn[]={KWS 0},*fln[]={FLTS 0},*evn[]={EVS 0};
#undef X
static const char COL[]="WUBRG";
static const char*cur_="";
static int look(const char**t,const char*s){for(int i=0;t[i];i++)if(!strcmp(t[i],s))return i;fprintf(stderr,"cards: unknown word '%s' on %s\n",s,cur_);exit(3);}
static int colix(char c){const char*p=strchr(COL,c);return p&&c?(int)(p-COL):-1;}
static void kws(char*s,uint64_t*kw,uint8_t*pro,uint8_t*walk){
	char*sv;for(char*t=strtok_r(s," ,",&sv);t;t=strtok_r(0," ,",&sv)){
		if(!strncmp(t,"pro:",4))*pro|=1<<colix(t[4]);
		else if(!strncmp(t,"walk:",5))*walk|=1<<colix(t[5]);
		else if(!strcmp(t,"ramp3"))*kw|=KW(ramp1)|KW(ramp2);
		else if(strcmp(t,"-"))*kw|=1ull<<look(kwn,t);
	}
}
static uint64_t filt(char*s){uint64_t f=0;char*sv;for(char*t=strtok_r(s,".",&sv);t;t=strtok_r(0,".",&sv))f|=1ull<<look(fln,t);return f;}
static int numb(const char*s){static const char k[]="XMKNPSH";static const int v[]={XN,NM,NK,NN,NP,NS,NH};const char*q=*s?strchr(k,*s):0;return q?v[q-k]:atoi(s);}
static void arg(Eff*e,char*n){
	e->n=0;
	if(e->op==O_gain||e->op==O_pgain){e->arg=0;kws(n,&e->arg,&e->pr,&e->wk);return;}
	if(e->op==O_mana||e->op==O_manax||e->op==O_manac){
		if(!strncmp(n,"any",3)){e->arg=31;e->n=1;}else if(!strncmp(n,"one",3)){e->arg=31;e->n=(int16_t)atoi(n+3);}
		else if(*n<='9'){e->arg=32;e->n=(int16_t)atoi(n);}else if(*n=='C'){e->arg=32;}else{e->n=(int16_t)strlen(n);e->arg=1u<<colix(*n);if(n[1]=='0')e->n=0;}
		return;
	}
	if(e->op==O_wipe){e->arg=(uint8_t)*n;return;}
	if(e->op==O_token){for(char*z=n;*z;z++)if(*z==0x5f)*z=0x20;e->arg=(uint64_t)card_find(n);if((int)e->arg<0){fprintf(stderr,"cards: no token %s\n",n);exit(3);}e->n=1;return;}
	if(e->op==O_lace||e->op==O_tint){e->arg=(uint64_t)colix(*n);return;}
	if(e->op==O_cop){for(;*n;n++){int k=colix(*n);if(k>=0)e->arg|=1u<<k;else if(*n=='A')e->arg|=32;else if(*n=='*')e->arg|=64;else e->n2=*n;}return;}
	e->n=(int16_t)numb(n);char*s=strchr(n,'/');if(s)e->n2=(int16_t)numb(s+1);
}
static void tgts(Eff*e,char*s){char*d=strchr(s,'.');if(d){*d=0;e->f=filt(d+1);}e->tgt=(uint8_t)look(tgn,*s?s:"none");}
static void opline(Eff*e,char*t){
	char w[5][40]={{0}};sscanf(t," %39s %39s %39s %39s",w[0],w[1],w[2],w[3]);int k=0;
	if(!strcmp(w[0],"all")){e->all=1;k=1;}else if(!strncmp(w[0],"pick",4)){e->all=2;e->cnt=w[0][4]=='X'?99:(uint8_t)atoi(w[0]+4);k=1;}
	e->op=(uint16_t)look(opn,w[k]);arg(e,w[k+1]);tgts(e,w[k+2]);
}
static uint32_t flags(Eff*e,char**tp){
	char*t=*tp,*q=e->cost;static const char k[]="cafsgdrjyutnbo=&~#emzqvUEAB+w";
	static const uint32_t v[]={Q_SACC,Q_SACA,Q_SACF,Q_SACS,Q_SACG,Q_DISC,Q_DISR,Q_DISL,Q_LAST,Q_UPK,Q_MYT,Q_NEAR,Q_COMB,Q_ANY,Q_EXS,Q_TWICE,Q_ALLC,Q_TWOC,Q_GYC,Q_MAIN,Q_EXC,Q_SEVEN,Q_FOE,Q_ANYUP,Q_EOC,Q_ATT,Q_BLK,Q_HTAP,Q_RESTED};
	uint32_t r=0;
	for(;*t&&*t!=':';t++){const char*z;if(*t=='T')e->tap=1;else if(*t=='!')e->sac=1;else if(*t=='-')e->ctr=1;else if(*t=='@')e->once=1;else if(*t=='l'){e->life=(uint8_t)(*++t-'0');}else if(*t=='h');
		else if(*t=='U'&&t>*tp&&t[-1]=='%'){q--;r|=Q_ANYUP;}else if(*t=='B'&&t>*tp&&t[-1]=='%'){q--;r|=Q_BLK;}
		else if(*t!='U'&&*t!='B'&&(z=strchr(k,*t)))r|=v[z-k];else *q++=*t;}
	*q=0;*tp=*t?t+1:t;return r;
}
static void settag(Def*d,int t){d->tags[t>>5]|=1u<<(t&31);d->tagged=1;}
static void script(Def*d,char*s){
	char*sv;
	for(char*t=strtok_r(s,";",&sv);t;t=strtok_r(0,";",&sv)){
		while(*t==' ')t++;
		if(!*t)continue;
		if(!strncmp(t,"s ",2)){settag(d,look(tan_,t+2));continue;}
		if(!strncmp(t,"w ",2)){for(t+=2;*t;t++)d->only|=*t=='A'?Q_ATT:*t=='B'?Q_BLK:*t=='n'?Q_NEAR:*t=='t'?Q_MYT:*t=='P'?Q_LATE:*t=='U'?Q_FOEUP:Q_FOET;continue;}
		Eff*e=&d->ab[d->nab++];if(d->nab>MAXAB){fprintf(stderr,"cards: too many abilities on %s\n",d->name);exit(3);}
		memset(e,0,sizeof*e);char w[6][40]={{0}};
		if(!strncmp(t,"a ",2)){
			e->when=E_AURA;char*k=strchr(t+2,' ');sscanf(t+2,"%hd/%hd",&e->n,&e->n2);if(k)kws(k,&e->arg,&e->pr,&e->wk);
			continue;
		}
		if(!strncmp(t,"st ",3)){
			e->when=E_ST;sscanf(t+3,"%hd/%hd %39s %39s",&e->n,&e->n2,w[0],w[1]);kws(w[0],&e->arg,&e->pr,&e->wk);char*q=strchr(w[1],'.');if(q)e->f=filt(q+1);continue;
		}
		if(!strncmp(t,"& ",2)){e->when=E_AND;opline(e,t+2);continue;}
		if(!strncmp(t,"up ",3)||!strncmp(t,"on ",3)){
			bool up=*t=='u';e->when=up?E_UP:E_ON;sscanf(t+3,"%39s %39s %39s",w[0],w[1],w[2]);
			if(up)e->who=!strcmp(w[0],"me")?0:!strcmp(w[0],"each")?1:!strcmp(w[0],"host")?2:3;else e->ev=(uint8_t)look(evn,w[0]);
			t=t+3+strlen(w[0]);while(*t==' ')t++;
			if(!strcmp(w[1],"pay")||!strcmp(w[1],"may")){e->mode=w[1][0]=='p'?1:2;strcpy(e->cost,w[2]);t+=4+strlen(w[2]);while(*t==' ')t++;}
			opline(e,t);if(up&&e->tgt==TG_none)e->tgt=TG_you;
			continue;
		}
		if(!strncmp(t,"do ",3)){e->when=E_DO;t+=3;}
		else{e->when=E_AB;e->req=flags(e,&t);}
		opline(e,t);
	}
}
void cards_load(char*x){
	char*sv;ND=0;char set=' ';static char*sc[MAXDEF];
	for(char*l=strtok_r(x,"\n",&sv);l;l=strtok_r(0,"\n",&sv)){
		if(*l=='#'||!*l)continue;
		if(*l=='='){set=l[1];continue;}
		char*f[7];f[0]=l;for(int i=1;i<7;i++){char*b=strchr(f[i-1],'|');if(!b){fprintf(stderr,"cards: short line %s\n",f[0]);exit(3);}*b=0;f[i]=b+1;}
		if(ND>=MAXDEF){fprintf(stderr,"cards: too many\n");exit(3);}
		Def*d=&D[ND];memset(d,0,sizeof*d);d->name=cur_=f[0];if(strlen(f[1])>9){fprintf(stderr,"cards: long cost %s\n",f[0]);exit(3);}strcpy(d->cost,f[1]);d->text=f[6];d->set=set;
		char*t=f[2];
		for(;*t&&*t!=' '&&*t!='+';t++){if(*t=='G')d->leg=1;else if(*t=='W')d->world=1;else d->types|=*t=='C'?T_C:*t=='A'?T_A:*t=='E'?T_E:*t=='I'?T_I:*t=='S'?T_S:T_L;}
		if(*t=='+'){d->aura=(uint8_t)t[1];t+=2;if(*t=='.'){char b[60];int n=0;t++;while(*t&&*t!=' '&&n<59)b[n++]=*t++;b[n]=0;d->af=filt(b);}}
		d->sub=*t?t+1:"";
		if(d->types&T_L&&*d->sub!='='){for(const char*c=d->sub;*c;c++)d->land|=1<<colix(*c);if(*d->sub&&!d->sub[1])d->kw|=K_BASIC;d->sub="";}
		if(*f[3])sscanf(f[3],"%hhd/%hhd",&d->p,&d->t);
		if(strcmp(f[4],"land")){kws(f[4],&d->kw,&d->pro,&d->walk);}
		for(char*c=d->cost;*c;c++){int k=colix(*c);if(k>=0){d->color|=1<<k;d->cmc++;}else if(*c!='X')d->cmc+=*c-'0';}
		sc[ND++]=f[5];
	}
	for(int i=0;i<ND;i++)if(strcmp(sc[i],"land")){cur_=D[i].name;script(&D[i],sc[i]);}
	int dm=card_find("Minor Demon");if(dm>=0)D[dm].color=1<<B|1<<R;
	dm=card_find("Sand Warrior");if(dm>=0)D[dm].color=1<<R|1<<GR|1<<W;
	dm=card_find("Stangg Twin");if(dm>=0)D[dm].color=1<<R|1<<GR;
	dm=card_find("Wolf of the Hunt");if(dm>=0)D[dm].color=1<<GR;
	dm=card_find("Rukh");if(dm>=0)D[dm].color=1<<R;
	dm=card_find("Spawn of Azar");if(dm>=0)D[dm].color=1<<B;
}
int card_find(const char*n){for(int i=0;i<ND;i++)if(!strcmp(D[i].name,n))return i;return -1;}
/* ------------------------------------------------------------ zones */
static void ev(int e,int a,int b,const char*s){if(G.ev)G.ev(e,a,b,s);}
static void add(List*l,int c){if(l->n<MAXC)l->c[l->n++]=(int16_t)c;}
static bool del(List*l,int c){for(int i=0;i<l->n;i++)if(l->c[i]==c){memmove(l->c+i,l->c+i+1,(size_t)(l->n-i-1)*2);l->n--;return true;}return false;}
static List*zl(int z,int p){return z==Z_LIB?&G.lib[p]:z==Z_HAND?&G.hand[p]:z==Z_GY?&G.gy[p]:z==Z_ANTE?&G.ante[p]:z==Z_BF?&G.bf:0;}
static void damage(int src,int tgt,int n,bool combat);
static void fire(int e,int i,int oth,int n);
static void fireall(int e,int oth,int n);
static void lose(int p);
static void enter(int i,int p);
static void check(void);
static int token(int p,int def);
static bool pay(int p,const char*cost,int x,int skip,bool bx,bool dry);
static void draw(int p,int n);
static void destroy(int i,bool noreg);
static bool isw(int i){return strstr(DF(i)->sub,"Wall")!=0||G.c[i].mark==6;}
static bool istok(int i){return D[G.c[i].odef].kw&K_TOKEN;}
static void heal(int p,int n){if(n<=0)return;if(nstat(S_lich,p))draw(p,n);else G.life[p]+=n;}
static bool same_(int m,int a){return m>=0&&(m==a||(G.c[m].band&&G.c[m].band==G.c[a].band));}
static bool fights(int b,int a){Card*x=&G.c[b];return G.c[a].atk&&x->blk>=0&&(same_(x->blk,a)||same_(x->blk2,a)||(x->blkall&&can_block(b,a)));}
static void died(int i){
	Card*c=&G.c[i];int own=c->ctl;
	fire(V_dies,i,-1,c->dmg);
	if(c->types&T_C){
		G.died++;
		for(int k=0;k<G.bf.n;k++){int j=G.bf.c[k];if(tag(j,S_bond)&&G.c[j].host==i)damage(j,PL(own),c->t,false);}
		if(c->sengir>=0&&G.c[c->sengir].zone==Z_BF)G.c[c->sengir].ctr++;
		for(int k=0;k<G.bf.n;k++){int j=G.bf.c[k];if(tag(j,S_soulnet)){int p=G.c[j].ctl;extern void charm(int,int);charm(p,j);}}
		if(c->reinc){int p=c->owner,b=-1;for(int k=0;k<G.gy[p].n;k++){int j=G.gy[p].c[k];if(DF(j)->types&T_C&&j!=i&&(b<0||DF(j)->cmc>DF(b)->cmc))b=j;}if(b>=0)enter(b,p);}
		if(c->tie>=0&&c->mark!=9&&G.c[c->tie].zone==Z_BF)destroy(c->tie,true);
		fireall(V_credies,i,0);
	}
	if(c->types&T_A)fireall(V_artdies,i,0);
	if(c->types&T_L)for(int k=0;k<G.bf.n;k++)if(tag(G.bf.c[k],S_dingus))damage(G.bf.c[k],PL(own),2,false);
}
static void fresh(Card*c){c->host=c->blk=c->blk2=c->sengir=c->lent=c->link=c->by=c->tie=c->fby=c->dive=c->wby=-1;for(int k=0;k<4;k++)c->hitby[k]=-1;c->sp=c->st=c->psp=c->pst=NOSET;}
static void move(int i,int z){
	Card*c=&G.c[i];List*l=zl(c->zone,c->owner);bool leave=c->zone==Z_BF,dies=leave&&z==Z_GY;
	if(dies&&tag(i,S_exiledies))z=Z_EX;
	if(dies&&tag(i,S_phoenix)){z=Z_HAND;}
	if(l)del(l,i);
	c->zone=(uint8_t)z;if(dies)died(i);
	if(leave){
		fire(V_leaves,i,-1,0);
		if(dies)for(int k=0;k<G.bf.n;k++){int j=G.bf.c[k];if(G.c[j].host==i){fire(V_hostdies,j,i,0);k=k<G.bf.n?k:G.bf.n;}}
		if(tag(i,S_lich)&&z==Z_GY)lose(c->ctl);
	}
	if(leave||z==Z_BF){
		uint8_t o=c->owner,ow=c->own0,ct=z==Z_BF?c->ctl0:o;int16_t h=c->host,od=c->odef;uint8_t ch=c->choice;
		if(leave){c->def=od;h=-1;ch=0;}
		int16_t df=c->def;memset(c,0,sizeof*c);fresh(c);c->def=df;c->odef=od;c->owner=o;c->own0=ow;c->ctl=c->ctl0=ct;c->zone=(uint8_t)z;c->host=h;c->choice=ch;c->sick=1;
		if(dies&&z==Z_HAND)c->wait=2;
	}
	if(D[c->odef].kw&K_TOKEN&&z!=Z_BF){c->zone=Z_NONE;return;}
	if((l=zl(z,c->owner)))add(l,i);
}
int nstat(int t,int who){int n=0;for(int k=0;k<G.bf.n;k++){int i=G.bf.c[k];if(tag(i,t)&&(who<0||G.c[i].ctl==who))n++;}return n;}
static int lands(int p,int col){int n=0;for(int k=0;k<G.bf.n;k++){Card*c=&G.c[G.bf.c[k]];if(c->ctl==p&&c->types&T_L&&c->land>>col&1)n++;}return n;}
static int count(int p,int ty){int n=0;for(int k=0;k<G.bf.n;k++){Card*c=&G.c[G.bf.c[k]];if(c->ctl==p&&c->types&ty)n++;}return n;}
static int ncol(int p,int col){int n=0;for(int k=0;k<G.bf.n;k++){Card*c=&G.c[G.bf.c[k]];if(c->ctl==p&&c->color>>col&1&&!istok(G.bf.c[k]))n++;}return n;}
static bool enchanted(int i){for(int k=0;k<G.bf.n;k++)if(G.c[G.bf.c[k]].host==i)return true;return false;}
static bool named(int i,const char*n){return !strcmp(DF(i)->name,n);}
/* does card or spell t fit the filter; several colors mean any of them */
bool match(int p,int src,int t,uint64_t f,int x){
	if(!f)return true;
	if(ISPL(t))return !(f&FL(attd))||G.attd[t-1000];
	bool st=ISST(t);Item*s=st?&G.st[t-2000]:0;int i=st?s->card:t;if(i<0)return false;Card*c=&G.c[i];Def*d=st?&D[s->def]:DF(i);bool bf=!st&&c->zone==Z_BF;
	int ty=bf?c->types:d->types,col=bf?c->color:d->color,ct=st?s->p:bf?c->ctl:c->owner;const char*sub=d->sub;
	#define NO(a,b) if(f&FL(a)&&!(b))return false
	if(f&31&&!(f&31&(uint64_t)col))return false;
	NO(noB,!(col>>B&1));NO(noW,!(col&1));NO(fly,c->kw&K_FLY);NO(nofly,!(c->kw&K_FLY));NO(atk,c->atk);NO(blk,c->blk>=0);NO(fight,c->atk||c->blk>=0);NO(tapped,c->tapped);NO(untapped,!c->tapped);
	NO(opp,ct!=p);NO(own,ct==p);NO(nonart,!(ty&T_A));NO(art,ty&T_A);NO(leg,d->leg);NO(wall,isw(i));NO(nowall,!isw(i));NO(enchd,enchanted(i));NO(bare,!enchanted(i));
	NO(plains,c->land&1);NO(isl,c->land>>U&1);NO(swamp,c->land>>B&1);NO(mount,c->land>>R&1);NO(forest,c->land>>GR&1);
	NO(djinn,strstr(sub,"Djinn")||strstr(sub,"Efreet"));NO(goblin,strstr(sub,"Goblin"));NO(dwarf,strstr(sub,"Dwar"));NO(orc,strstr(sub,"Orc"));NO(kobold,strstr(sub,"Kobold"));NO(keep,named(i,"Kobolds of Kher Keep"));NO(eleph,strstr(sub,"Elephant"));NO(asm,has_tag(d,S_factory));
	NO(weak,c->p<=2);NO(other,i!=src);NO(one,c->p==1&&c->t==1);NO(weaker,src>=0&&c->p<=G.c[src].p);NO(light,src>=0&&c->t<G.c[src].p);NO(islw,c->walk>>U&1);NO(basic,d->kw&K_BASIC);
	NO(cre,ty&T_C);NO(noncre,!(ty&T_C));NO(inst,ty&T_I);NO(ench,ty&T_E);NO(is,ty&(T_I|T_S));NO(ia,ty&T_I||d->aura);
	NO(mine,s&&s->tgt>=0&&s->tgt<1000&&G.c[s->tgt].zone==Z_BF&&G.c[s->tgt].ctl==p);NO(tok,!istok(i));NO(tough3,c->t<=3);NO(cmcx,x<0||d->cmc==x);
	NO(foe,src>=0&&(fights(i,src)||fights(src,i)));NO(onland,c->host>=0&&G.c[c->host].types&T_L);NO(onown,c->host>=0&&G.c[c->host].ctl==p&&G.c[c->host].types&T_C);
	NO(dmgd,c->dmg>0);NO(walled,c->walled);NO(tb,c->tapped||c->blk>=0);NO(redm,col>>R&1||c->land>>R&1);NO(blui,col>>U&1||c->land>>U&1);
	if(f&FL(kill)){Eff*e=s&&s->ab<0?spell_eff(i):0;if(!e||!((e->op==O_wipe&&strchr("LWU",(int)e->arg))||((e->op==O_destroy||e->op==O_bury)&&(e->all||(s->tgt>=0&&s->tgt<1000&&G.c[s->tgt].types&T_L&&G.c[s->tgt].ctl==p)))))return false;}
	return true;
}
/* Everything a card is right now, worked out from scratch. */
void recalc(void){
	static int16_t st[MAXC];int ns=0;
	for(int k=0;k<G.bf.n;k++){
		int i=G.bf.c[k];Card*c=&G.c[i];Def*d=&D[c->def];
		c->types=d->types|(c->mfr?T_A:0);c->color=c->tint?(uint8_t)(c->tint&31):c->lace?(uint8_t)(1<<(c->lace-1)):d->color;c->land=c->mire?1<<B:d->land;c->kw=d->kw|c->ekw|c->pkw;c->pro=d->pro|c->epro|c->ppro;c->walk=d->walk|c->ewalk|c->tillw;c->p=d->p;c->t=d->t;
		if(c->hk){int a=c->hk>>4,b=c->hk&7;if(c->land>>a&1)c->land=(uint8_t)((c->land&~(1<<a))|1<<b);if(c->walk>>a&1)c->walk=(uint8_t)((c->walk&~(1<<a))|1<<b);}
		if(c->sl){int a=c->sl>>4,b=c->sl&7;if(c->pro>>a&1)c->pro=(uint8_t)((c->pro&~(1<<a))|1<<b);}
		if(tag(i,S_vesuvan)||(D[c->odef].tags[S_vesuvan>>5]>>(S_vesuvan&31)&1))c->color=1<<U;
		int ct=c->ctl0;
		if(c->lent>=0){Card*l=&G.c[c->lent];if(l->zone!=Z_BF||(c->lentk>=2&&!l->tapped)||(c->lentk==3&&c->ani==0&&l->p<c->bp+d->p)||l->ctl!=l->ctl0)c->lent=-1;else ct=l->ctl0;}
		for(int q=0;q<G.bf.n;q++){int j=G.bf.c[q];if(G.c[j].host==i&&tag(j,S_control))ct=G.c[j].ctl0;}
		if(c->eotctl)ct=c->eotctl-1;
		if(ct!=c->ctl){c->ctl=(uint8_t)ct;c->sick=1;c->atk=0;c->blk=c->blk2=-1;}
		for(int q=0;q<d->nab;q++)if(d->ab[q].when==E_ST){st[ns++]=(int16_t)i;break;}
	}
	bool conv=nstat(S_conversion,-1)>0,moon=nstat(S_moon,-1)>0;
	for(int k=0;k<G.bf.n;k++){
		int i=G.bf.c[k];Card*c=&G.c[i];
		if(c->types&T_L){
			if(moon&&!(D[c->def].kw&K_BASIC))c->land=1<<R;
			if(c->fby>=0){if(G.c[c->fby].zone==Z_BF)c->land=1<<GR;else c->fby=-1;}
			for(int q=0;q<G.bf.n;q++){int j=G.bf.c[q];if(G.c[j].host==i){if(tag(j,S_presence))c->land=1<<B;if(tag(j,S_terrain))c->land=(uint8_t)(1<<G.c[j].choice);}}
			if(conv&&c->land>>R&1)c->land=(uint8_t)((c->land&~(1<<R))|1<<W);
		}
	}
	bool ll=nstat(S_livinglands,-1)>0,ko=nstat(S_kormus,-1)>0,pl=nstat(S_plane,-1)>0,song=nstat(S_song,-1)>0;
	int rats=nstat(S_rats,-1);
	int cru=nstat(S_crusade,-1),bad=nstat(S_badmoon,-1),gau=nstat(S_gauntlet,-1);
	for(int k=0;k<G.bf.n;k++){
		int i=G.bf.c[k];Card*c=&G.c[i];
		if(c->types&T_L&&(pl||(ll&&c->land>>GR&1)||(ko&&c->land>>B&1))){c->types|=T_C;c->p=c->t=1;if(ko&&c->land>>B&1)c->color=1<<B;}
		if(song&&c->types&T_A&&!(c->types&T_C)){c->types|=T_C;c->p=c->t=(int16_t)D[c->def].cmc;c->kw=0;}
		if(c->ani){c->types|=T_C;if(!(D[c->def].types&T_L))c->types|=T_A;c->p=c->ani==200?0:c->ani;c->t=c->anit;}
		if(c->tilla&&!(c->types&T_C)){c->types|=T_C;c->p=c->t=(int16_t)D[c->def].cmc;}
		for(int q=0;q<G.bf.n;q++){int j=G.bf.c[q];if(G.c[j].host==i&&tag(j,S_animate)&&!(c->types&T_C)){c->types|=T_C;c->p=c->t=(int16_t)D[c->def].cmc;}}
	}
	int war[2]={0,0},vo[2]={0,0};
	for(int k=0;k<G.bf.n;k++){int i=G.bf.c[k];Card*c=&G.c[i];if(c->types&T_C){if(!isw(i))war[c->ctl]++;if(!(c->types&T_A)&&!(c->color&1))vo[c->ctl]=1;}}
	for(int k=0;k<G.bf.n;k++){
		int i=G.bf.c[k];Card*c=&G.c[i];if(!(c->types&T_C))continue;
		const char*sub=DF(i)->sub;int me=c->ctl,op=!me;
		#define TG(a) tag(i,S_##a)
		if(D[c->def].tagged){
			if(TG(swamps))c->p=c->t=(int16_t)lands(me,B);
			if(TG(rats))c->p=c->t=(int16_t)rats;
			if(TG(warlord))c->p=c->t=(int16_t)war[me];
			if(TG(dakkon))c->p=c->t=(int16_t)count(me,T_L);
			if(TG(liege))c->p=c->t=(int16_t)lands(c->atk?op:me,GR);
			if(TG(mob)&&G.turn==me){int n=lands(op,B);c->p+=n;c->t+=n;}
			if(TG(avenger)){int n=1+count(op,T_A);c->p=c->t=(int16_t)n;}
			if(TG(people))c->t=(int16_t)lands(me,GR);
			if(TG(sedge)&&lands(me,B)){c->p++;c->t++;}
			if(TG(kird)&&lands(me,GR)){c->p++;c->t+=2;}
			if(TG(waterwurm)&&lands(op,U))c->t++;
			if(TG(tortoise)&&!c->tapped)c->t+=3;
			if(TG(guardians)&&ncol(op,R)){c->p++;c->t++;}
			if(TG(bogardan)&&ncol(op,W)){c->p++;c->t++;}
			if(TG(wombat))for(int q=0;q<G.bf.n;q++)if(G.c[G.bf.c[q]].host==i){c->p+=2;c->t+=2;}
		}
		if(c->psp!=NOSET)c->p=c->psp;
		if(c->pst!=NOSET)c->t=c->pst;
		if(c->sp!=NOSET)c->p=c->sp;
		if(c->st!=NOSET)c->t=c->st;
		c->p+=c->ep+c->bp;c->t+=c->et+c->bt;
		if(TG(clock))c->p+=c->ctr;else if(!TG(ghoul)&&!TG(charge)){c->p+=c->ctr;c->t+=c->ctr;}
		int a=(c->color>>W&1?cru:0)+(c->color>>B&1?bad:0)+(c->color>>R&1?gau:0);
		if(!vo[me])a+=nstat(S_voices,me);
		if(!c->tapped)c->t+=2*nstat(S_castle,me);
		if(c->atk)c->p+=nstat(S_oriflamme,me);
		for(int q=0;q<G.bf.n;q++){
			int j=G.bf.c[q];Card*g=&G.c[j];if(j==i)continue;Def*d=DF(j);
			if(d->tagged){
				if(tag(j,S_lordmer)&&strstr(sub,"Merfolk")){a++;c->walk|=1<<U;}
				if(tag(j,S_goblinking)&&strstr(sub,"Goblin")){a++;c->walk|=1<<R;}
				if(tag(j,S_zombiemaster)&&strstr(sub,"Zombie"))c->walk|=1<<B;
				if((tag(j,S_caves)||tag(j,S_shrine))&&g->host>=0&&DF(g->host)->kw&K_BASIC&&G.c[g->host].land>>R&1&&strstr(sub,"Goblin")){if(tag(j,S_caves))c->t+=2;else c->p++;}
				if(tag(j,S_jihad)&&c->color&1&&ncol(!g->ctl,g->choice)){c->p+=2;c->t++;}
				if(tag(j,S_stay)&&g->link==i){if(g->tapped)for(int e=0;e<d->nab;e++)if(d->ab[e].op==O_gear){c->p+=d->ab[e].n;c->t+=d->ab[e].n2;}}
			}
			if(g->host==i){
				for(int e=0;e<d->nab;e++)if(d->ab[e].when==E_AURA){c->p+=d->ab[e].n;c->t+=d->ab[e].n2;c->kw|=d->ab[e].arg;c->pro|=d->ab[e].pr;c->walk|=d->ab[e].wk;}
				if(tag(j,S_wolf)){int f=lands(g->ctl,GR);c->p+=f/2;c->t+=(f+1)/2;}
				if(tag(j,S_cloak)&&!c->tapped)c->kw|=KW(shroud);
			}
		}
		for(int q=0;q<ns;q++){Def*d=DF(st[q]);for(int e=0;e<d->nab;e++)if(d->ab[e].when==E_ST&&match(G.c[st[q]].ctl,st[q],i,d->ab[e].f,-1)){c->p+=d->ab[e].n;c->t+=d->ab[e].n2;c->kw|=d->ab[e].arg;c->walk|=d->ab[e].wk;}}
		c->p+=a;c->t+=a;
		if(c->swap)
		{int z=c->p;c->p=c->t;c->t=(int16_t)z;}
		if(c->kw&KW(nofly))c->kw&=~K_FLY;
		if(c->kw&KW(nofirst))c->kw&=~K_FIRST;
		if(c->kw&KW(noband))c->kw&=~KW(band);
		if(c->kw&KW(nodef))c->kw&=~K_DEF;
		if(c->kw&KW(nowalk))c->walk=0;
	}
}
/* ------------------------------------------------------------ mana */
typedef struct{int16_t src;uint8_t mask,used,col;}Unit;
static bool urza(int p){int m=0;for(int k=0;k<G.bf.n;k++){int i=G.bf.c[k];if(G.c[i].ctl==p&&tag(i,S_urza))m|=named(i,"Urza's Mine")?1:named(i,"Urza's Tower")?2:4;}return m==7;}
static int units(int p,int skip,Unit*u){
	int n=0;bool sun=nstat(S_sunglasses,p)>0;int fl=nstat(S_flare,-1),ga=nstat(S_gauntlet,-1);
	for(int k=0;k<G.bf.n;k++){
		int i=G.bf.c[k];Card*c=&G.c[i];if(c->ctl!=p||c->tapped||i==skip)continue;
		if(c->types&T_C&&c->sick&&!(c->kw&K_HASTE))continue;
		int m=0,q=0;
		if(tag(i,S_workshop)&&!G.payart&&!c->land)continue;
		if(c->types&T_L&&c->land){m=c->land;q=1+fl;if(c->land>>R&1&&ga)q+=ga;if(c->dull)m=32;}
		else if(tag(i,S_urza)&&urza(p)){m=32;q=(named(i,"Urza's Tower")?3:2)+fl;}
		else if(tag(i,S_gem)){m=1<<c->choice;q=1+fl;}
		else if(tag(i,S_fellwar)){for(int z=0;z<G.bf.n;z++){Card*l=&G.c[G.bf.c[z]];if(l->ctl!=p&&l->types&T_L){m|=l->land;for(int e=0;e<DF(G.bf.c[z])->nab;e++)if(DF(G.bf.c[z])->ab[e].op==O_mana)m|=(int)DF(G.bf.c[z])->ab[e].arg&31;}}q=m?1:0;}
		else{Def*d=DF(i);if(d->kw&K_NOUNTAP)continue;for(int e=0;e<d->nab;e++){Eff*x=&d->ab[e];if(x->when==E_AB&&x->op==O_mana&&x->tap&&!x->sac&&!*x->cost){m=(int)x->arg;q=x->n+(c->types&T_L?fl:0);}}}
		if(c->types&T_L&&G.deep[p])m=1<<U;
		if(sun&&m>>W&1)m|=1<<R;
		if(G.payspell&&G.north[p])m=63;
		for(;q-->0&&n<240;)u[n++]=(Unit){(int16_t)i,(uint8_t)m,0,0};
		if(c->types&T_L)for(int z=0;z<G.bf.n;z++)if(G.c[G.bf.c[z]].host==i&&tag(G.bf.c[z],S_wild)&&n<240)u[n++]=(Unit){(int16_t)i,1<<GR,0,0};
	}
	return n;
}
static void parse(const char*s,int x,bool bx,int*pip,int*gen){
	memset(pip,0,20);*gen=0;
	for(;*s;s++){int k=colix(*s);if(k>=0)pip[k]++;else if(*s=='X'){if(bx)pip[B]+=x;else *gen+=x;}else *gen+=*s-'0';}
}
static Unit U_[256];static int nu,own[256];static int np,pc[512];
static bool aug(int q,uint8_t*seen){
	for(int j=0;j<nu;j++)if(U_[j].mask>>pc[q]&1&&!seen[j]){seen[j]=1;if(own[j]<0||aug(own[j],seen)){own[j]=q;return true;}}
	return false;
}
static int bits(int m){int n=0;for(;m;m&=m-1)n++;return n;}
static int ucmp(const void*a,const void*b){const Unit*x=a,*y=b;int c=(G.c[x->src].types&T_C)-(G.c[y->src].types&T_C);return c?c:bits(x->mask)-bits(y->mask);}
static void hurtland(int p,int i);
void ev_tap(int i);
void ev_tap(int i){
	if(G.c[i].tapped)return;
	G.c[i].tapped=1;Card*c=&G.c[i];fire(V_tap,i,i,0);
	for(int k=0;k<G.bf.n;k++)if(G.c[G.bf.c[k]].host==i)fire(V_tap,G.bf.c[k],i,0);
	if(c->types&T_A)fireall(V_atap,i,0);
	if(!(c->types&T_L)||c->zone!=Z_BF)return;
	for(int k=0;k<G.bf.n;k++){
		int j=G.bf.c[k];
		if(tag(j,S_venom)&&G.c[j].host==i)damage(j,PL(c->ctl),2,false);
		if(tag(j,S_lifetap)&&G.c[j].ctl!=c->ctl&&c->land>>GR&1)heal(G.c[j].ctl,1);
		if(tag(j,S_lifeblood)&&G.c[j].ctl!=c->ctl&&c->land>>R&1)heal(G.c[j].ctl,1);
	}
}
static void hurtland(int p,int i){(void)i;for(int k=0;k<G.bf.n;k++)if(tag(G.bf.c[k],S_barbs))damage(G.bf.c[k],PL(p),1,false);}
/* Pays from the pool, then with the fewest sources that can do it. */
static bool pay(int p,const char*cost,int x,int skip,bool bx,bool dry){
	int pip[5],gen,pool[6];parse(cost,x,bx,pip,&gen);memcpy(pool,G.pool[p],sizeof pool);
	np=0;for(int c=0;c<5;c++)while(pip[c]>0){if(pool[c]){pool[c]--;}else{if(np>=240)return false;pc[np++]=c;}pip[c]--;}
	while(gen>0){int c=CL;while(c>=0&&!pool[c])c--;if(c<0)break;pool[c]--;gen--;}
	nu=units(p,skip,U_);if(nu<np+gen)return false;
	qsort(U_,(size_t)nu,sizeof(Unit),ucmp);
	for(int j=0;j<nu;j++)own[j]=-1;
	for(int q=0;q<np;q++){uint8_t seen[256]={0};if(!aug(q,seen))return false;}
	if(dry)return true;
	for(int j=0;j<nu;j++)if(own[j]>=0){U_[j].used=1;U_[j].col=(uint8_t)pc[own[j]];}
	/* the rest of a source already in use first, then small ones, then big ones */
	for(int pass=0;pass<3&&gen>0;pass++)for(int j=0;j<nu&&gen>0;j++)if(!U_[j].used){
		int same=0,size=0;for(int k=0;k<nu;k++)if(U_[k].src==U_[j].src){size++;if(U_[k].used)same=1;}
		if(pass==0?same:pass==1?size==1:1){U_[j].used=2;gen--;if(pass==2)pass=-1;if(pass<0)break;}
	}
	int lo[6];memcpy(lo,pool,sizeof lo);
	for(int j=0;j<nu;j++){
		int src=U_[j].src;bool any=false;for(int k=0;k<nu;k++)if(U_[k].src==src&&U_[k].used)any=true;
		if(!any)continue;
		if(!U_[j].used){int c=0;while(c<5&&!(U_[j].mask>>c&1))c++;lo[c]++;}
	}
	memcpy(G.pool[p],lo,sizeof lo);
	for(int j=0;j<nu;j++)if(U_[j].used){int s=U_[j].src;if(!G.c[s].tapped){bool l=G.c[s].types&T_L;ev_tap(s);fire(V_mana,s,s,0);if(tag(s,S_gem))G.c[s].choice=(uint8_t)rn(5);if(l)hurtland(p,s);}}
	return true;
}
bool can_pay(int p,const char*c,int x,int skip,bool bx){return pay(p,c,x,skip,bx,true);}
int max_x(int p,const char*c,int skip,bool bx){int x=0;while(x<40&&pay(p,c,x+1,skip,bx,true))x++;return x;}
int mana_now(int p){Unit u[256];int n=units(p,-1,u);for(int i=0;i<6;i++)n+=G.pool[p][i];return n;}
void charm(int p,int j){if(can_pay(p,"1",0,-1,false)&&G.a[p]->yes(p,"Pay 1 to gain 1 life?",j)&&pay(p,"1",0,-1,false,false))heal(p,1);}
/* ------------------------------------------------------------ damage and death */
static int colorof(int src){return src<0?0:G.c[src].zone==Z_BF?G.c[src].color:D[G.c[src].def].color;}
static bool isart(int src){return src>=0&&(G.c[src].zone==Z_BF?G.c[src].types:DF(src)->types)&T_A;}
static void lose(int p){if(!G.over){G.over=1;G.winner=!p;}}
static void discard(int p,int i){
	if(nstat(S_leng,p)&&G.phase!=P_END&&G.a[p]->yes(p,"Put it on top of your library?",i)){move(i,Z_LIB);return;}
	bool pu=tag(i,S_purge)&&G.actor==!p;move(i,Z_GY);if(pu)G.life[!p]-=5;
}
static void draw(int p,int n){
	while(n-->0&&!G.over){
		if(nstat(S_chains,-1)&&!G.step){if(G.hand[p].n){static List l;l=G.hand[p];int i=G.a[p]->pick(p,"Discard a card",&l,false);discard(p,i<0?l.c[0]:i);}else{if(G.lib[p].n)move(G.lib[p].c[G.lib[p].n-1],Z_GY);continue;}}
		G.step=0;
		if(G.ring[p]){G.ring[p]--;int d=G.a[p]->name(p,"Which card do you wish for?");if(d>=0&&G.nc<MAXC){int i=G.nc++;Card*c=&G.c[i];memset(c,0,sizeof*c);fresh(c);c->def=c->odef=(int16_t)d;c->owner=c->ctl=c->ctl0=(uint8_t)p;c->own0=2;c->zone=Z_HAND;add(&G.hand[p],i);continue;}}
		if(!G.lib[p].n){lose(p);return;}
		int i=G.lib[p].c[G.lib[p].n-1];
		if(G.lamp[p]){static List l;l.n=0;for(int k=G.lib[p].n-1;k>=0&&l.n<G.lamp[p];k--)add(&l,G.lib[p].c[k]);G.lamp[p]=0;int t=G.a[p]->pick(p,"Take which card?",&l,false);if(t>=0)i=t;
			for(int k=0;k<l.n;k++)if(l.c[k]!=i){del(&G.lib[p],l.c[k]);memmove(G.lib[p].c+1,G.lib[p].c,(size_t)G.lib[p].n*2);G.lib[p].c[0]=l.c[k];G.lib[p].n++;}}
		move(i,Z_HAND);G.last[p]=i;fireall(V_odraw,PL(p),1);
		for(int k=0;k<G.bf.n;k++)if(tag(G.bf.c[k],S_fastingt)&&G.c[G.bf.c[k]].ctl==p){destroy(G.bf.c[k],true);break;}
	}
}
static bool shmatch(Shield*s,int src){return s->mask&64||s->mask&colorof(src)||(s->mask&32&&isart(src));}
bool shielded_from(int p,int m){for(int k=0;k<G.nsh[p];k++)if(G.sh[p][k].mask&(m|64))return true;return false;}
static void sac_some(int p,int type,int n,const char*why,int not_);
static void damage(int src,int t,int n,bool combat){
	if(n<=0||G.over)return;
	if(G.rev&&!combat){t=PL(G.rev-1);}
	Card*s=src>=0?&G.c[src]:0;int col=colorof(src);bool sb=s&&s->zone==Z_BF;
	if(sb&&(s->kw&KW(nodeal)||(combat&&s->kw&KW(nocd))))return;
	if(sb&&DF(src)->aura)sb=true;
	if(ISPL(t)){
		int p=t-1000;
		if(sb&&s->types&T_C){if(G.scare[p]&&s->kw&K_FLY)return;if(G.carpet[p]&&s->atk&&!(s->kw&K_FLY))return;if(s->dive>=0&&G.c[s->dive].zone==Z_BF&&G.c[s->dive].ctl==p){int d=s->dive;damage(src,d,n,false);return;}}
		if(nstat(S_foret,p)&&n>2&&src>=0&&DF(src)->types&(T_I|T_S))n=2;
		for(int k=0;k<G.nsh[p];k++){
			Shield q=G.sh[p][k];if(!shmatch(&q,src)||(q.kind=='f'&&(!combat||n<2)))continue;
			memmove(&G.sh[p][k],&G.sh[p][k+1],(size_t)(G.nsh[p]-k-1)*sizeof q);G.nsh[p]--;ev(EV_SAY,src,p,q.kind=='h'||q.kind=='f'?"Softened":"Prevented");
			if(q.kind=='h'){n-=(n+1)/2;break;}
			if(q.kind=='f'){n=1;break;}
			if(q.kind=='e'){if(s)damage(q.src,PL(sb?s->ctl:s->owner),n,false);break;}
			if(q.kind=='v')heal(p,n);
			if(q.kind=='p'){static List l;l.n=0;for(int z=0;z<G.bf.n;z++)if(G.c[G.bf.c[z]].types&T_C)add(&l,G.bf.c[z]);if(l.n){int d=G.a[!p]->pick(!p,"Damage which creature?",&l,false);damage(src,d<0?l.c[0]:d,n,false);}}
			return;
		}
		if(combat)for(int k=0;k<G.bf.n;k++){int i=G.bf.c[k];if(tag(i,S_bodyguard)&&G.c[i].ctl==p&&!G.c[i].tapped){damage(src,i,n,false);return;}}
		if(isart(src))for(int k=0;k<G.bf.n;k++){int i=G.bf.c[k];if(tag(i,S_martyrs)&&G.c[i].ctl==p&&!G.c[i].tapped&&i!=src){damage(src,i,n,false);return;}}
		int v=n<G.prev[p]?n:G.prev[p];G.prev[p]-=v;n-=v;if(!n)return;
		if(nstat(S_ali,p)&&G.life[p]-n<1)n=G.life[p]>1?G.life[p]-1:0;
		G.life[p]-=n;G.hurt[p]+=n;if(isart(src))G.arth[p]+=n;
		if(src>=0&&DF(src)->types&T_S&&n>G.sorc[!p])G.sorc[!p]=n;
		ev(EV_DAMAGE,t,n,0);
		if(sb){
			s->fell|=1<<p;
			if(tag(src,S_hypno)&&s->ctl!=p&&G.hand[p].n)discard(p,G.hand[p].c[rn(G.hand[p].n)]);
			fire(V_dealt,src,t,n);fire(V_hitp,src,t,n);
			for(int k=0;k<G.bf.n;k++){int j=G.bf.c[k];if(G.c[j].host==src){if(DF(j)->nab&&DF(j)->ab[0].op==O_leech&&G.c[j].ctl==p)damage(j,PL(s->ctl),n,false);else fire(V_dealt,j,t,n);}}
		}
		for(int k=0;k<G.bf.n;k++)if(G.c[G.bf.c[k]].ctl==p)fire(V_hurt,G.bf.c[k],t,n);
		if(nstat(S_lich,p)){int have=0;for(int k=0;k<G.bf.n;k++)if(G.c[G.bf.c[k]].ctl==p&&!istok(G.bf.c[k]))have++;if(have<n)lose(p);else sac_some(p,63,n,"Give up something",-1);}
		return;
	}
	Card*c=&G.c[t];if(c->zone!=Z_BF||!(c->types&T_C)||c->pro&col)return;
	uint64_t k=c->kw;
	if(k&KW(nodmg)||(combat&&k&KW(nocdt))||(k&KW(nodmgsp)&&!combat)||(k&KW(nodmgart)&&isart(src)))return;
	if(sb&&s->types&T_C&&(k&KW(nodmgcre)||(k&KW(nodmgartc)&&s->types&T_A)||(k&KW(nodmgblk)&&fights(t,src))||(k&KW(nodmgench)&&enchanted(src))||(combat&&k&KW(nodmgwall)&&isw(src))))return;
	if(tag(t,S_nomad)&&src>=0&&tag(src,S_desert))return;
	if(tag(t,S_bhorse)&&!combat&&src>=0&&DF(src)->types&(T_I|T_S)&&count(c->ctl,T_C)>1)return;
	if(c->mono){int p=c->mono-1;c->mono=0;damage(src,PL(p),n,false);return;}
	if(G.martyr[c->ctl]&&G.a[c->ctl]->yes(c->ctl,"Take this damage yourself?",t)){damage(src,PL(c->ctl),n,false);return;}
	int v=n<c->prev?n:c->prev;c->prev-=(uint8_t)v;n-=v;if(!n)return;
	if(c->redir){v=n<c->redir?n:c->redir;c->redir-=(int16_t)v;n-=v;damage(src,PL(c->owner),v,false);if(!n)return;}
	if(tag(t,S_hydra)){v=n<c->ctr?n:c->ctr;c->ctr-=(int16_t)v;n-=v;if(!n)return;}
	c->dmg+=(int16_t)n;ev(EV_DAMAGE,t,n,0);
	if(c->glyph&&sb&&s->atk)heal(c->ctl,n);
	if(src>=0&&tag(src,S_sengir))c->sengir=(int16_t)src;
	if(src>=0&&tag(src,S_effigy))c->effn+=(int16_t)n;
	if(sb&&s->types&T_C){for(int q=0;q<4;q++)if(c->hitby[q]<0||c->hitby[q]==src){c->hitby[q]=(int16_t)src;break;}if(s->rune)c->noregen=c->ex=1;}
	if(tag(t,S_fungus))c->uses|=128;
	if(sb){fire(V_dealt,src,t,n);for(int q=0;q<G.bf.n;q++){int j=G.bf.c[q];if(G.c[j].host==src&&!(DF(j)->nab&&DF(j)->ab[0].op==O_leech))fire(V_dealt,j,t,n);}}
}
static void destroy(int i,bool noreg){
	Card*c=&G.c[i];if(c->zone!=Z_BF)return;
	if(c->save){c->save--;return;}
	for(int k=0;k<G.bf.n;k++){int j=G.bf.c[k];if((tag(j,S_consecrate)&&G.c[j].host==i)||(tag(j,S_gbeast)&&!G.c[j].tapped&&G.c[j].ctl==c->ctl&&c->types&T_A&&!(c->types&T_C)))return;}
	if(c->types&T_C&&(c->regen||tag(i,S_nimbus))&&!noreg&&!c->noregen){if(c->regen)c->regen--;c->dmg=0;c->tapped=1;c->atk=0;c->blk=c->blk2=-1;ev(EV_SAY,i,0,"Regenerates");return;}
	ev(EV_DIE,i,0,0);move(i,c->ex?Z_EX:Z_GY);
}
static void check(void){
	for(int again=1,lim=0;again&&lim<300;lim++){
		again=0;recalc();
		for(int p=0;p<2;p++)if((G.life[p]<=0&&!nstat(S_lich,p))||G.poison[p]>=10)lose(p);
		for(int i=0;i<G.nc;i++){Card*c=&G.c[i];if(c->by<0||c->zone!=Z_EX)continue;Card*s=&G.c[c->by];if(s->zone==Z_BF&&!(tag(c->by,S_stay)&&!s->tapped))continue;
			bool gy=c->mark==7;c->by=-1;c->mark=0;if(gy)move(i,Z_GY);else{enter(i,c->owner);c->tapped=1;}again=1;break;}
		if(again)continue;
		for(int k=0;k<G.bf.n;k++){
			int i=G.bf.c[k];Card*c=&G.c[i];Def*d=DF(i);
			if(d->aura&&!(c->types&T_C)){
				Card*h=c->host>=0?&G.c[c->host]:0;int a=d->aura;
				bool ok=h&&h->zone==Z_BF&&(a=='c'?h->types&T_C:a=='l'?h->types&T_L:a=='a'?h->types&T_A:h->types&T_E);
				if(ok&&a=='c'){int own=0;for(int e=0;e<d->nab;e++)if(d->ab[e].when==E_AURA)own|=d->ab[e].pr;int pr=0;
					if(!own)pr=h->pro;
					if(pr&c->color)ok=false;}
				if(!ok&&c->mark!=8){move(i,Z_GY);again=1;break;}
			}
			if(d->tagged){
				bool bye=(tag(i,S_island)&&!lands(c->ctl,U))||(tag(i,S_noland)&&!count(c->ctl,T_L))||(tag(i,S_flarg)&&match(c->ctl,i,i,0,0)&&({bool z=false;for(int q=0;q<G.bf.n;q++)if(G.c[G.bf.c[q]].ctl==c->ctl&&strstr(DF(G.bf.c[q])->sub,"Dwar"))z=true;z;}))
					||(tag(i,S_vortex)&&!count(0,T_L)&&!count(1,T_L))||(tag(i,S_jihad)&&!ncol(!c->ctl,c->choice))||(tag(i,S_twin)&&(c->link<0||G.c[c->link].zone!=Z_BF));
				if(bye){ev(EV_DIE,i,0,0);move(i,Z_GY);again=1;break;}
				if(tag(i,S_bottle)){for(int q=0;q<G.bf.n;q++){int j=G.bf.c[q];if(j!=i&&DF(j)->set=='a'&&!istok(j)){ev(EV_DIE,j,0,0);move(j,Z_GY);again=1;break;}}if(again)break;}
			}
			if(c->types&T_C){
				if(c->t<=0){ev(EV_DIE,i,0,0);move(i,Z_GY);again=1;break;}
				if(c->dmg>=c->t){destroy(i,false);again=1;break;}
				if(c->uses&128){c->uses&=127;c->ctr++;again=1;}
			}
		}
	}
}
/* ------------------------------------------------------------ targets */
static Eff ZREG={.when=E_AB,.op=O_regen,.n=1,.tgt=TG_self,.cost="B"},MREG={.when=E_AB,.op=O_regen,.n=1,.tgt=TG_self,.req=1u<<14};
int nabil(int i){return DF(i)->nab+2;}
Eff*abil(int i,int k){
	if(k<DF(i)->nab)return &DF(i)->ab[k];
	if(k==DF(i)->nab+1){MREG.req=0;return G.c[i].mx?&MREG:0;}
	if(strstr(DF(i)->sub,"Zombie"))for(int q=0;q<G.bf.n;q++)if(tag(G.bf.c[q],S_zombiemaster))return &ZREG;
	return 0;
}
bool needs_target(Eff*e){if(!e||e->all)return false;switch(e->tgt){case TG_none:case TG_self:case TG_host:case TG_you:case TG_opp:case TG_oth:case TG_ctl:case TG_hctl:case TG_same:return false;}return true;}
Eff*spell_eff(int i){Def*d=DF(i);for(int k=0;k<d->nab;k++)if(d->ab[k].when==E_DO)return &d->ab[k];return 0;}
static bool base_ok(int p,Eff*e,int t){
	int g=e->tgt;
	if(ISPL(t))return g==TG_any||g==TG_player||(g==TG_oppl&&t-1000!=p)||(g==TG_playerS&&G.turn==p&&G.hand[t-1000].n);
	if(ISST(t)){
		int k=t-2000;if(k>=G.ns)return false;if(g==TG_abil)return G.st[k].ab>=0;if(G.st[k].ab>=0)return false;int c=D[G.st[k].def].color;
		return g==TG_spell||(g==TG_spellG&&c>>GR&1)||(g==TG_spellB&&c>>B&1)||(g==TG_redany&&c>>R&1)||(g==TG_blueany&&c>>U&1);
	}
	Card*c=&G.c[t];
	if(c->zone==Z_GY){
		if(g==TG_gx||g==TG_gyany)return c->owner==p;
		if(g==TG_gxa)return true;
		return D[c->def].types&T_C&&((g==TG_gycre&&c->owner==p)||g==TG_gyall);
	}
	if(c->zone!=Z_BF)return false;
	bool cr=c->types&T_C;
	switch(g){
	case TG_any:case TG_cre:return cr;
	case TG_nbcre:return cr&&!(c->color>>B&1)&&!(c->types&T_A);
	case TG_wall:return cr&&isw(t);
	case TG_tapped:return cr&&c->tapped;
	case TG_weakcre:return cr&&c->p<=2;
	case TG_blocker:return cr&&c->blk>=0;
	case TG_owncre:return cr&&c->ctl==p;
	case TG_art:return c->types&T_A;
	case TG_ench:return c->types&T_E;
	case TG_aura:return DF(t)->aura!=0;
	case TG_ae:return c->types&(T_A|T_E);
	case TG_land:return c->types&T_L;
	case TG_cl:return c->types&(T_C|T_L);
	case TG_acl:return c->types&(T_A|T_C|T_L);
	case TG_perm:return true;
	case TG_permB:return c->color>>B&1;
	case TG_redany:return c->color>>R&1;
	case TG_blueany:return c->color>>U&1;
	}
	return false;
}
static bool okt(int p,int src,Eff*e,int x,int t){
	if(t<0||!base_ok(p,e,t)||!match(p,src,t,e->f,x))return false;
	if(ISST(t))return e->op!=O_spellblast||D[G.st[t-2000].def].cmc==x||x<0;
	if(ISPL(t))return true;
	Card*c=&G.c[t];if(c->zone!=Z_BF)return true;
	bool sp=src>=0&&G.c[src].zone!=Z_BF,au=sp&&DF(src)->aura;int col=src>=0?colorof(src):0;
	if(c->types&T_C&&c->pro&col)return false;
	if(c->kw&KW(shroud)||(c->kw&KW(shroudsp)&&sp)||(c->kw&KW(shrart)&&!sp&&isart(src)))return false;
	if(au){
		if(c->kw&KW(noaura)||!match(p,src,t,DF(src)->af,x))return false;
		for(int k=0;k<G.bf.n;k++){int j=G.bf.c[k];if((tag(j,S_consecrate)&&G.c[j].host==t)||(tag(j,S_gbeast)&&!G.c[j].tapped&&G.c[j].ctl==c->ctl&&c->types&T_A&&!(c->types&T_C)))return false;}
	}
	if(sp&&tag(t,S_lurker)&&!c->fought)return false;
	if(tag(t,S_shadows)&&(e->tgt==TG_wall||e->f&FL(wall)))return false;
	return true;
}
int aura_tgt(Def*d){return d->aura=='c'?TG_cre:d->aura=='l'?TG_land:d->aura=='e'?TG_ench:TG_art;}
void targets(int p,int src,Eff*e,int x,List*l){
	l->n=0;Eff a;
	if(!e){memset(&a,0,sizeof a);a.tgt=(uint8_t)aura_tgt(DF(src));e=&a;}
	for(int k=0;k<2;k++)if(okt(p,src,e,x,PL(k)))add(l,PL(k));
	for(int k=G.ns-1;k>=0;k--)if(okt(p,src,e,x,ST(k)))add(l,ST(k));
	for(int k=0;k<G.bf.n;k++)if(okt(p,src,e,x,G.bf.c[k]))add(l,G.bf.c[k]);
	if(e->tgt==TG_gycre||e->tgt==TG_gyall||e->tgt==TG_gyany||e->tgt==TG_gx||e->tgt==TG_gxa)for(int q=0;q<2;q++)for(int k=G.gy[q].n-1;k>=0;k--)if(okt(p,src,e,x,G.gy[q].c[k]))add(l,G.gy[q].c[k]);
}
/* ------------------------------------------------------------ what may be done */
static void cheaper(char*o,int n,int least){
	int g=0,c=0;char b[24];int k=0;for(char*s=o;*s;s++){if(*s>='0'&&*s<='9')g+=*s-'0';else{b[k++]=*s;c++;}}
	g-=n;if(g<0)g=0;if(g+c<least)g=least-c;
	b[k]=0;char*w=o;for(;g>9;g-=9)*w++='9';if(g||!k)*w++=(char)('0'+g);strcpy(w,b);
}
void cost_of(int p,int i,int k,char*o){
	strcpy(o,k<0?DF(i)->cost:abil(i,k)->cost);Def*d=DF(i);
	int g=3*nstat(S_gloom,-1);
	if(g&&D[G.c[i].def].color>>W&1&&(k<0||d->types&T_E))for(;g>0;g-=9){char b[2]={(char)('0'+(g>9?9:g)),0};strcat(o,b);}
	if(k<0){int c=nstat(S_calendar,p)+(d->types&(T_I|T_E)?2*nstat(S_matrix,p):0)+(d->types&T_C?2*nstat(S_gate,p):0);if(c)cheaper(o,c,0);}
	else{for(int q=0;q<G.bf.n;q++)if(G.c[G.bf.c[q]].host==i&&tag(G.bf.c[q],S_powerart))cheaper(o,2,1);
		if(tag(i,S_voodoo)&&k<d->nab&&d->ab[k].tap){int v=2*G.c[i].ctr;*o=0;for(;v>9;v-=9)strcat(o,"9");char b[2]={(char)('0'+v),0};strcat(o,b);}}
}
static bool main_ok(int p){return p==G.turn&&!G.ns&&(G.phase==P_MAIN1||G.phase==P_MAIN2);}
static bool timing(int p,uint32_t r){
	int f=G.phase;bool me=G.turn==p;
	if(r&Q_UPK&&!(me&&f==P_UPKEEP))return false;
	if(r&Q_ANYUP&&f!=P_UPKEEP)return false;
	if(r&Q_FOEUP&&(me||f!=P_UPKEEP))return false;
	if(r&Q_MYT&&!me)return false;
	if(r&Q_FOET&&(me||f==P_UPKEEP))return false;
	if(r&Q_NEAR&&(me||f>=P_ATTACK))return false;
	if(r&Q_COMB&&f!=P_ATTACK&&f!=P_BLOCK)return false;
	if(r&Q_MAIN&&!main_ok(p))return false;
	if(r&Q_EOC&&!G.eoc)return false;
	if(r&Q_ATT&&(f!=P_ATTACK||G.eoc))return false;
	if(r&Q_BLK&&(f!=P_BLOCK||G.eoc))return false;
	if(r&Q_LATE&&f!=P_MAIN2)return false;
	if(r&Q_SEVEN&&G.hand[p].n!=7)return false;
	return true;
}
bool can_play(int p,int i){
	Card*c=&G.c[i];Def*d=DF(i);if(c->zone!=Z_HAND||c->owner!=p||c->wait)return false;
	if(d->set=='a'&&nstat(S_bottle,-1))return false;
	if(d->types&T_L)return main_ok(p)&&!nstat(S_wormst,-1)&&(G.landplays[p]<1||nstat(S_fastbond,p));
	if(!(d->types&T_I)&&!main_ok(p))return false;
	if(d->only&&!timing(p,d->only))return false;
	char s[40];cost_of(p,i,-1,s);G.payart=d->types&T_A;G.payspell=1;bool ok=can_pay(p,s,0,-1,HT(d,blackx));G.payart=G.payspell=0;if(!ok)return false;
	Eff*e=spell_eff(i);
	if(d->aura||needs_target(e)){static List l;targets(p,i,d->aura?0:e,-1,&l);if(!l.n)return false;}
	if(e&&e->op==O_fog&&G.phase!=P_ATTACK&&G.phase!=P_BLOCK)return false;
	if(e&&e->op==O_berserk&&G.phase==P_MAIN2)return false;
	if(e&&e->op==O_meta&&!count(p,T_C))return false;
	return true;
}
static List*victims(int p,int i,uint32_t r){
	static List l;l.n=0;
	for(int k=0;k<G.bf.n;k++){int j=G.bf.c[k];Card*c=&G.c[j];if(c->ctl!=p)continue;const char*s=DF(j)->sub;
		if((r&(Q_SACC|Q_EXC)&&c->types&T_C)||(r&Q_SACA&&c->types&T_A)||(r&Q_SACF&&c->types&T_L&&c->land>>GR&1)||(r&Q_SACS&&c->types&T_L&&c->land>>B&1)||(r&Q_SACG&&j!=i&&(strstr(s,"Orc")||strstr(s,"Goblin"))))add(&l,j);}
	return &l;
}
bool can_use(int p,int i,int k){
	Card*c=&G.c[i];if(c->zone!=Z_BF||G.ns>30)return false;
	Eff*e=abil(i,k);if(!e||e->when!=E_AB)return false;
	if(e->req&Q_FOE?c->ctl==p:c->ctl!=p&&!(e->req&Q_ANY))return false;
	if(nstat(S_song,-1)&&c->types&T_A&&!(DF(i)->types&T_C))return false;
	if(c->land&&!DF(i)->land&&c->types&T_L)return false;              /* turned into a basic land */
	if(e->tap&&(c->tapped||(c->types&T_C&&c->sick&&!(c->kw&K_HASTE))))return false;
	if(e->op==O_mana&&e->tap&&!e->sac&&!e->req&&!e->life&&!*e->cost&&!(DF(i)->kw&K_NOUNTAP))return false;   /* tapped by itself when paying */
	if(e->ctr&&c->ctr<1)return false;
	/* a free one waits until the last one is done */
	if(!e->tap&&!e->sac&&!e->ctr&&!e->life&&!e->req&&!e->once&&(!*e->cost||!strcmp(e->cost,"0")))for(int q=0;q<G.ns;q++)if(G.st[q].card==i&&G.st[q].ab==k)return false;
	if((e->once&&c->used)||(e->req&Q_TWICE&&c->used>1))return false;
	if(e->life&&G.life[p]<e->life)return false;
	if(e->req){
		uint32_t r=e->req;if(!timing(p,r))return false;
		if(r&(Q_SACC|Q_SACA|Q_SACF|Q_SACS|Q_SACG|Q_EXC)&&!victims(p,i,r)->n)return false;
		if(r&(Q_DISC|Q_DISR)&&!G.hand[p].n)return false;
		if(r&Q_DISL){bool z=false;for(int q=0;q<G.hand[p].n;q++)z|=(DF(G.hand[p].c[q])->types&T_L)!=0;if(!z)return false;}
		if(r&Q_LAST&&(G.last[p]<0||G.c[G.last[p]].zone!=Z_HAND))return false;
		if(r&Q_TWOC&&c->ctr<2)return false;
		if(r&Q_GYC){bool z=false;for(int q=0;q<G.gy[p].n;q++)z|=(DF(G.gy[p].c[q])->types&T_C)!=0;if(!z)return false;}
		if(r&Q_HTAP&&(c->host<0||G.c[c->host].tapped||G.c[c->host].ctl!=p))return false;
		if(r&Q_RESTED&&c->sick)return false;
	}
	if(e->tgt==TG_host&&e->op==O_untap&&(c->host<0||!G.c[c->host].tapped))return false;
	if(e->op==O_untap&&e->tgt==TG_self&&!c->tapped)return false;
	char s[40];cost_of(p,i,k,s);if(!can_pay(p,s,0,e->tap?i:-1,false))return false;
	if(needs_target(e)){static List l;targets(p,i,e,strchr(s,'X')?-1:0,&l);if(!l.n)return false;}
	return true;
}
bool playable(int p,List*l){
	int n=0;if(l)l->n=0;
	for(int k=0;k<G.hand[p].n;k++)if(can_play(p,G.hand[p].c[k])){n++;if(l)add(l,G.hand[p].c[k]);}
	for(int k=0;k<G.bf.n;k++){int i=G.bf.c[k];for(int q=0;q<nabil(i);q++)if(can_use(p,i,q)){n++;if(l)add(l,i);break;}}
	return n>0;
}
/* ------------------------------------------------------------ effects */
static void each_cre(int src,int n,int how){  /* how 0 all, 1 no fliers, 2 fliers */
	List l=G.bf;for(int k=0;k<l.n;k++){Card*c=&G.c[l.c[k]];if(c->types&T_C&&(!how||(how==2)==((c->kw&K_FLY)!=0)))damage(src,l.c[k],n,false);}
	damage(src,PL(0),n,false);damage(src,PL(1),n,false);
}
static void fire(int e,int i,int oth,int n);
static int tm_,tc_;                          /* the target's mana value and controller, before the effect */
int amount(int v,int src,int x,int t){
	Card*c=t>=0&&t<1000?&G.c[t]:0;
	switch(v){case XN:case NS:case NH:return x;case NM:return c?DF(t)->cmc:tm_;case NK:return ISPL(t)?G.hand[t-1000].n:0;case NN:return src>=0?G.c[src].ctr:0;case NP:return src>=0?G.c[src].p:0;}
	return v;
}
static void run(Eff*e,int src,int p,int x,int t);
static int whose(int t,int p){return ISPL(t)?t-1000:ISST(t)?(t-2000<G.ns?G.st[t-2000].p:p):t>=0?(G.c[t].zone==Z_BF?G.c[t].ctl:G.c[t].owner):p;}
static void spread(Eff*e,int src,int p,int x,int t){
	if(!e->all){run(e,src,p,x,t);return;}
	List l;l.n=0;
	if(e->all==1){for(int k=0;k<G.bf.n;k++)if(base_ok(p,e,G.bf.c[k])&&match(p,src,G.bf.c[k],e->f,x))add(&l,G.bf.c[k]);for(int k=0;k<l.n;k++)if(G.c[l.c[k]].zone==Z_BF)run(e,src,p,x,l.c[k]);return;}
	int n=e->cnt==99?x:e->cnt;static List o;List got;got.n=0;Eff q=*e;q.all=0;
	while(n-->0){targets(p,src,&q,x,&o);if(e->op!=O_dmg)for(int k=0;k<got.n;k++)del(&o,got.c[k]);if(!o.n)break;int a=G.a[p]->aim(p,src,&q,x,&o,true);if(a<0)break;add(&got,a);}
	for(int k=0;k<got.n;k++)run(e,src,p,x,got.c[k]);
}
/* an effect and the ones that follow it */
static void chain(Def*d,int k,int src,int p,int x,int t,int oth){
	if(G.depth>24)return;
	G.depth++;int act=G.actor,m=tm_,tc=tc_;G.actor=p;tm_=t>=0&&t<1000?DF(t)->cmc:ISST(t)&&t-2000<G.ns?D[G.st[t-2000].def].cmc:0;tc_=whose(t,p);int m1=tm_,c1=tc_,t0=t;
	spread(&d->ab[k],src,p,x,t);
	for(k++;k<d->nab&&d->ab[k].when==E_AND;k++){
		Eff*e=&d->ab[k];tm_=m1;tc_=c1;int u=-1;
		switch(e->tgt){case TG_same:u=t0;break;case TG_self:u=src;break;case TG_you:u=PL(p);break;case TG_opp:u=PL(!p);break;case TG_ctl:u=PL(c1);break;case TG_oth:u=oth;break;case TG_host:u=src>=0?G.c[src].host:-1;break;case TG_none:break;
		default:if(!e->all){static List l;targets(p,src,e,x,&l);if(!l.n)continue;u=G.a[p]->aim(p,src,e,x,&l,false);if(u<0)continue;}}
		if((e->tgt==TG_same||e->tgt==TG_self||e->tgt==TG_host)&&(u<0||(u<1000&&G.c[u].zone!=Z_BF)))continue;
		spread(e,src,p,x,u);
	}
	G.actor=act;tm_=m;tc_=tc;G.depth--;
}
/* something happened: the cards that wait for it act at once */
static void fire(int e,int i,int oth,int n){
	Def*d=DF(i);if(G.over||G.depth>12)return;
	for(int k=0;k<d->nab;k++){
		Eff*a=&d->ab[k];if(a->when!=E_ON||a->ev!=e)continue;
		Card*c=&G.c[i];int p=c->ctl,t=-1;
		if(a->f&&oth>=0&&a->tgt<=TG_same&&!match(p,i,oth,a->f,-1)&&!needs_target(a))continue;
		switch(a->tgt){case TG_self:t=i;break;case TG_host:t=c->host;break;case TG_you:t=PL(p);break;case TG_opp:t=PL(!p);break;case TG_oth:t=oth;break;case TG_ctl:t=PL(whose(oth,p));break;case TG_hctl:t=c->host>=0?PL(G.c[c->host].ctl):-1;break;case TG_none:break;
		default:if(!a->all){static List l;targets(p,i,a,n,&l);if(!l.n)continue;t=G.a[p]->aim(p,i,a,n,&l,a->op==O_spuzzem);if(t<0)continue;}}
		if(a->mode){int w=a->op==O_tax?whose(oth,p):p;(void)w;bool paid=can_pay(p,a->cost,0,-1,false)&&G.a[p]->yes(p,"Pay for this?",i)&&pay(p,a->cost,0,-1,false,false);if(a->mode==1?paid:!paid)continue;}
		chain(d,k,i,p,n,t,oth);
	}
}
static void fireall(int e,int oth,int n){List l=G.bf;for(int k=0;k<l.n;k++)if(G.c[l.c[k]].zone==Z_BF)fire(e,l.c[k],oth,n);}
static void enter(int i,int p){
	Card*c=&G.c[i];c->ctl0=c->ctl=(uint8_t)p;
	if(nstat(S_wormst,-1)&&DF(i)->types&T_L)return;
	if(tag(i,S_clone)||tag(i,S_copyart)){
		static List l;l.n=0;for(int k=0;k<G.bf.n;k++)if(G.c[G.bf.c[k]].types&(tag(i,S_clone)?T_C:T_A))add(&l,G.bf.c[k]);
		if(l.n){int t=G.a[p]->pick(p,"Copy which card?",&l,false);if(t>=0)c->def=G.c[t].def;}
	}
	move(i,Z_BF);
	if(tag(i,S_disk)||D[c->def].kw&KW(entap)||(D[c->def].types&(T_A|T_C|T_L)&&nstat(S_kismet,!p)))c->tapped=1;
	if(D[c->def].world)for(int k=0;k<G.bf.n;k++){int j=G.bf.c[k];if(j!=i&&DF(j)->world){ev(EV_DIE,j,0,0);move(j,Z_GY);k=-1;}}
	if(!istok(i))G.acting[p]=1;
	if(tag(i,S_gem))c->choice=(uint8_t)rn(5);
	if(tag(i,S_jihad))c->choice=(uint8_t)G.a[p]->color(p,"Choose their color");
	if(tag(i,S_paralyze)&&c->host>=0)ev_tap(c->host);
	if(tag(i,S_terrain))c->choice=(uint8_t)G.a[p]->color(p,"Which kind of land?");
	if(D[c->def].types&T_L)for(int k=0;k<G.bf.n;k++)if(tag(G.bf.c[k],S_ankh))damage(G.bf.c[k],PL(p),2,false);
	recalc();fire(V_enter,i,-1,G.entx);
	if(D[c->def].types&T_L)for(int k=0;k<G.bf.n;k++)if(tag(G.bf.c[k],S_equil)&&G.c[G.bf.c[k]].ctl!=p&&count(p,T_L)>count(!p,T_L))sac_some(p,T_L,1,"Give up a land",-1);
	recalc();
}
static void counter(int k){
	if(k<0||k>=G.ns)return;
	Item*s=&G.st[k];if(s->card>=0&&s->ab<0&&!s->copy)G.c[s->card].zone=Z_NONE,move(s->card,Z_GY);
	memmove(s,s+1,(size_t)(G.ns-k-1)*sizeof*s);G.ns--;
}
static void shuffle(int p){List*l=&G.lib[p];for(int i=l->n-1;i>0;i--){int j=rn(i+1);int16_t t=l->c[i];l->c[i]=l->c[j];l->c[j]=t;}}
static void drop(int p,int n,bool rand_){
	while(n-->0&&G.hand[p].n){int i=rand_?G.hand[p].c[rn(G.hand[p].n)]:-1;
		if(!rand_){static List l;l=G.hand[p];i=G.a[p]->pick(p,"Discard a card",&l,false);if(i<0)i=l.c[0];}discard(p,i);}
}
static int token(int p,int w){if(G.nc>=MAXC||w<0)return -1;int i=G.nc++;Card*q=&G.c[i];memset(q,0,sizeof*q);fresh(q);q->def=q->odef=(int16_t)w;q->owner=q->own0=q->ctl0=(uint8_t)p;enter(i,p);return i;}
static void sac_some(int p,int type,int n,const char*why,int not_){
	while(n-->0){static List l;l.n=0;for(int k=0;k<G.bf.n;k++){int i=G.bf.c[k];if(G.c[i].ctl==p&&G.c[i].types&type&&i!=not_)add(&l,i);}
		if(!l.n)return;
		int i=G.a[p]->pick(p,why,&l,false);if(i<0)i=l.c[0];move(i,Z_GY);recalc();}
}
static void run2(Eff*e,int src,int p,int x,int t);
static void run(Eff*e,int src,int p,int x,int t){
	int n=amount(e->n,src,x,t),n2=amount(e->n2,src,x,t),o=!p;Card*c=t>=0&&t<1000?&G.c[t]:0;int tp=ISPL(t)?t-1000:p;
	switch(e->op){
	case O_dmg:damage(src,t,n,false);break;
	case O_psi:damage(src,t,n,false);damage(src,PL(p),2,false);break;
	case O_artil:damage(src,t,n,false);damage(src,PL(p),3,false);break;
	case O_drain:{int b=c?c->dmg:G.life[tp],m=c?c->t-c->dmg:b;damage(src,t,n,false);int d=c?c->dmg-b:b-G.life[tp];heal(p,d<m?d:m);break;}
	case O_life:heal(tp,n);break;
	case O_draw:draw(tp,n);break;
	case O_destroy:destroy(t,false);break;
	case O_bury:destroy(t,true);break;
	case O_swords:{int l=c->p>0?c->p:0;heal(c->ctl,l);move(t,Z_EX);break;}
	case O_disint:if(c)c->noregen=c->ex=1;damage(src,t,n,false);break;
	case O_bounce:move(t,Z_HAND);break;
	case O_counter:case O_spellblast:if(ISST(t))counter(t-2000);break;
	case O_blast:if(ISST(t))counter(t-2000);else destroy(t,false);break;
	case O_sink:if(ISST(t)){int q=G.st[t-2000].p;if(can_pay(q,"X",x,-1,false)&&G.a[q]->yes(q,"Pay to save your spell?",src))pay(q,"X",x,-1,false,false);
		else{counter(t-2000);for(int k=0;k<G.bf.n;k++){int i=G.bf.c[k];if(G.c[i].ctl==q&&G.c[i].types&T_L)ev_tap(i);}memset(G.pool[q],0,sizeof G.pool[q]);}}break;
	case O_whelp:if(++c->uses==4)c->doom=1; /* fall through */
	case O_pump:c->ep+=(int16_t)n;c->et+=(int16_t)n2;break;
	case O_gain:c->ekw|=e->arg;c->epro|=e->pr;c->ewalk|=e->wk;break;
	case O_regen:c->regen++;break;
	case O_prevent:if(c)c->prev+=(uint8_t)n;else G.prev[tp]+=n;break;
	case O_salve:if(c)c->prev+=(uint8_t)n;else heal(tp,n);break;
	case O_preventme:G.prev[p]+=n;break;
	case O_mana:{int col=CL;if(e->arg==31)col=G.a[p]->color(p,"Which color of mana?");else for(int k=0;k<6;k++)if(e->arg>>k&1)col=k;G.pool[p][col]+=n;break;}
	case O_tap:ev_tap(t);break;
	case O_untap:c->tapped=0;break;
	case O_twiddle:if(c->tapped)c->tapped=0;else ev_tap(t);break;
	case O_discard:drop(tp,n,false);break;
	case O_discardr:drop(tp,n,true);break;
	case O_reanim:case O_animdead:{int own_=c->owner;(void)own_;enter(t,p);if(e->op==O_animdead)c->bp=-1;break;}
	case O_raise:case O_regrow:move(t,Z_HAND);break;
	case O_tutor:{static List l;l=G.lib[p];if(l.n){int i=G.a[p]->pick(p,"Take which card?",&l,false);if(i>=0)move(i,Z_HAND);}shuffle(p);break;}
	case O_wipe:{List l=G.bf;int f=(int)e->arg;for(int k=0;k<l.n;k++){int i=l.c[k];Card*q=&G.c[i];if(q->zone!=Z_BF)continue;int ty=q->types;
		if(f=='C'?ty&T_C:f=='L'?ty&T_L:f=='E'?ty&T_E:f=='D'?ty&(T_C|T_A|T_E):f=='W'?ty&T_L&&q->land&1:ty&T_L&&q->land>>U&1)destroy(i,f=='C');}break;}
	case O_quake:each_cre(src,n,1);break;
	case O_hurricane:each_cre(src,n,2);break;
	case O_pest:each_cre(src,n,0);break;
	case O_walk:G.extra[p]++;break;
	case O_wheel:for(int q=0;q<2;q++)while(G.hand[q].n)discard(q,G.hand[q].c[0]);draw(G.turn,7);draw(!G.turn,7);break;
	case O_twister:for(int q=0;q<2;q++){while(G.hand[q].n)move(G.hand[q].c[0],Z_LIB);while(G.gy[q].n)move(G.gy[q].c[0],Z_LIB);shuffle(q);}draw(G.turn,7);draw(!G.turn,7);break;
	case O_lace:c->lace=(uint8_t)(e->arg+1);break;
	case O_berserk:c->ep+=c->p;c->ekw|=K_TRAMPLE;c->doom=2;break;
	case O_fog:G.fog=1;break;
	case O_cop:{int m=(int)e->arg;if(src>=0&&G.c[src].sl&&m>>(G.c[src].sl>>4)&1)m=1<<(G.c[src].sl&7);if(G.nsh[p]<16)G.sh[p][G.nsh[p]++]=(Shield){m,e->n2,src};break;}
	case O_balance:{int m[3][2]={{0}};for(int k=0;k<G.bf.n;k++){Card*q=&G.c[G.bf.c[k]];if(q->types&T_L)m[0][q->ctl]++;if(q->types&T_C)m[1][q->ctl]++;}m[2][0]=G.hand[0].n;m[2][1]=G.hand[1].n;
		for(int q=0;q<2;q++){sac_some(q,T_L,m[0][q]-m[0][!q],"Give up a land",-1);sac_some(q,T_C,m[1][q]-m[1][!q],"Give up a creature",-1);drop(q,m[2][q]-m[2][!q],false);}break;}
	case O_manashort:for(int k=0;k<G.bf.n;k++){int i=G.bf.c[k];if(G.c[i].ctl==tp&&G.c[i].types&T_L)ev_tap(i);}memset(G.pool[tp],0,sizeof G.pool[tp]);break;
	case O_sacmana:G.pool[p][B]+=DF(t)->cmc;move(t,Z_GY);break;
	case O_simul:heal(p,G.hurt[p]);damage(src,t,G.hurt[p],false);break;
	case O_channel:G.channel[p]=1;break;
	case O_look:ev(EV_LOOK,o,p,0);break;
	case O_token:token(p,(int)e->arg);break;
	case O_sacself:if(G.c[src].zone==Z_BF)move(src,Z_GY);break;
	case O_untapself:G.c[src].tapped=0;break;
	case O_untaphost:if(G.c[src].host>=0)G.c[G.c[src].host].tapped=0;break;
	case O_karma:damage(src,PL(p),lands(p,B),false);break;
	case O_surge:damage(src,PL(p),G.surge[p],false);break;
	case O_vise:damage(src,PL(p),G.hand[p].n-4,false);break;
	case O_pit:{int q=0;for(int k=0;k<G.bf.n;k++){int i=G.bf.c[k];if(i!=src&&G.c[i].ctl==p&&G.c[i].types&T_C)q++;}
		if(q)sac_some(p,T_C,1,"Feed the Lord of the Pit",src);else damage(src,PL(p),7,false);break;}
	case O_hordes:G.c[src].tapped=1;sac_some(p,T_L,1,"Give up a land",-1);break;
	default:run2(e,src,p,x,t);
	}
	check();
}
static void unstack(int i){Card*c=&G.c[i];if(c->zone==Z_STACK){c->zone=Z_NONE;move(i,Z_GY);}}
static void resolve(void){
	Item s=G.st[--G.ns];int i=s.card;Def*d=&D[s.def];Card*c=&G.c[i];
	ev(EV_RESOLVE,i,s.tgt,0);G.entx=s.x;
	if(s.ab>=0){
		int k=s.ab;if(k>=d->nab){Eff*e=abil(i,k);if(e&&c->zone==Z_BF)run(e,i,s.p,s.x,i);return;}
		Eff*e=&d->ab[k];int t=s.tgt;
		if(e->tgt==TG_self){if(c->zone!=Z_BF&&!(e->sac||e->req&Q_EXS))return;t=i;}
		if(e->tgt==TG_host){t=c->host;if(t<0||G.c[t].zone!=Z_BF)return;}
		if(e->tgt==TG_you)t=PL(s.p);
		if(e->tgt==TG_opp)t=PL(!s.p);
		if(needs_target(e)&&!okt(s.p,i,e,s.x,t))return;
		chain(d,k,i,s.p,s.x,t,-1);check();return;
	}
	Eff*e=spell_eff(i);
	if(d->aura){Eff a;memset(&a,0,sizeof a);a.tgt=(uint8_t)aura_tgt(d);
		if(!okt(s.p,i,&a,0,s.tgt)){unstack(i);return;}c->host=s.tgt;enter(i,s.p);check();return;}
	if(d->types&(T_I|T_S)){
		G.rev=s.rev;
		for(int k=0;k<d->nab;k++)if(d->ab[k].when==E_DO){Eff*q=&d->ab[k];if(!needs_target(q)||okt(s.p,i,q,s.x,s.tgt))chain(d,k,i,s.p,s.x,q->tgt==TG_you?PL(s.p):q->tgt==TG_opp?PL(!s.p):s.tgt,-1);break;}
		(void)e;G.rev=0;
		if(!s.copy)unstack(i);
		check();return;
	}
	enter(i,s.p);check();
}
static void taxed(int k,int n){                /* counter it unless its player pays */
	if(k<0||k>=G.ns)return;
	int q=G.st[k].p;if(n>0&&can_pay(q,"X",n,-1,false)&&G.a[q]->yes(q,"Pay to save your spell?",G.st[k].card)&&pay(q,"X",n,-1,false,false))return;
	counter(k);
}
static bool do_act(int p,Act a){
	int i=a.card;
	if(a.kind==A_CONCEDE){lose(p);return true;}
	if(a.kind==A_PLAY){
		if(i<0||!can_play(p,i))return false;
		Def*d=DF(i);Card*c=&G.c[i];
		if(d->types&T_L){if(G.landplays[p]++)damage(-1,PL(p),1,false);enter(i,p);G.acting[p]=1;ev(EV_CAST,i,-1,0);check();return true;}
		Eff*e=spell_eff(i);if(a.x<0)a.x=0;
		if(d->aura||needs_target(e)){Eff q;if(d->aura){memset(&q,0,sizeof q);q.tgt=(uint8_t)aura_tgt(d);}else q=*e;if(!okt(p,i,&q,a.x,a.tgt))return false;}
		char s[40];cost_of(p,i,-1,s);G.payart=d->types&T_A;G.payspell=1;bool ok=pay(p,s,a.x,-1,HT(d,blackx),false);G.payart=G.payspell=0;if(!ok)return false;
		G.north[p]=0;del(&G.hand[p],i);c->zone=Z_STACK;c->host=-1;c->ctl0=c->ctl=(uint8_t)p;G.acting[p]=1;
		G.st[G.ns++]=(Item){(int16_t)i,a.x,a.tgt,c->def,-1,(uint8_t)p,0,0};ev(EV_CAST,i,a.tgt,0);
		for(int k=0;k<G.bf.n;k++){int j=G.bf.c[k];for(int q=0;q<5;q++)if(tag(j,S_cupW+q)&&d->color>>q&1)charm(G.c[j].ctl,j);
			if(tag(j,S_enchantress)&&G.c[j].ctl==p&&d->types&T_E)draw(p,1);
			if(tag(j,S_ichneumon)&&G.c[j].ctl!=p&&d->types&T_I&&G.inst[p])damage(j,PL(p),4,false);}
		if(d->types&T_I)G.inst[p]++;
		int at=G.ns-1;List l=G.bf;for(int k=0;k<l.n&&G.ns>at;k++)if(G.c[l.c[k]].zone==Z_BF){fire(V_cast,l.c[k],ST(at),0);if(G.ns>at&&G.c[l.c[k]].ctl!=p)fire(V_ocast,l.c[k],ST(at),0);}
		check();return true;
	}
	if(a.kind==A_AB&&i<0){if(!G.channel[p]||G.life[p]<1)return false;G.life[p]--;G.pool[p][CL]++;check();return true;}
	if(a.kind==A_AB){
		if(!can_use(p,i,a.ab))return false;
		Eff*e=abil(i,a.ab);Card*c=&G.c[i];if(a.x<0)a.x=0;
		if(needs_target(e)&&!okt(p,i,e,a.x,a.tgt))return false;
		int gone=-1;uint32_t r=e->req;
		if(r&(Q_SACC|Q_SACA|Q_SACF|Q_SACS|Q_SACG|Q_EXC)){static List l;l=*victims(p,i,r);gone=G.a[p]->pick(p,"Give up which one?",&l,true);if(gone<0)return false;}
		char s[40];cost_of(p,i,a.ab,s);if(!pay(p,s,a.x,e->tap?i:-1,false,false))return false;
		int act=G.actor;G.actor=p;bool art=c->types&T_A;
		if(e->tap){ev_tap(i);
			for(int q=0;q<G.bf.n;q++){int j=G.bf.c[q];if(tag(j,S_imprison)&&G.c[j].host==i&&e->op!=O_mana){int w=G.c[j].ctl;if(can_pay(w,"1",0,-1,false)&&G.a[w]->yes(w,"Pay 1 to stop it?",i)&&pay(w,"1",0,-1,false,false)){check();return true;}destroy(j,true);break;}}
		}else if(art){fireall(V_atap,i,0);for(int q=0;q<G.bf.n;q++)if(G.c[G.bf.c[q]].host==i)fire(V_tap,G.bf.c[q],i,0);}
		if(r&Q_HTAP)ev_tap(c->host);
		if(e->ctr)c->ctr--;
		if(r&Q_TWOC)c->ctr-=2;
		if(r&Q_ALLC){a.x=c->ctr;c->ctr=0;}
		if(a.ab==DF(i)->nab+1&&c->mx)c->mx--;
		c->used++;G.life[p]-=e->life;
		if(gone>=0){if(e->n==NS||e->n2==NS)a.x=DF(gone)->cmc;if(e->n==NH)a.x=G.c[gone].t;move(gone,r&Q_EXC?Z_EX:Z_GY);}
		if(r&Q_DISR)discard(p,G.hand[p].c[rn(G.hand[p].n)]);
		if(r&Q_LAST)discard(p,G.last[p]);
		if(r&Q_DISC)drop(p,1,false);
		if(r&Q_DISL){static List l;l.n=0;for(int q=0;q<G.hand[p].n;q++)if(DF(G.hand[p].c[q])->types&T_L)add(&l,G.hand[p].c[q]);int j=G.a[p]->pick(p,"Discard which land?",&l,false);discard(p,j<0?l.c[0]:j);}
		if(r&Q_GYC){static List l;l.n=0;for(int q=0;q<G.gy[p].n;q++)if(DF(G.gy[p].c[q])->types&T_C)add(&l,G.gy[p].c[q]);int j=G.a[p]->pick(p,"Remove which card?",&l,false);if(j<0)j=l.c[0];a.x=DF(j)->cmc;move(j,Z_EX);}
		int16_t df=c->def;
		if((e->sac||r&Q_EXS)&&c->zone==Z_BF)move(i,r&Q_EXS?Z_EX:Z_GY);
		G.actor=act;
		if(e->op==O_mana||e->op==O_manax||e->op==O_manac){chain(&D[df],a.ab,i,p,a.x,a.tgt,-1);check();return true;}
		if(G.ns<38){G.st[G.ns++]=(Item){(int16_t)i,a.x,a.tgt,df,a.ab,(uint8_t)p,0,0};ev(EV_ABILITY,i,a.tgt,0);}
		check();return true;
	}
	return false;
}
#include "ops.inc"
/* Both may act until both pass. */
static void window(void){
	int who=G.turn,passes=0,bad=0;
	while(!G.over){
		Act a=G.a[who]->act(who);
		if(a.kind!=A_PASS&&do_act(who,a)){passes=0;bad=0;continue;}
		if(a.kind!=A_PASS&&++bad<20)continue;
		bad=0;passes++;who=!who;
		if(passes==2){if(!G.ns)break;resolve();check();passes=0;who=G.turn;}
	}
}
static void burn(void){for(int p=0;p<2;p++){int n=0;for(int k=0;k<6;k++)n+=G.pool[p][k];memset(G.pool[p],0,sizeof G.pool[p]);if(n&&!G.over){ev(EV_SAY,-1,p,"Mana burn");damage(-1,PL(p),n,false);}}check();}
static void phase(int ph,bool win){if(G.over)return;G.phase=ph;ev(EV_PHASE,ph,0,0);if(win)window();burn();}
/* ------------------------------------------------------------ combat */
static bool own_attack(int i){                /* costs and moods of a single attacker */
	Card*c=&G.c[i];int p=c->ctl;
	for(int k=0;k<G.bf.n;k++){int j=G.bf.c[k];if(G.c[j].host!=i)continue;
		if(tag(j,S_brainwash)&&!(can_pay(p,"3",0,-1,false)&&G.a[p]->yes(p,"Pay 3 to attack?",i)&&pay(p,"3",0,-1,false,false)))return false;
		if(tag(j,S_imprison)){int w=G.c[j].ctl;if(can_pay(w,"1",0,-1,false)&&G.a[w]->yes(w,"Pay 1 to stop it?",i)&&pay(w,"1",0,-1,false,false)){ev_tap(i);return false;}destroy(j,true);break;}}
	if(tag(i,S_levi)){if(lands(p,U)<2||!G.a[p]->yes(p,"Give up two Islands to attack?",i))return false;for(int q=0;q<2;q++){static List l;l.n=0;for(int k=0;k<G.bf.n;k++)if(G.c[G.bf.c[k]].ctl==p&&G.c[G.bf.c[k]].land>>U&1)add(&l,G.bf.c[k]);int j=G.a[p]->pick(p,"Give up an Island",&l,false);move(j<0?l.c[0]:j,Z_GY);recalc();}}
	return true;
}
bool can_attack(int i){
	Card*c=&G.c[i];if(c->zone!=Z_BF||!(c->types&T_C)||c->ctl!=G.turn||c->tapped||(c->sick&&!(c->kw&K_HASTE))||c->kw&(K_DEF|KW(noatk))||c->stuck==1||G.nofight)return false;
	int p=c->ctl,o=!p;
	if(tag(i,S_mountatk)&&!lands(o,R))return false;
	if(tag(i,S_turtle)&&c->attl)return false;
	if(!(c->kw&K_FLY)&&nstat(S_moat,-1))return false;
	if(nstat(S_akron,p)&&!tag(i,S_akron)&&!(c->types&T_A))return false;
	if(nstat(S_evileye,p)&&!tag(i,S_evileye))return false;
	if(G.sanct[o]&&!(c->kw&K_FLY)&&!(c->walk>>U&1))return false;
	if(nstat(S_arboria,-1)&&!G.acted[o]&&G.turnno>2)return false;
	return (!tag(i,S_island)&&!tag(i,S_levi))||tag(i,S_levi)||lands(o,U);
}
bool can_block(int b,int a){
	Card*x=&G.c[b],*y=&G.c[a];uint64_t k=y->kw;
	if(x->zone!=Z_BF||!(x->types&T_C)||x->tapped||x->ctl==y->ctl||k&K_UNBLOCK||x->kw&KW(noblock))return false;
	if(k&K_FLY&&!(x->kw&(K_FLY|K_REACH)))return false;
	if(k&K_FEAR&&!(x->color>>B&1)&&!(x->types&T_A))return false;
	if(k&K_INVIS&&!isw(b))return false;
	if((tag(a,S_juggernaut)||k&KW(nowallblk))&&isw(b))return false;
	if(tag(b,S_ironclaw)&&y->p>=2)return false;
	if((k&KW(noartblk)&&x->types&T_A)||(k&KW(nobig)&&x->p>=3)||(k&KW(flywall)&&!isw(b)&&!(x->kw&K_FLY))||(k&KW(artwhite)&&!(x->types&T_A)&&!(x->color&1))||(k&KW(noredblk)&&x->color>>R&1))return false;
	if(y->side&&!(x->kw&K_FLY)&&x->side!=y->side)return false;
	if(y->pro&x->color)return false;
	for(int c=0;c<5;c++)if(y->walk>>c&1&&lands(x->ctl,c)&&!nstat(S_offW+c,-1))return false;
	if(tag(a,S_nomad))for(int q=0;q<G.bf.n;q++)if(tag(G.bf.c[q],S_desert)&&G.c[G.bf.c[q]].ctl==x->ctl)return false;
	if(k&KW(legwalk))for(int q=0;q<G.bf.n;q++)if(DF(G.bf.c[q])->leg&&DF(G.bf.c[q])->types&T_L&&G.c[G.bf.c[q]].ctl==x->ctl)return false;
	return true;
}
static bool bands(int b,int a){                /* does b's side share out a's damage */
	if(G.c[b].kw&KW(band))return true;
	if(!tag(b,S_caltrops))return false;
	int w=0;for(int k=0;k<G.bf.n;k++){int j=G.bf.c[k];if(fights(j,a)){if(!isw(j))return false;w++;}}
	return w>1;
}
static void strike(bool first){
	static struct{int16_t s,t,n;}q[800];int n=0;
	for(int k=0;k<G.bf.n;k++){
		int a=G.bf.c[k];Card*c=&G.c[a];if(!c->atk||c->p<=0||first!=((c->kw&K_FIRST)!=0))continue;
		int left=c->p;bool some=false,bd=false;int last=-1,low=-1;
		for(int j=0;j<G.bf.n;j++){int b=G.bf.c[j];if(!fights(b,a))continue;some=true;last=b;if(bands(b,a))bd=true;if(low<0||G.c[b].p+G.c[b].t<G.c[low].p+G.c[low].t)low=b;}
		if(bd&&!(c->kw&K_TRAMPLE)&&n<790){q[n].s=(int16_t)a;q[n].t=(int16_t)low;q[n++].n=(int16_t)left;continue;}
		for(int j=0;j<G.bf.n&&left>0&&n<790;j++){int b=G.bf.c[j];if(!fights(b,a))continue;int need=G.c[b].t-G.c[b].dmg+G.c[b].prev;if(need<0)need=0;int d=need<left?need:left;q[n].s=(int16_t)a;q[n].t=(int16_t)b;q[n++].n=(int16_t)d;left-=d;}
		if(left>0&&n<790){if(!c->blocked||(c->kw&K_TRAMPLE)){q[n].s=(int16_t)a;q[n].t=PL(!c->ctl);q[n++].n=(int16_t)left;}else if(some){q[n].s=(int16_t)a;q[n].t=(int16_t)last;q[n++].n=(int16_t)left;}}
	}
	for(int k=0;k<G.bf.n;k++){
		int b=G.bf.c[k];Card*c=&G.c[b];if(c->blk<0||c->p<=0||c->tapped||first!=((c->kw&K_FIRST)!=0))continue;
		int left=c->p,to=-1;
		if(G.c[c->blk].band)for(int j=0;j<G.bf.n;j++){int a=G.bf.c[j];if(same_(c->blk,a)&&G.c[a].atk&&(to<0||G.c[a].p+G.c[a].t<G.c[to].p+G.c[to].t))to=a;}   /* a band's side shares it out */
		else for(int j=0;j<G.bf.n&&left>0&&n<790;j++){int a=G.bf.c[j];if(!fights(b,a))continue;to=a;if(c->blk2<0&&!c->blkall)break;int need=G.c[a].t-G.c[a].dmg,d=need<left?need:left;if(d<0)d=0;q[n].s=(int16_t)b;q[n].t=(int16_t)a;q[n++].n=(int16_t)d;left-=d;}
		if(to>=0&&left>0&&n<795){q[n].s=(int16_t)b;q[n].t=(int16_t)to;q[n++].n=(int16_t)left;}
	}
	for(int k=0;k<n;k++)if(G.c[q[k].s].zone==Z_BF)damage(q[k].s,q[k].t,q[k].n,true);
	check();
}
static int blocks(int a){int n=0;for(int k=0;k<G.bf.n;k++)if(fights(G.bf.c[k],a))n++;return n;}
static void combat(void){
	static List at;at.n=0;G.phase=P_ATTACK;ev(EV_PHASE,P_ATTACK,0,0);int me=G.turn,op=!me;
	bool any=false;for(int k=0;k<G.bf.n;k++)if(can_attack(G.bf.c[k]))any=true;
	if(!any||G.over)return;
	G.a[me]->attack(me,&at);
	for(int k=0;k<G.bf.n;k++){int i=G.bf.c[k];if(G.c[i].kw&K_MUST&&can_attack(i)){bool in=false;for(int q=0;q<at.n;q++)in|=at.c[q]==i;if(!in)add(&at,i);}}
	int n=0,cap=nstat(S_caverns,-1)?2:999;bool joh=false;
	for(int k=0;k<G.bf.n;k++)if(tag(G.bf.c[k],S_johan)&&G.c[G.bf.c[k]].ctl==me&&!G.c[G.bf.c[k]].tapped){joh=true;for(int q=0;q<at.n;q++)if(at.c[q]==G.bf.c[k])joh=false;}
	List l=at;at.n=0;
	for(int k=0;k<l.n&&n<cap;k++){int i=l.c[k];if(!can_attack(i)||G.c[i].atk||!own_attack(i)||G.c[i].zone!=Z_BF)continue;G.c[i].atk=1;n++;add(&at,i);if(!(G.c[i].kw&K_VIGIL)&&!joh)ev_tap(i);ev(EV_ATTACK,i,0,0);}
	if(!n)return;
	recalc();
	/* a band: the ones with banding and one without */
	for(int k=0;k<at.n;k++){int i=at.c[k];if(!(G.c[i].kw&KW(band))||G.c[i].band||at.n<2)continue;
		static List c;c.n=0;for(int q=0;q<at.n;q++)if(at.c[q]!=i&&!G.c[at.c[q]].band)add(&c,at.c[q]);
		if(!c.n)continue;
		int j=G.a[me]->pick(me,"Band together with",&c,true);if(j>=0)G.c[i].band=G.c[j].band=(uint8_t)++G.bandn;}
	G.attd[me]=1;for(int k=0;k<at.n;k++){G.c[at.c[k]].fought=G.c[at.c[k]].atkd=1;fire(V_atk,at.c[k],-1,0);}
	if(nstat(S_river,me)){for(int k=0;k<G.bf.n;k++){int i=G.bf.c[k];Card*c=&G.c[i];if(c->types&T_C&&c->ctl==op&&!(c->kw&K_FLY))c->side=G.a[op]->yes(op,"Left bank of the river?",i)?1:2;}
		for(int k=0;k<at.n;k++)G.c[at.c[k]].side=G.a[me]->yes(me,"Send it along the left bank?",at.c[k])?1:2;}
	check();window();if(G.over)return;
	G.phase=P_BLOCK;ev(EV_PHASE,P_BLOCK,0,0);
	for(int k=0;k<G.bf.n;k++)G.c[G.bf.c[k]].blk=G.c[G.bf.c[k]].blk2=-1;
	G.a[op]->block(op);
	int nb=0;
	for(int k=0;k<G.bf.n;k++){
		int b=G.bf.c[k];Card*c=&G.c[b];if(c->blk>=0&&(!G.c[c->blk].atk||!can_block(b,c->blk)))c->blk=-1;
		if(c->blk2>=0&&(!tag(b,S_two)||c->blk<0||!G.c[c->blk2].atk||!can_block(b,c->blk2)))c->blk2=-1;
		if(c->ctl==op)for(int q=0;q<G.bf.n;q++){int j=G.bf.c[q],h=tag(j,S_lure)?G.c[j].host:tag(j,S_wallure)&&isw(b)?j:-1;if(h>=0&&G.c[h].atk&&can_block(b,h))c->blk=(int16_t)h;}
		if(c->blkall&&c->blk<0)for(int q=0;q<at.n;q++)if(G.c[at.c[q]].atk&&can_block(b,at.c[q])){c->blk=at.c[q];break;}
		if(c->blk>=0&&++nb>cap)c->blk=c->blk2=-1;
		if(c->blk>=0&&G.camo){int t=at.c[rn(at.n)];c->blk=G.c[t].atk&&can_block(b,t)?(int16_t)t:-1;c->blk2=-1;}
		if(c->blk>=0)for(int q=0;q<G.bf.n;q++){int j=G.bf.c[q];if(tag(j,S_imprison)&&G.c[j].host==b){int w=G.c[j].ctl;if(can_pay(w,"1",0,-1,false)&&G.a[w]->yes(w,"Pay 1 to stop it?",b)&&pay(w,"1",0,-1,false,false)){ev_tap(b);c->blk=c->blk2=-1;}else destroy(j,true);break;}}
	}
	List al=G.bf;
	for(int k=0;k<al.n;k++){int b=al.c[k];if(G.c[b].blk<0)continue;G.c[b].fought=1;ev(EV_BLOCK,b,G.c[b].blk,0);
		for(int q=0;q<at.n;q++){int a=at.c[q];if(fights(b,a)){G.c[a].blocked=1;if(isw(b)){G.c[a].walled=1;G.c[a].wby=(int16_t)b;}}}}
	for(int k=0;k<at.n;k++){int a=at.c[k],r=(G.c[a].kw&KW(ramp1)?1:0)+(G.c[a].kw&KW(ramp2)?2:0),m=blocks(a);if(r&&m>1){G.c[a].ep+=(int16_t)(r*(m-1));G.c[a].et+=(int16_t)(r*(m-1));}}
	for(int k=0;k<al.n&&!G.over;k++){int b=al.c[k];if(G.c[b].blk<0||G.c[b].zone!=Z_BF)continue;
		fire(V_blk,b,G.c[b].blk,0);
		for(int q=0;q<at.n;q++){int a=at.c[q];if(!fights(b,a))continue;fire(V_bnb,b,a,0);fire(V_bnb,a,b,0);fire(V_bbl,a,b,0);
			for(int z=0;z<al.n;z++){int j=al.c[z];if(G.c[j].zone!=Z_BF)continue;if(G.c[j].host==b)fire(V_bnb,j,a,0);else if(G.c[j].host==a)fire(V_bnb,j,b,0);}
			if(tag(a,S_basilisk)&&!isw(b))G.c[b].doom|=4;
			if(tag(b,S_basilisk)&&!isw(a))G.c[a].doom|=4;
			if(G.c[b].gd)G.c[a].doom|=4;}}
	for(int k=0;k<at.n;k++)if(G.c[at.c[k]].atk&&!G.c[at.c[k]].blocked&&G.c[at.c[k]].zone==Z_BF)fire(V_unb,at.c[k],-1,0);
	check();window();
	for(int k=0;k<at.n;k++)if(G.c[at.c[k]].gd==0)for(int q=0;q<G.bf.n;q++)if(G.c[G.bf.c[q]].gd&&fights(G.bf.c[q],at.c[k]))G.c[at.c[k]].doom|=4;
	if(!G.fog&&!G.over){strike(true);if(!G.over)strike(false);}
	if(!G.over&&nstat(S_desert,-1)){G.eoc=1;window();G.eoc=0;}
	List z=G.bf;for(int k=0;k<z.n;k++){Card*c=&G.c[z.c[k]];if(c->zone==Z_BF&&(c->atk||c->blk>=0)){if(tag(z.c[k],S_clock)&&c->ctr)c->ctr--;fire(V_eoc,z.c[k],-1,0);}}
	for(int k=0;k<z.n;k++){Card*c=&G.c[z.c[k]];if(c->zone==Z_BF&&c->doom&4){c->doom&=~4;int by=c->mark==5?c->link:-1;destroy(z.c[k],false);if(by>=0&&c->zone!=Z_BF&&G.c[by].zone==Z_BF)G.c[by].ctr++;}}
	for(int k=0;k<G.bf.n;k++){Card*c=&G.c[G.bf.c[k]];if(c->atk)c->uses|=64;c->atk=0;c->blk=c->blk2=-1;c->blocked=c->band=c->side=c->blkall=0;}
	G.camo=0;check();burn();
}
/* ------------------------------------------------------------ a turn */
static void untap(int p){
	G.surge[p]=0;for(int k=0;k<G.bf.n;k++){Card*c=&G.c[G.bf.c[k]];if(c->ctl==p){c->sick=0;c->wasun=!c->tapped;if(c->types&T_L&&!c->tapped)G.surge[p]++;}}
	if(nstat(S_stasis,-1))return;
	int orb=0;for(int k=0;k<G.bf.n;k++)if(tag(G.bf.c[k],S_orb)&&!G.c[G.bf.c[k]].tapped)orb=1;
	bool smoke=nstat(S_smoke,-1)>0,meek=nstat(S_meek,-1)>0,damp=nstat(S_damping,-1)>0,anc=nstat(S_ancients,-1)>0,mag=nstat(S_magnetic,-1)>0;static List cr,la,ar;cr.n=la.n=ar.n=0;
	for(int k=0;k<G.bf.n;k++){
		int i=G.bf.c[k];Card*c=&G.c[i];if(c->ctl!=p||!c->tapped||c->kw&K_NOUNTAP)continue;
		bool no=false;for(int q=0;q<G.bf.n;q++){int j=G.bf.c[q];Card*g=&G.c[j];if(g->host==i&&(tag(j,S_paralyze)||(tag(j,S_kelp)&&c->attl)||(DF(j)->nab&&DF(j)->ab[0].op==O_cocoon&&g->ctr>0)))no=true;if(g->link==i&&g->tapped&&g->mark==4)no=true;}
		if(c->frozen){c->frozen--;no=true;}
		if(no||(meek&&c->types&T_C&&c->p>=3)||(anc&&c->types&T_C&&DF(i)->leg)||(mag&&c->types&T_C&&c->color>>U&1)||(tag(i,S_tired)&&c->attl))continue;
		if(tag(i,S_stay)){bool use=c->link>=0||c->mark==4;for(int q=0;q<G.nc;q++)if((G.c[q].lent==i&&G.c[q].zone==Z_BF)||(G.c[q].by==i&&G.c[q].zone==Z_EX))use=true;if(use&&G.a[p]->yes(p,"Leave it tapped?",i))continue;c->link=-1;c->mark=0;}
		if(orb&&c->types&T_L)add(&la,i);else if(smoke&&c->types&T_C)add(&cr,i);else if(damp&&c->types&T_A)add(&ar,i);else c->tapped=0;
	}
	if(la.n){int i=la.n>1?G.a[p]->pick(p,"Untap which land?",&la,false):la.c[0];G.c[i<0?la.c[0]:i].tapped=0;}
	if(cr.n){int i=cr.n>1?G.a[p]->pick(p,"Untap which creature?",&cr,false):cr.c[0];G.c[i<0?cr.c[0]:i].tapped=0;}
	if(ar.n){int i=ar.n>1?G.a[p]->pick(p,"Untap which artifact?",&ar,false):ar.c[0];G.c[i<0?ar.c[0]:i].tapped=0;}
}
static void upkeep(int p){
	List l=G.bf;
	for(int k=0;k<l.n;k++){Card*c=&G.c[l.c[k]];if(c->till==p+1)c->till=c->tillw=c->tilla=0;if(c->slug&&c->ctl==p){c->slug=0;c->ewalk|=(uint8_t)(1<<G.a[p]->color(p,"Walk through which land?"));}}
	for(int k=0;k<l.n&&!G.over;k++){
		int i=l.c[k];if(G.c[i].zone!=Z_BF)continue;Def*d=DF(i);
		for(int q=0;q<d->nab&&G.c[i].zone==Z_BF;q++){
			Eff*e=&d->ab[q];if(e->when!=E_UP)continue;
			int h=G.c[i].host,who=e->who==2?(h>=0?G.c[h].ctl:-1):e->who==3?!G.c[i].ctl:e->who==1?p:G.c[i].ctl;if(who!=p)continue;
			if((e->op==O_untapself&&!G.c[i].tapped)||(e->op==O_untaphost&&!(h>=0&&G.c[h].tapped)))continue;
			bool paid=e->mode&&can_pay(p,e->cost,0,-1,false)&&G.a[p]->yes(p,e->mode==1?"Pay the upkeep?":"Pay for this?",i)&&pay(p,e->cost,0,-1,false,false);
			if(e->op==O_dmg&&e->mode==2?paid:e->mode==1?paid:e->mode==2?!paid:false)continue;
			int t=e->tgt==TG_self?i:e->tgt==TG_host?h:e->tgt==TG_opp?PL(!G.c[i].ctl):PL(p);
			chain(d,q,i,e->who==3||e->who==2||e->who==1?p:G.c[i].ctl,G.c[i].ctr,t,-1);
		}
		if(G.c[i].zone==Z_BF&&G.c[i].ctl==p&&((nstat(S_flux,-1)&&G.c[i].types&T_A&&!({bool z=true;for(int f=nstat(S_flux,-1);f>0&&z;f--)z=can_pay(p,"2",0,-1,false)&&G.a[p]->yes(p,"Pay 2 to keep it?",i)&&pay(p,"2",0,-1,false,false);z;}))))move(i,Z_GY);
		if(G.c[i].zone==Z_BF&&G.c[i].ctl==p&&G.c[i].types&T_C&&nstat(S_tabernacle,-1)&&!(can_pay(p,"1",0,-1,false)&&G.a[p]->yes(p,"Pay 1 to keep it?",i)&&pay(p,"1",0,-1,false,false)))destroy(i,false);
		if(G.c[i].zone==Z_BF&&G.c[i].ctl==p&&G.c[i].tapped&&G.c[i].types&T_C&&G.c[i].color>>U&1&&nstat(S_magnetic,-1)&&can_pay(p,"4",0,-1,false)&&G.a[p]->yes(p,"Pay 4 to untap it?",i)&&pay(p,"4",0,-1,false,false))G.c[i].tapped=0;
	}
	for(int k=0;k<G.gy[p].n;k++){
		int i=G.gy[p].c[k],n=0;if(!tag(i,S_nether))continue;
		for(int q=k+1;q<G.gy[p].n;q++)if(D[G.c[G.gy[p].c[q]].def].types&T_C)n++;
		if(n>=3&&G.a[p]->yes(p,"Return it to play?",i)){enter(i,p);break;}
	}
	if(G.haz[p]){int n=count(p,T_L);G.haz[p]=0;while(n-->0)token(p,card_find("Sand Warrior"));}
	if(G.eve[p]&&!--G.eve[p])for(int q=0;q<2;q++){List g=G.gy[q];for(int k=0;k<g.n;k++)if(DF(g.c[k])->types&T_C)enter(g.c[k],q);}
	check();
}
static void look_top(void){for(int q=0;q<2;q++){if(nstat(S_dreams,-1)&&G.lib[q].n)ev(EV_TOP,q,G.lib[q].c[G.lib[q].n-1],0);if(nstat(S_revelation,-1))ev(EV_LOOK,q,!q,0);}}
static void turn(void){
	int p=G.turn;G.turnno++;G.landplays[0]=G.landplays[1]=0;G.died=0;G.hurt[0]=G.hurt[1]=G.arth[0]=G.arth[1]=0;G.sanct[p]=0;G.acting[p]=G.attd[0]=G.attd[1]=G.inst[0]=G.inst[1]=G.sorc[0]=G.sorc[1]=0;G.last[0]=G.last[1]=-1;recalc();
	for(int k=0;k<G.bf.n;k++){int i=G.bf.c[k];Card*c=&G.c[i];if(tag(i,S_timevault)&&c->ctl==p&&c->tapped&&G.a[p]->yes(p,"Skip your turn to untap it?",i)){c->tapped=0;if(G.extra[p])G.extra[p]--;else G.turn=!p;return;}}
	for(int k=0;k<G.hand[p].n;k++){Card*c=&G.c[G.hand[p].c[k]];if(c->wait)c->wait--;}
	ev(EV_TURN,p,G.turnno,0);look_top();
	G.phase=P_UPKEEP;untap(p);recalc();ev(EV_PHASE,P_UPKEEP,0,0);upkeep(p);check();if(!G.over)window();burn();if(G.over)return;
	G.phase=P_DRAW;ev(EV_PHASE,P_DRAW,0,0);
	List l=G.bf;for(int k=0;k<l.n;k++)if(G.c[l.c[k]].zone==Z_BF&&G.c[l.c[k]].ctl==p)fire(V_mydraw,l.c[k],-1,0);
	while(G.asp[p]>0){G.asp[p]--;if(!(can_pay(p,"1",0,-1,false)&&G.a[p]->yes(p,"Pay 1 or lose 1 life?",-1)&&pay(p,"1",0,-1,false,false)))G.life[p]--;}
	for(int k=0;k<G.bf.n;k++){int i=G.bf.c[k];if(tag(i,S_vault)&&G.c[i].ctl==p&&G.c[i].tapped)damage(i,PL(p),1,false);}
	int n=1;for(int k=0;k<G.bf.n;k++)if(tag(G.bf.c[k],S_mine)&&!G.c[G.bf.c[k]].tapped)n++;
	if(G.turnno>1){
		int skip=0;for(int k=0;k<G.bf.n&&!skip;k++){int i=G.bf.c[k];if(G.c[i].ctl!=p)continue;
			if(tag(i,S_sanctuary)&&G.a[p]->yes(p,"Skip your draw and be safe from walkers?",i)){skip=1;G.sanct[p]=1;}
			else if(tag(i,S_fastingt)&&G.a[p]->yes(p,"Skip your draw for 2 life?",i)){skip=1;heal(p,2);}}
		if(!skip||n>1){G.step=1;draw(p,n-skip);G.step=0;}
		if(nstat(S_sylvan,p)&&!skip&&G.a[p]->yes(p,"Draw two more cards?",-1)){draw(p,2);
			for(int q=0;q<2&&G.hand[p].n;q++){static List h;h=G.hand[p];int i=G.a[p]->pick(p,"Put back, or keep for 4 life",&h,false);if(i<0)i=h.c[0];if(G.life[p]>4&&G.a[p]->yes(p,"Pay 4 life to keep it?",i)){G.life[p]-=4;G.hurt[p]+=4;}else move(i,Z_LIB);}}
	}
	check();burn();if(G.over)return;
	if(G.later[p]){G.pool[p][CL]+=G.later[p];G.later[p]=0;}
	phase(P_MAIN1,true);if(G.over)return;
	combat();if(G.over)return;
	if(G.later[p]){G.pool[p][CL]+=G.later[p];G.later[p]=0;}
	phase(P_MAIN2,true);if(G.over)return;
	G.phase=P_END;ev(EV_PHASE,P_END,0,0);
	l=G.bf;for(int k=0;k<l.n;k++)if(G.c[l.c[k]].zone==Z_BF){fire(V_end,l.c[k],-1,G.died);if(G.c[l.c[k]].zone==Z_BF&&G.c[l.c[k]].ctl==p)fire(V_myend,l.c[k],-1,0);}
	for(int q=0;q<2;q++)while(G.rukh[q]>0){G.rukh[q]--;token(q,card_find("Rukh"));}
	check();window();if(G.over)return;
	l=G.bf;bool cre=false,sea=nstat(S_seasont,-1)>0;
	for(int k=0;k<l.n;k++){int i=l.c[k];Card*c=&G.c[i];if(c->zone!=Z_BF)continue;if(c->types&T_C)cre=true;if(tag(i,S_ghoul))c->ctr+=(int16_t)G.died;
		if(sea&&c->types&T_C&&c->ctl==p&&!c->tapped&&!c->atkd&&!c->sick&&!(c->kw&(K_DEF|KW(noatk)))&&c->p>0){destroy(i,false);if(c->zone!=Z_BF)continue;}
		if(c->doom&16&&!c->atkd&&!c->sick&&!isw(i)){destroy(i,false);if(c->zone!=Z_BF)continue;}
		if(c->doom&8){move(i,Z_HAND);continue;}
		if(c->doom&1||(c->doom&2&&c->uses&64))destroy(i,false);}
	if(!cre)for(int k=0;k<l.n;k++)if(tag(l.c[k],S_pest)&&G.c[l.c[k]].zone==Z_BF)move(l.c[k],Z_GY);
	check();burn();
	int max=7;if(nstat(S_leng,p))max=999;for(int k=0;k<G.bf.n;k++)if(tag(G.bf.c[k],S_rack4)&&G.c[G.bf.c[k]].ctl!=p&&max==7)max=4;
	while(G.hand[p].n>max&&!G.over)drop(p,1,false);
	for(int k=0;k<G.bf.n;k++){Card*c=&G.c[G.bf.c[k]];
		c->dmg=c->ep=c->et=c->effn=0;c->ekw=0;c->regen=c->prev=c->noregen=c->doom=c->used=c->ex=c->uses=c->ewalk=c->epro=c->tint=c->mono=c->rune=c->glyph=c->gd=c->reinc=c->save=c->eotctl=c->fought=c->walled=c->swap=0;c->redir=0;c->ani=c->anit=0;c->sengir=c->dive=c->wby=c->tie=-1;c->sp=c->st=NOSET;
		for(int q=0;q<4;q++)c->hitby[q]=-1;
		if(c->ctl==p){c->attl=c->atkd;c->atkd=0;if(c->stuck)c->stuck--;}
		if(c->mark==5||c->mark==9)c->mark=0;}
	memset(G.nsh,0,sizeof G.nsh);memset(G.prev,0,sizeof G.prev);memset(G.channel,0,sizeof G.channel);memset(G.carpet,0,sizeof G.carpet);memset(G.scare,0,sizeof G.scare);memset(G.martyr,0,sizeof G.martyr);memset(G.north,0,sizeof G.north);memset(G.deep,0,sizeof G.deep);memset(G.lamp,0,sizeof G.lamp);memset(G.ring,0,sizeof G.ring);
	G.fog=G.nofight=G.camo=0;G.acted[p]=G.acting[p];check();
	if(G.extra[p])G.extra[p]--;else G.turn=!p;
}
int holder(int i){return G.c[i].zone==Z_ANTE?G.winner:G.c[i].owner;}
static void deal(int p,const int*d,int n){
	for(int k=0;k<n;k++){int i=G.nc++;Card*c=&G.c[i];memset(c,0,sizeof*c);fresh(c);c->def=c->odef=(int16_t)d[k];c->owner=c->own0=c->ctl=c->ctl0=(uint8_t)p;c->zone=Z_LIB;add(&G.lib[p],i);}
	shuffle(p);
	if(duel_stake[p]>=0)for(int k=0;k<G.lib[p].n;k++)if(G.c[G.lib[p].c[k]].def==duel_stake[p]){move(G.lib[p].c[k],Z_ANTE);break;}
	draw(p,7);
}
void duel(const int*d0,int n0,const int*d1,int n1,int l0,int l1,int first){
	Agent*a0=G.a[0],*a1=G.a[1];void(*e)(int,int,int,const char*)=G.ev;const char*m0=G.name[0],*m1=G.name[1];
	memset(&G,0,sizeof G);G.a[0]=a0;G.a[1]=a1;G.ev=e;G.name[0]=m0;G.name[1]=m1;G.life[0]=l0;G.life[1]=l1;G.turn=first;G.last[0]=G.last[1]=-1;
	deal(0,d0,n0);deal(1,d1,n1);
	/* the 1997 mulligan: no land or all land, once */
	for(int p=0;p<2;p++){int l=0;for(int k=0;k<G.hand[p].n;k++)if(D[G.c[G.hand[p].c[k]].def].types&T_L)l++;
		if((!l||l==7)&&G.a[p]->yes(p,l?"All land. Draw a new hand?":"No land. Draw a new hand?",-1)){while(G.hand[p].n)move(G.hand[p].c[0],Z_LIB);shuffle(p);draw(p,7);}}
	while(!G.over&&G.turnno<400)turn();
	if(!G.over){G.over=1;G.winner=G.life[0]>=G.life[1]?0:1;}
}
