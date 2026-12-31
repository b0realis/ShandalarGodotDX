/* try [NAME-PART]: plays every card once on a set board and prints what it changed against the same turns without it. For reading. */
#include "game.c"
#include "ai.h"
static Act plan;static int me=-1;static bool oppblock,verbose;static char said[400];
static Act t_act(int p){if(plan.kind!=A_PASS&&p==(G.actor<0?0:0)){Act a=plan;plan.kind=A_PASS;return a;}return (Act){A_PASS,0,-1,0,-1};}
static void t_attack(int p,List*o){o->n=0;for(int k=0;k<G.bf.n;k++){int i=G.bf.c[k];if(can_attack(i)&&(p==0?i==me||(me<0&&0):!strcmp(DF(i)->name,"Merfolk of the Pearl Trident")))add(o,i);}}
static void t_block(int p){for(int k=0;k<G.bf.n;k++){int b=G.bf.c[k];if(G.c[b].ctl!=p||(p==0?b!=me||!oppblock:!oppblock||strcmp(DF(b)->name,"Scathe Zombies")))continue;for(int q=0;q<G.bf.n;q++)if(G.c[G.bf.c[q]].atk&&can_block(b,G.bf.c[q])){G.c[b].blk=G.bf.c[q];break;}}}
static int t_pick(int p,const char*w,List*l,bool o){return AI.pick(p,w,l,o);}
static bool t_yes(int p,const char*w,int i){(void)p;(void)i;return strncmp(w,"Skip",4)&&strncmp(w,"Put it on top",13);}
static int t_color(int p,const char*w){(void)p;(void)w;return B;}
static int t_aim(int p,int s,Eff*e,int x,List*l,bool o){int r=AI.aim(p,s,e,x,l,o);return r;}
static int t_num(int p,const char*w,int m,int c){(void)p;(void)w;(void)c;return m>3?3:m;}
static int t_name(int p,const char*w){(void)p;(void)w;return card_find("Black Lotus");}
static Agent T={t_act,t_attack,t_block,t_pick,t_yes,t_color,t_aim,t_num,t_name};
static void ev_(int e,int a,int b,const char*s){(void)b;if(e==EV_SAY&&strlen(said)<330){strcat(said,"'");strncat(said,s,40);strcat(said,"' ");}(void)a;}
static int put(int p,const char*n,int z){int d=card_find(n);if(d<0){printf("no %s\n",n);exit(1);}int i=G.nc++;Card*c=&G.c[i];memset(c,0,sizeof*c);fresh(c);c->def=c->odef=(int16_t)d;c->owner=c->own0=c->ctl=c->ctl0=(uint8_t)p;c->zone=Z_NONE;if(z==Z_BF){enter(i,p);c->sick=0;}else move(i,z);return i;}
static bool rich;
static void board(void){
	memset(&G,0,sizeof G);G.a[0]=G.a[1]=&T;G.ev=ev_;G.name[0]="me";G.name[1]="opp";G.life[0]=G.life[1]=20;G.last[0]=G.last[1]=-1;G.turnno=5;rseed(5);*said=0;G.phase=P_MAIN1;G.actor=-1;plan.kind=A_PASS;me=-1;
	static const char*L[]={"Forest","Grizzly Bears","Lightning Bolt","Forest","Hill Giant","Circle of Protection: Blue","Forest","Glasses of Urza"};
	for(int p=0;p<2;p++){for(int k=0;k<24;k++)put(p,L[k%8],Z_LIB);for(int k=0;k<15;k++)put(p,(const char*[]){"Plains","Island","Swamp","Mountain","Forest"}[k%5],Z_BF);
		put(p,"Hill Giant",Z_BF);put(p,"Air Elemental",Z_BF);put(p,"Scathe Zombies",Z_BF);put(p,"Merfolk of the Pearl Trident",Z_BF);put(p,"Wall of Stone",Z_BF);put(p,"Glasses of Urza",Z_BF);put(p,"Circle of Protection: Blue",Z_BF);
		put(p,"Grizzly Bears",Z_GY);put(p,"Glasses of Urza",Z_GY);put(p,"Circle of Protection: Blue",Z_GY);put(p,"Forest",Z_HAND);put(p,"Grizzly Bears",Z_HAND);put(p,"Lightning Bolt",Z_HAND);}
	if(rich){put(1,"Segovian Leviathan",Z_BF);put(1,"Erhnam Djinn",Z_BF);put(1,"War Elephant",Z_BF);int t=put(1,"Jasmine Boreal",Z_BF);G.c[t].tapped=1;put(0,"Ornithopter",Z_BF);
		for(int q=0;q<2;q++){int h=-1;for(int k=0;k<G.bf.n;k++){int j=G.bf.c[k];if(G.c[j].ctl==q&&!strcmp(DF(j)->name,q?"Forest":"Hill Giant"))h=j;}int a=put(!q,q?"Evil Presence":"Weakness",Z_NONE);G.c[a].host=(int16_t)h;enter(a,!q);G.c[a].host=(int16_t)h;}
		G.attd[0]=G.attd[1]=1;}
	check();recalc();
}
typedef struct{int n;char s[120][90];}Snap;
static void snap(Snap*o){
	o->n=0;for(int p=0;p<2;p++){const char*w=p?"opp":"me";
		snprintf(o->s[o->n++],90,"%s life %d",w,G.life[p]);snprintf(o->s[o->n++],90,"%s hand %d",w,G.hand[p].n);snprintf(o->s[o->n++],90,"%s lib %d",w,G.lib[p].n);
		if(G.poison[p])snprintf(o->s[o->n++],90,"%s poison %d",w,G.poison[p]);
		int u=0,pl=0;for(int k=0;k<G.bf.n;k++){Card*c=&G.c[G.bf.c[k]];if(c->ctl==p&&DF(G.bf.c[k])->kw&K_BASIC&&!c->tapped)u++;}for(int k=0;k<6;k++)pl+=G.pool[p][k];
		snprintf(o->s[o->n++],90,"%s ready lands %d",w,u);if(pl)snprintf(o->s[o->n++],90,"%s pool %d%d%d%d%d%d",w,G.pool[p][0],G.pool[p][1],G.pool[p][2],G.pool[p][3],G.pool[p][4],G.pool[p][5]);
		for(int k=0;k<G.gy[p].n&&o->n<118;k++)snprintf(o->s[o->n++],90,"%s gy %s",w,DF(G.gy[p].c[k])->name);
		for(int k=0;k<G.ante[p].n&&o->n<118;k++)snprintf(o->s[o->n++],90,"%s ante %s",w,DF(G.ante[p].c[k])->name);}
	int last=-1,cnt=0;(void)last;(void)cnt;
	for(int k=0;k<G.bf.n&&o->n<118;k++){int i=G.bf.c[k];Card*c=&G.c[i];if(DF(i)->kw&K_BASIC&&c->land==DF(i)->land&&!(c->types&T_C)&&!c->stuck)continue;
		char b[90];int m=snprintf(b,90,"%s:%s",c->ctl?"opp":"me",DF(i)->name);
		if(c->types&T_C)m+=snprintf(b+m,90-m," %d/%d",c->p,c->t-c->dmg);
		if(c->tapped)m+=snprintf(b+m,90-m," T");
		if(c->ctr)m+=snprintf(b+m,90-m," c%d",c->ctr);
		if(c->stuck)m+=snprintf(b+m,90-m," stuck%d",c->stuck);
		if(c->mark)m+=snprintf(b+m,90-m," mark%d",c->mark);
		if(c->color!=DF(i)->color)m+=snprintf(b+m,90-m," col%x",c->color);
		if(c->land!=DF(i)->land)m+=snprintf(b+m,90-m," land%x",c->land);
		if(c->walk!=DF(i)->walk)m+=snprintf(b+m,90-m," walk%x",c->walk);
		if(c->pro!=DF(i)->pro)m+=snprintf(b+m,90-m," pro%x",c->pro);
		if(c->regen||c->prev)m+=snprintf(b+m,90-m," sh%d,%d",c->regen,c->prev);
		uint64_t kd=(c->kw^DF(i)->kw);for(int q=0;kwn[q]&&m<76;q++)if(kd>>q&1)m+=snprintf(b+m,90-m," %c%s",c->kw>>q&1?'+':'-',kwn[q]);
		strcpy(o->s[o->n++],b);}
}
static void diff(const char*w,Snap*a,Snap*b){     /* what b has that a has not */
	bool ub[120]={0};static char out[6000];*out=0;
	for(int i=0;i<a->n;i++){int f=-1;for(int j=0;j<b->n;j++)if(!ub[j]&&!strcmp(a->s[i],b->s[j])){f=j;break;}if(f>=0)ub[f]=true;else if(strncmp(a->s[i],"me life",7)&&strncmp(a->s[i],"opp life",8)&&!strstr(a->s[i]," hand ")&&!strstr(a->s[i]," lib ")&&!strstr(a->s[i]," lands ")){strcat(out," -[");strcat(out,a->s[i]);strcat(out,"]");}}
	for(int j=0;j<b->n;j++)if(!ub[j]){strcat(out," +[");strcat(out,b->s[j]);strcat(out,"]");}
	if(*said){strcat(out," ");strcat(out,said);*said=0;}
	printf("  %s%s\n",w,*out?out:" nothing");
}
static Snap A_,B_,base[5];
static int find(const char*n,int p){for(int k=0;k<G.bf.n;k++)if(G.c[G.bf.c[k]].ctl==p&&!strcmp(DF(G.bf.c[k])->name,n))return G.bf.c[k];return -1;}
static void moment(int m){                    /* 0 my main 1 my upkeep 2 I attacked 3 blocked 4 their upkeep 5 their main 6 they attack 7 I block 8 my end 9 their end 10 my second main */
	static const int tn[]={0,0,0,0,1,1,1,1,0,1,0},ph[]={P_MAIN1,P_UPKEEP,P_ATTACK,P_BLOCK,P_UPKEEP,P_MAIN1,P_ATTACK,P_BLOCK,P_END,P_END,P_MAIN2};
	G.turn=tn[m];G.phase=ph[m];for(int k=0;k<G.bf.n;k++){Card*c=&G.c[G.bf.c[k]];c->atk=0;c->blk=-1;c->blocked=0;}
	if(m==2||m==3||m==6||m==7){int p=G.turn;int a=find("Hill Giant",p),b=find("Scathe Zombies",!p);if(a>=0){G.c[a].atk=1;G.c[a].atkd=1;}int a2=find("Air Elemental",p);if(a2>=0)G.c[a2].atk=1;if((m==3||m==7)&&a>=0&&b>=0){G.c[b].blk=(int16_t)a;G.c[a].blocked=1;G.c[a].fought=G.c[b].fought=1;}
		if(me>=0&&G.c[me].zone==Z_BF&&G.c[me].types&T_C&&(m==3||m==7)){if(G.turn==0&&!G.c[me].tapped){G.c[me].atk=1;}}}
	if(m==3||m==7){int w=find("Wall of Stone",!G.turn),a=find("Air Elemental",G.turn);if(w>=0&&a>=0){G.c[w].blk=(int16_t)a;G.c[a].blocked=1;G.c[a].walled=1;G.c[a].fought=G.c[w].fought=1;}}
	if(m==10||m==5)for(int k=0;k<G.bf.n;k++)if(G.c[G.bf.c[k]].types&T_C&&G.c[G.bf.c[k]].ctl==G.turn&&m==5)G.c[G.bf.c[k]].atkd=0;
	recalc();
}
static bool aimit(int i,Eff*e,int x,int16_t*t){*t=-1;if(!(e?needs_target(e):true))return true;static List l;targets(0,i,e,x,&l);if(!l.n)return false;int r=e?AI.aim(0,i,e,x,&l,false):-1;
	if(!e){Def*d=DF(i);(void)d;r=l.c[0];for(int k=0;k<l.n;k++)if(l.c[k]<1000&&G.c[l.c[k]].ctl==1&&(!strcmp(DF(l.c[k])->name,"Hill Giant")||!(G.c[l.c[k]].types&T_C)))r=l.c[k];}*t=(int16_t)(r<0?l.c[0]:r);return true;}
static void spells(int n){static const char*s[]={"Lightning Bolt","Grizzly Bears","Glasses of Urza","Circle of Protection: Blue","Holy Strength","Stone Rain","Terror","Fireball","Holy Strength"};if(n==8){int i=find("Glasses of Urza",1);G.st[G.ns++]=(Item){(int16_t)i,0,-1,G.c[i].def,0,1,0,0};return;}int c=put(1,s[n],Z_HAND);move(c,Z_STACK);Def*d=DF(c);int tg=-1;if(d->types&(T_I|T_S)||d->aura){int g=find(n==5?"Forest":"Hill Giant",0);tg=n==0||n==7?PL(0):g;}G.st[G.ns++]=(Item){(int16_t)c,3,(int16_t)tg,(int16_t)d->p*0+G.c[c].def,-1,1,0,0};}
static void one(int d){
	Def*D_=&D[d];printf("%s | %s\n",D_->name,D_->text);
	bool done=false;
	bool turns=!(D_->types&T_C)||D_->tagged;for(int k=0;k<D_->nab;k++)if(D_->ab[k].when!=E_AB&&D_->ab[k].when!=E_AND)turns=true;
	rich=false;for(int R_=0;R_<2&&!done;R_++,rich=true)for(int X=3;X>0&&!done;X-=2)for(int m=0;m<11&&!done;m++)for(int s=-1;s<9&&!done;s++){
		board();int i=put(0,D_->name,Z_HAND);moment(m);if(s>=0)spells(s);recalc();
		for(int k=0;k<12;k++)G.pool[0][k%6]+=2;                /* mana enough */
		Eff*e=spell_eff(i);Act a={A_PLAY,-1,(int16_t)i,(int16_t)X,-1};
		if(!can_play(0,i))continue;
		if((D_->aura||(e&&needs_target(e)))&&!aimit(i,D_->aura?0:e,X,&a.tgt))continue;
		char u[200];snap(&A_);
		if(!do_act(0,a))continue;
		me=i;while(G.ns){resolve();check();}recalc();memset(G.pool[0],0,24);snap(&B_);
		snprintf(u,200,"play m%d%s%d ->%s:",m,s>=0?" s":"",s>=0?s:0,ISPL(a.tgt)?a.tgt==1001?"opp":"me":a.tgt>=2000?"spell":a.tgt>=0?DF(a.tgt)->name:"");diff(u,&A_,&B_);done=true;
		if(G.over){printf("  OVER winner %d\n",G.winner);G.over=0;}
		/* later turns against the same turns without it */
		static Game keep;keep=G;
		if(!turns){}else if(G.c[i].zone==Z_BF){for(int v=0;v<(D_->types&T_C?2:1);v++){G=keep;oppblock=v;*said=0;moment(8);G.turn=1;for(int t=0;t<3&&!G.over;t++){turn();if(G.over){printf("  OVER winner %d\n",G.winner);break;}snap(&B_);snprintf(u,200,"%sturn %d:",v?"blocked ":"",t);diff(u,&base[t],&B_);}}}
		else{G=keep;*said=0;moment(8);G.turn=1;for(int t=0;t<2&&!G.over;t++){turn();snap(&B_);snprintf(u,200,"turn %d:",t);diff(u,&base[t],&B_);if(G.over)printf("  OVER winner %d\n",G.winner);}}
		G=keep;
	}
	if(!done){printf("  NEVER PLAYABLE\n");return;}
	if(D_->types&(T_I|T_S))return;
	for(int q=0;q<D_->nab;q++){Eff*e=&D_->ab[q];if(e->when!=E_AB)continue;bool ok=false;
		rich=false;for(int R_=0;R_<2&&!ok;R_++,rich=true)for(int X=3;X>0&&!ok;X-=2)for(int m=0;m<11&&!ok;m++)for(int s=-1;s<9&&!ok;s++){
			board();int i=put(0,D_->name,D_->aura?Z_NONE:Z_HAND);me=i;if(D_->aura){int h=find(D_->aura=='l'?"Forest":D_->aura=='a'?"Glasses of Urza":"Hill Giant",0);G.c[i].host=(int16_t)h;enter(i,0);G.c[i].host=(int16_t)h;}
			else{for(int k=0;k<12;k++)G.pool[0][k%6]+=2;do_act(0,(Act){A_PLAY,-1,(int16_t)i,3,-1});while(G.ns){resolve();check();}recalc();memset(G.pool[0],0,24);*said=0;}
			if(G.c[i].zone!=Z_BF)continue;if(D_->kw&KW(entap)||HT(D_,timevault))G.c[i].tapped=0;if(!G.c[i].ctr)G.c[i].ctr=e->ctr||e->req&(Q_TWOC|Q_ALLC)||e->n==NN?3:0;G.last[0]=G.hand[0].c[0];moment(m);G.c[i].sick=0;if(m==7&&D_->types&T_C){G.c[i].blk=(int16_t)find("Hill Giant",1);}if(s>=0)spells(s);recalc();
			if(e->req&Q_SEVEN)while(G.hand[0].n<7)put(0,"Forest",Z_HAND);
			if(e->req&Q_SACG)put(0,"Mons's Goblin Raiders",Z_BF);
			for(int k=0;k<12;k++)G.pool[0][k%6]+=2;
			if(e->op==O_mana&&e->tap){ok=true;break;}
			if(!can_use(0,i,q))continue;Act a={A_AB,(int8_t)q,(int16_t)i,(int16_t)X,-1};if(needs_target(e)&&!aimit(i,e,X,&a.tgt))continue;
			snap(&A_);if(!do_act(0,a))continue;while(G.ns){resolve();check();}recalc();memset(G.pool[0],0,24);snap(&B_);char u[200];snprintf(u,200,"use%d m%d%s ->%s:",q,m,s>=0?" s":"",ISPL(a.tgt)?a.tgt==1001?"opp":"me":a.tgt>=2000?"spell":a.tgt>=0?DF(a.tgt)->name:"");diff(u,&A_,&B_);ok=true;
			if(G.over)printf("  OVER winner %d\n",G.winner);}
		if(!ok)printf("  use%d NEVER\n",q);}
}
int main(int c,char**v){
	FILE*f=fopen("data/cards.txt","rb");static char t[300000];t[fread(t,1,sizeof t-1,f)]=0;fclose(f);cards_load(t);(void)verbose;
	for(int v2=0;v2<1;v2++){board();moment(8);G.turn=1;for(int k=0;k<3;k++){turn();snap(&base[k]);}}
	int a=c>2?atoi(v[1]):0,b=c>2?atoi(v[2]):ND;
	for(int k=a;k<b&&k<ND;k++)if(!(D[k].kw&(K_TOKEN|K_BASIC))&&(c!=2||strstr(D[k].name,v[1])))one(k);
}
