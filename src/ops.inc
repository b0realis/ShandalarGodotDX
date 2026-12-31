/* The effects only one or two cards have. Part of game.c. */
static bool flip(int src){bool w=rn(2);ev(EV_SAY,src,0,w?"Heads: won":"Tails: lost");return w;}
static bool payfor(int p,const char*c,const char*q,int i){return can_pay(p,c,0,-1,false)&&G.a[p]->yes(p,q,i)&&pay(p,c,0,-1,false,false);}
static List*those(int p,int ty,uint64_t f,int src){static List l;l.n=0;for(int k=0;k<G.bf.n;k++){int i=G.bf.c[k];if((p<0||G.c[i].ctl==p)&&G.c[i].types&ty&&match(p<0?0:p,src,i,f,-1))add(&l,i);}return &l;}
static int choose(int p,const char*w,List*l,bool opt){if(!l->n)return -1;static List k;k=*l;int i=G.a[p]->pick(p,w,&k,opt);return i<0&&!opt?k.c[0]:i;}
static bool sac_land(int p,int col,int n){if(lands(p,col)<n)return false;while(n-->0){int i=choose(p,"Give up a land",those(p,T_L,FL(plains)<<col,-1),false);move(i,Z_GY);recalc();}return true;}
static void ante(int p){if(G.lib[p].n)move(G.lib[p].c[G.lib[p].n-1],Z_ANTE);}
static void mark_ctl(int i,int src,int k){Card*c=&G.c[i];if(tag(i,S_gbeast))return;if(k==9)c->eotctl=(uint8_t)(G.c[src].owner+1);else{c->lent=(int16_t)src;c->lentk=(uint8_t)k;}recalc();}
static void give(int i,int p){Card*c=&G.c[i];c->ctl0=(uint8_t)p;c->lent=-1;recalc();}
static int half_up(int n){return (n+1)/2;}
static void hit_all(int src,int n){each_cre(src,n,0);}
static int rnd_cre(int p){List*l=those(p,T_C,0,-1);return l->n?l->c[rn(l->n)]:-1;}
static int copy_of(int p,int def){if(G.nc>=MAXC)return -1;int i=G.nc++;Card*q=&G.c[i];memset(q,0,sizeof*q);fresh(q);q->def=(int16_t)def;q->odef=(int16_t)card_find("Copy");q->owner=q->own0=q->ctl0=(uint8_t)p;enter(i,p);q->def=(int16_t)def;recalc();return i;}
static int blocks(int a);
static void off_combat(int i){Card*c=&G.c[i];int a=c->blk;c->atk=0;c->blk=c->blk2=-1;c->blkall=0;for(int k=0;k<G.bf.n;k++)if(G.c[G.bf.c[k]].blk==i)G.c[G.bf.c[k]].blk=-1;if(a>=0&&!blocks(a))G.c[a].blocked=0;}
static void duel_of(int a,int b){int x=G.c[a].p,y=G.c[b].p;damage(a,b,x,false);damage(b,a,y,false);}
static void fork_on(int src,int p,Item s,int t){(void)src;s.p=(uint8_t)p;s.copy=1;s.tgt=(int16_t)t;if(G.ns<38)G.st[G.ns++]=s;}
/* a random effect, for the cards that play one */
static void random_fx(int src,int p){
	static const uint16_t op[]={O_dmg,O_life,O_draw,O_destroy,O_pump,O_bounce,O_tap,O_quake,O_discardr,O_untap,O_ctr,O_perm,O_steal,O_fog,O_destroy};
	static const uint8_t tg[]={TG_any,TG_player,TG_player,TG_cre,TG_cre,TG_perm,TG_acl,TG_none,TG_player,TG_acl,TG_cre,TG_cre,TG_cre,TG_none,TG_art};
	static const int8_t n[]={3,4,2,0,3,0,0,1,1,0,1,-1,1,0,0};
	int k=rn((int)(sizeof op/sizeof*op));Eff e;memset(&e,0,sizeof e);e.when=E_DO;e.op=op[k];e.tgt=tg[k];e.n=n[k];e.n2=op[k]==O_perm?-1:op[k]==O_pump?3:0;
	static List l;int t=-1;if(tg[k]!=TG_none){targets(p,src,&e,0,&l);if(!l.n)return;t=l.c[rn(l.n)];}
	static const char*w[]={"3 damage","4 life","Two cards","Destroys a creature","+3/+3","Back to the hand","Taps","1 damage to walkers","A card is lost","Untaps","+1/+1 for good","-1/-1 for good","Changes sides","No combat damage","Destroys an artifact"};
	ev(EV_SAY,src,p,w[k]);run(&e,src,p,0,t);
}
static int kindof(int i){static const char*k[]={"Wall","Goblin","Zombie","Knight","Wizard","Elemental","Djinn","Efreet","Merfolk","Human","Dragon","Giant","Troll","Faerie","Elf","Elves","Bear","Orc","Dwar","Vampire","Wurm","Angel","Lord","Wolf","Spirit","Cleric","Kobold","Rat",0};for(int q=0;k[q];q++)if(strstr(DF(i)->sub,k[q]))return q+1;return 0;}
static void run2(Eff*e,int src,int p,int x,int t){
	int n=amount(e->n,src,x,t),n2=amount(e->n2,src,x,t),o=!p,tp=ISPL(t)?t-1000:p;Card*c=t>=0&&t<1000?&G.c[t]:0,*s=src>=0?&G.c[src]:0;static List l;
	switch(e->op){
	case O_exile:move(t,Z_EX);break;
	case O_ctr:if(c)c->ctr+=(int16_t)n;break;
	case O_unctr:if(c&&c->ctr>0)c->ctr--;break;
	case O_perm:if(c){c->bp+=(int16_t)n;c->bt+=(int16_t)n2;}break;
	case O_setpt:c->sp=(int16_t)n;c->st=(int16_t)n2;break;
	case O_setpow:c->sp=0;break;
	case O_pgain:c->pkw|=e->arg;c->ppro|=e->pr;break;
	case O_steal:mark_ctl(t,src,n);break;
	case O_gear:s->link=(int16_t)t;break;
	case O_grem:ev_tap(t);s->link=(int16_t)t;s->mark=4;break;
	case O_freeze:c->frozen+=(uint8_t)n;break;
	case O_noreg:c->noregen=1;c->regen=0;break;
	case O_fight:duel_of(src,t);break;
	case O_mill:while(n-->0&&G.lib[tp].n)move(G.lib[tp].c[G.lib[tp].n-1],Z_GY);break;
	case O_poison:G.poison[tp]+=n;ev(EV_SAY,src,tp,"Poison");break;
	case O_doom:c->doom|=1;break;
	case O_doomc:if(c)c->doom|=4;break;
	case O_authority:if(c){c->doom|=4;c->mark=5;c->link=s->host;}break;
	case O_back:s->doom|=8;break;
	case O_tint:c->tint=(uint8_t)(1<<e->arg);break;
	case O_become:c->ani=(int16_t)n;c->anit=(int16_t)n2;break;
	case O_switch:c->swap^=1;break;
	case O_tax:if(ISST(t))taxed(t-2000,n);break;
	case O_taxm:if(ISST(t)&&t-2000<G.ns)taxed(t-2000,D[G.st[t-2000].def].cmc);break;
	case O_invoke:if(ISST(t)&&t-2000<G.ns){int m=0;for(int k=0;k<G.bf.n;k++)if(G.c[G.bf.c[k]].ctl==p&&G.c[G.bf.c[k]].types&T_C)m|=G.c[G.bf.c[k]].color;if(!(m&D[G.st[t-2000].def].color))taxed(t-2000,D[G.st[t-2000].def].cmc);}break;
	case O_manax:case O_manac:{int k=CL;for(int q=0;q<6;q++)if(e->arg>>q&1)k=q;G.pool[p][k]+=e->op==O_manac?s->ctr:x+n;break;}
	case O_wind:s->ctr=(int16_t)(s->ctr+x>n2?n2:s->ctr+x);break;
	case O_jail:move(t,Z_EX);c->by=(int16_t)src;if(D[c->odef].kw&K_TOKEN)c->by=-1;break;
	case O_haven:if(G.a[p]->yes(p,"Open the haven now?",src)){bool any=false;for(int k=0;k<G.nc;k++)any|=G.c[k].by==src&&G.c[k].zone==Z_EX;if(any)move(src,Z_GY);}break;
	case O_redir:s->redir+=(int16_t)n;break;
	case O_halflife:{int h=half_up(G.life[tp]);G.life[tp]-=h>0?h:0;break;}
	case O_drainpower:for(int k=0;k<G.bf.n;k++){int i=G.bf.c[k];Card*q=&G.c[i];if(q->ctl!=tp||!(q->types&T_L)||q->tapped)continue;int m=q->land?q->land:0;if(!m)for(int z=0;z<DF(i)->nab;z++)if(DF(i)->ab[z].op==O_mana)m=(int)DF(i)->ab[z].arg;if(!m)continue;ev_tap(i);int z=0;while(z<5&&!(m>>z&1))z++;G.pool[p][z]++;}
		for(int z=0;z<6;z++){G.pool[p][z]+=G.pool[tp][z]*(tp!=p);if(tp!=p)G.pool[tp][z]=0;}break;
	case O_hack:{int a=G.a[p]->color(p,"Change which land type?"),b=G.a[p]->color(p,"Into which land type?");c->hk=(uint8_t)(a<<4|b|8);break;}
	case O_sleight:{int a=G.a[p]->color(p,"Change which color?"),b=G.a[p]->color(p,"Into which color?");c->sl=(uint8_t)(a<<4|b|8);break;}
	case O_siren:c->ekw|=K_MUST;c->doom|=16;break;
	case O_blaze:c->blkall=1;break;
	case O_camo:G.camo=1;break;
	case O_volcano:{int k=0;for(;k<x;k++){int i=choose(p,"Destroy which Mountain?",those(-1,T_L,FL(mount),-1),true);if(i<0)break;move(i,Z_GY);recalc();}hit_all(src,k);break;}
	case O_contract:while(G.hand[p].n)discard(p,G.hand[p].c[0]);ante(p);draw(p,7);break;
	case O_attorney:ante(0);ante(1);break;
	case O_darkpact:{l.n=0;for(int q=0;q<2;q++)for(int k=0;k<G.ante[q].n;k++)add(&l,G.ante[q].c[k]);if(!l.n||!G.lib[p].n)break;int i=choose(p,"Take which card?",&l,false),d=G.lib[p].c[G.lib[p].n-1];move(d,Z_ANTE);del(&G.ante[G.c[i].owner],i);G.c[i].owner=(uint8_t)p;G.c[i].zone=Z_LIB;add(&G.lib[p],i);break;}
	case O_rebirth:for(int q=0;q<2;q++){int w=q?o:p;if(G.lib[w].n&&G.life[w]<20&&G.a[w]->yes(w,"Stake a card for 20 life?",src)){ante(w);G.life[w]=20;}}break;
	case O_bird:{move(src,Z_ANTE);List g=G.ante[p];for(int k=0;k<g.n;k++)if(g.c[k]!=src)move(g.c[k],Z_GY);draw(p,1);break;}
	case O_tablet:{int w=c->ctl;if(s->zone!=Z_BF)break;if(G.life[w]>10&&G.a[w]->yes(w,"Pay 10 life to keep it?",t)){G.life[w]-=10;move(src,Z_GY);break;}int a=s->owner,b=c->owner;move(src,Z_EX);move(t,Z_EX);s->owner=(uint8_t)b;c->owner=(uint8_t)a;break;}
	case O_tempest:{int w=tp;if(!G.hand[w].n)break;if(G.life[w]>10&&G.a[w]->yes(w,"Pay 10 life to be left alone?",src)){G.life[w]-=10;break;}int i=G.hand[w].c[rn(G.hand[w].n)];del(&G.hand[w],i);G.c[i].owner=G.c[i].ctl=G.c[i].ctl0=(uint8_t)p;add(&G.hand[p],i);
		List*z=zl(s->zone,s->owner);if(z)del(z,src);s->owner=(uint8_t)w;s->zone=Z_GY;add(&G.gy[w],src);break;}
	case O_earthbind:if(c&&DF(t)->kw&K_FLY)damage(src,t,2,false);break;
	case O_orders:{off_combat(t);if(G.a[p]->yes(p,"Let it block another?",t)){List*a=those(-1,T_C,FL(atk),-1);static List q;q.n=0;for(int k=0;k<a->n;k++)if(can_block(t,a->c[k]))add(&q,a->c[k]);int i=choose(p,"Block which attacker?",&q,false);if(i>=0){c->blk=(int16_t)i;G.c[i].blocked=1;}}break;}
	case O_fork:if(ISST(t)&&t-2000<G.ns){Item q=G.st[t-2000];Eff*f=spell_eff(q.card);int u=q.tgt;if(f&&needs_target(f)){targets(p,q.card,f,q.x,&l);if(l.n)u=G.a[p]->aim(p,q.card,f,q.x,&l,false);}fork_on(src,p,q,u);}break;
	case O_forestize:c->fby=(int16_t)src;break;
	case O_kudzu:{int h=s->host,w=whose(h,p);if(h<0)break;s->host=-1;s->mark=8;destroy(h,false);List*q=those(-1,T_L,0,-1);int i=choose(w,"Kudzu grows on which land?",q,true);s->mark=0;if(i>=0)s->host=(int16_t)i;break;}
	case O_vital:if(s->ctr>0){s->ctr--;heal(p,1);}break;
	case O_arrange:{l.n=0;for(int k=0;k<n&&k<G.lib[tp].n;k++)add(&l,G.lib[tp].c[G.lib[tp].n-1-k]);static List g;g=l;int m=g.n;for(int k=0;k<m;k++){int i=choose(p,k?"Then which on top of it?":"Which goes deepest?",&g,false);del(&g,i);del(&G.lib[tp],i);add(&G.lib[tp],i);}if(m&&G.a[p]->yes(p,"Shuffle that library?",-1))shuffle(tp);break;}
	case O_peek:{l.n=0;for(int k=0;k<n&&k<G.lib[tp].n;k++)add(&l,G.lib[tp].c[G.lib[tp].n-1-k]);choose(p,"The next cards",&l,true);if(G.a[p]->yes(p,"Shuffle that library?",-1))shuffle(tp);break;}
	case O_mire:c->mire=1;break;
	case O_mask:{l.n=0;for(int k=0;k<G.hand[p].n;k++){Def*d=DF(G.hand[p].c[k]);if(d->types&T_C&&d->cmc<=x)add(&l,G.hand[p].c[k]);}int i=choose(p,"Summon which creature?",&l,true);if(i>=0){del(&G.hand[p],i);G.c[i].zone=Z_NONE;enter(i,p);}break;}
	case O_monolith:c->mono=(uint8_t)(p+1);break;
	case O_landtax:if(count(o,T_L)>count(p,T_L)){for(int q=0;q<3;q++){l.n=0;for(int k=0;k<G.lib[p].n;k++)if(DF(G.lib[p].c[k])->kw&K_BASIC)add(&l,G.lib[p].c[k]);int i=choose(p,"Take a basic land",&l,true);if(i<0)break;move(i,Z_HAND);}shuffle(p);}break;
	case O_wilds:{l.n=0;for(int k=0;k<G.lib[p].n;k++)if(DF(G.lib[p].c[k])->kw&K_BASIC)add(&l,G.lib[p].c[k]);int i=choose(p,"Take a basic land",&l,true);if(i>=0){del(&G.lib[p],i);G.c[i].zone=Z_NONE;enter(i,p);}shuffle(p);break;}
	case O_carrion:s->ctr+=(int16_t)(n?G.died>0:G.died);break;
	case O_tapmana:G.pool[p][CL]+=DF(t)->cmc;ev_tap(t);break;
	case O_erosion:{int h=s->host;if(h<0)break;int w=G.c[h].ctl;if(payfor(w,"1","Pay 1 to keep the land?",h))break;if(G.life[w]>1&&G.a[w]->yes(w,"Pay 1 life to keep the land?",h)){G.life[w]--;break;}destroy(h,false);break;}
	case O_hurkyl:{List b=G.bf;for(int k=0;k<b.n;k++)if(G.c[b.c[k]].zone==Z_BF&&G.c[b.c[k]].types&T_A&&G.c[b.c[k]].owner==tp)move(b.c[k],Z_HAND);break;}
	case O_leviathan:if(s->tapped&&lands(p,U)>1&&G.a[p]->yes(p,"Give up two Islands to untap it?",src)&&sac_land(p,U,2))s->tapped=0;break;
	case O_mindbomb:for(int q=0;q<2;q++){int k=0;for(;k<3&&G.hand[q].n;k++){int i=choose(q,"Discard to be spared 1 damage",&G.hand[q],true);if(i<0)break;discard(q,i);}damage(src,PL(q),3-k,false);}break;
	case O_sindbad:if(G.lib[p].n){draw(p,1);int i=G.last[p];if(i>=0&&!(DF(i)->types&T_L)&&G.c[i].zone==Z_HAND)discard(p,i);}break;
	case O_erg:if(!s->atkd&&!s->sick)damage(src,PL(p),2,false);break;
	case O_ragman:{ev(EV_LOOK,tp,p,0);l.n=0;for(int k=0;k<G.hand[tp].n;k++)if(DF(G.hand[tp].c[k])->types&T_C)add(&l,G.hand[tp].c[k]);if(l.n)discard(tp,l.c[rn(l.n)]);break;}
	case O_poltergeist:c->till=(uint8_t)(p+1);c->tilla=1;break;
	case O_bloodlust:c->ep+=4;c->et-=(int16_t)(c->t>=5?4:c->t-1);break;
	case O_manaclash:for(int k=0;k<60&&!G.over;k++){bool a=rn(2),b=rn(2);if(!a)damage(src,PL(p),1,false);if(!b)damage(src,PL(o),1,false);if(a&&b)break;}break;
	case O_dust:if(c)c->stuck=2;break;
	case O_winds:for(int q=0;q<2;q++){int k=G.hand[q].n;while(G.hand[q].n)move(G.hand[q].c[0],Z_LIB);shuffle(q);draw(q,k);}break;
	case O_nafs:G.asp[tp]+=1;break;
	case O_dervish:if(s->fell>>o&1){s->ctr++;s->fell&=(uint8_t)~(1<<o);}break;
	case O_winterblast:ev_tap(t);if(c->kw&K_FLY)damage(src,t,2,false);break;
	case O_lamp:if(x>0)G.lamp[p]=x;break;
	case O_both:damage(src,PL(0),n,false);damage(src,PL(1),n,false);break;
	case O_suleiman:if(flip(src))token(p,card_find("Djinn of the Bottle"));else damage(src,PL(p),5,false);break;
	case O_tower:heal(p,G.hand[p].n-n);break;
	case O_warmachine:if(G.hand[p].n&&G.a[p]->yes(p,"Discard a card for it?",src))drop(p,1,false);else{damage(src,PL(p),n,false);ev_tap(src);}break;
	case O_clay:if(G.a[p]->yes(p,"Make it a 3/3?",src)){s->psp=s->pst=3;}else if(G.a[p]->yes(p,"Make it a 2/2 with flying?",src)){s->psp=s->pst=2;s->pkw|=K_FLY;}else{s->psp=1;s->pst=6;s->pkw|=K_DEF;s->mark=6;}break;
	case O_shift:{int k=G.a[p]->num(p,"Its power is",7,src);if(k<0)k=0;s->psp=(int16_t)k;s->pst=(int16_t)(7-k);break;}
	case O_tetra:{List*q=those(p,T_C,0,-1);static List g;g.n=0;for(int k=0;k<q->n;k++)if(named(q->c[k],"Tetravite"))add(&g,q->c[k]);int i=choose(p,"Take which one back?",&g,true);if(i>=0){move(i,Z_EX);s->ctr++;}break;}
	case O_rack:damage(src,PL(p),n-G.hand[p].n,false);break;
	case O_avenger:{static const char*q[]={"Give it flying?","Give it first strike?","Give it trample?"};static const uint64_t w[]={K_FLY,K_FIRST,K_TRAMPLE};for(int k=0;k<4;k++)if(k==3)s->ekw|=KW(band);else if(G.a[p]->yes(p,q[k],src)){s->ekw|=w[k];break;}break;}
	case O_abu:{List b=G.bf;for(int k=0;k<b.n;k++)if(same_(s->blk,b.c[k])||same_(G.c[b.c[k]].blk,src))destroy(b.c[k],true);break;}
	case O_serdjinn:{int i=choose(p,"Give up a land",those(p,T_L,0,-1),false);if(i<0)break;bool isl=G.c[i].land>>U&1;move(i,Z_GY);if(isl)damage(src,PL(p),3,false);break;}
	case O_witches:{Eff q=*e;q.op=O_dmg;q.tgt=TG_any;q.n=1;targets(o,src,&q,0,&l);int i=l.n?G.a[o]->aim(o,src,&q,0,&l,false):-1;if(i>=0)damage(src,i,1,false);break;}
	case O_flipout:if(!flip(src)){off_combat(src);ev_tap(src);}break;
	case O_rukh:G.rukh[p]++;break;
	case O_cyclone:{s->ctr++;char w[16];int k=s->ctr>14?14:s->ctr;memset(w,'G',(size_t)k);w[k]=0;if(payfor(p,w,"Pay G for each counter?",src))hit_all(src,s->ctr);else move(src,Z_GY);break;}
	case O_honey:{List*q=those(-1,T_C,0,-1);if(!q->n){move(src,Z_GY);break;}int m=999;for(int k=0;k<q->n;k++)if(G.c[q->c[k]].p<m)m=G.c[q->c[k]].p;static List g;g.n=0;for(int k=0;k<q->n;k++)if(G.c[q->c[k]].p==m)add(&g,q->c[k]);destroy(g.n>1?choose(p,"Destroy which creature?",&g,false):g.c[0],true);if(!those(-1,T_C,0,-1)->n)move(src,Z_GY);break;}
	case O_erhnam:{int i=choose(p,"Forestwalk for which creature?",those(o,T_C,FL(nowall),-1),false);if(i>=0){G.c[i].till=(uint8_t)(p+1);G.c[i].tillw|=1<<GR;}break;}
	case O_ghazban:if(G.life[0]!=G.life[1]){int w=G.life[0]>G.life[1]?0:1;if(w!=s->ctl)give(src,w);}break;
	case O_meta:{int i=choose(p,"Give up which creature?",those(p,T_C,0,-1),false);if(i<0)break;int m=DF(i)->cmc+1,k=G.a[p]->color(p,"Which color of mana?");move(i,Z_GY);G.pool[p][k]+=m;break;}
	case O_save:c->save++;break;
	case O_ring:G.ring[p]=1;break;
	case O_tie:c->tie=(int16_t)src;c->mark=0;break;
	case O_barge:c->tie=(int16_t)src;c->mark=9;break;
	case O_polarity:heal(p,2*G.arth[p]);break;
	case O_drafna:for(;;){l.n=0;for(int k=0;k<G.gy[tp].n;k++)if(DF(G.gy[tp].c[k])->types&T_A)add(&l,G.gy[tp].c[k]);int i=choose(p,"On top of the library",&l,true);if(i<0)break;move(i,Z_LIB);}break;
	case O_transmute:{int i=choose(p,"Give up which artifact?",those(p,T_A,0,-1),true);if(i<0)break;int m=DF(i)->cmc;move(i,Z_GY);l.n=0;for(int k=0;k<G.lib[p].n;k++)if(DF(G.lib[p].c[k])->types&T_A)add(&l,G.lib[p].c[k]);
		int j=choose(p,"Take which card?",&l,true);if(j>=0){int d=DF(j)->cmc-m;bool ok=d<=0||(can_pay(p,"X",d,-1,false)&&G.a[p]->yes(p,"Pay the difference?",j)&&pay(p,"X",d,-1,false,false));del(&G.lib[p],j);G.c[j].zone=Z_NONE;if(ok)enter(j,p);else move(j,Z_GY);}shuffle(p);break;}
	case O_yawg:{int i=choose(p,"Give up which artifact?",those(p,T_A,FL(other),src),true);if(i>=0)move(i,Z_GY);else{ev_tap(src);damage(src,PL(p),2,false);}break;}
	case O_artisans:if(flip(src))draw(p,1);else for(int k=G.ns-1;k>=0;k--)if(G.st[k].p==p&&G.st[k].ab<0&&D[G.st[k].def].types&T_A){counter(k);break;}break;
	case O_mkart:c->mfr=1;break;
	case O_cane:while(G.gy[p].n)move(G.gy[p].c[0],Z_LIB);shuffle(p);break;
	case O_sylex:{List b=G.bf;for(int k=0;k<b.n;k++)if(G.c[b.c[k]].zone==Z_BF&&DF(b.c[k])->set=='q')move(b.c[k],Z_GY);break;}
	case O_intervene:if(--s->ctr<=0){G.over=1;G.winner=2;}break;
	case O_glife:c->glyph=1;break;
	case O_petra:{int d=G.a[tp]->name(tp,"Name the top card");if(!G.lib[tp].n)break;int i=G.lib[tp].c[G.lib[tp].n-1];ev(EV_TOP,tp,i,0);move(i,G.c[i].def==d?Z_HAND:Z_GY);break;}
	case O_remench:{List b=G.bf;for(int k=0;k<b.n;k++){int i=b.c[k];Card*q=&G.c[i];if(q->zone!=Z_BF||!(q->types&T_E))continue;Card*h=q->host>=0?&G.c[q->host]:0;if(h?(h->ctl==p||(h->atk&&h->ctl!=p)):q->ctl==p){if(q->owner==p)move(i,Z_HAND);else move(i,Z_GY);}}break;}
	case O_sanct:if(lands(p,W))heal(p,1);break;
	case O_recolor:if(c)c->lace=(uint8_t)(G.a[p]->color(p,"Which color?")+1);break;
	case O_elder:if(!(lands(p,U)&&G.a[p]->yes(p,"Give up an Island for it?",src)&&sac_land(p,U,1))){move(src,Z_GY);damage(src,PL(p),n,false);}break;
	case O_alter:{int h=c->host;if(h<0)break;Def*d=DF(t);static List q;q.n=0;Eff a;memset(&a,0,sizeof a);a.tgt=(uint8_t)aura_tgt(d);for(int k=0;k<G.bf.n;k++)if(G.bf.c[k]!=h&&base_ok(p,&a,G.bf.c[k])&&match(p,t,G.bf.c[k],d->af,-1))add(&q,G.bf.c[k]);int i=choose(p,"Move it to which card?",&q,true);if(i>=0)c->host=(int16_t)i;break;}
	case O_flash:if(c->types&T_L&&!(c->color&(e->f&FL(redm)?1<<R:1<<U)))move(t,Z_HAND);else destroy(t,false);break;
	case O_delusion:c->frozen+=(uint8_t)(c->p>0?c->p:0);break;
	case O_juxtapose:for(int q=0;q<2;q++){int m[2]={-1,-1};for(int w=0;w<2;w++){List*z=those(w,q?T_A:T_C,0,-1);for(int k=0;k<z->n;k++)if(m[w]<0||DF(z->c[k])->cmc>DF(m[w])->cmc)m[w]=z->c[k];}if(m[0]>=0&&m[1]>=0){give(m[0],1);give(m[1],0);}}break;
	case O_later:G.later[p]+=n;break;
	case O_recall:{int k=0;for(;k<x&&G.hand[p].n;k++)drop(p,1,false);while(k-->0){static List q;q=G.gy[p];int i=choose(p,"Take which card?",&q,false);if(i<0)break;move(i,Z_HAND);}s->zone=Z_NONE;move(src,Z_EX);break;}
	case O_reverb:if(ISST(t)&&t-2000<G.ns)G.st[t-2000].rev=(uint8_t)(G.st[t-2000].p+1);break;
	case O_gold:if(c){ev_tap(t);c->frozen+=(uint8_t)x;}break;
	case O_eve:G.eve[p]=2;s->zone=Z_NONE;move(src,Z_EX);break;
	case O_slug:s->slug=1;break;
	case O_gdoom:c->gd=1;break;
	case O_hellfire:{List b=G.bf;int k=0;for(int q=0;q<b.n;q++)if(G.c[b.c[q]].zone==Z_BF&&G.c[b.c[q]].types&T_C&&!(G.c[b.c[q]].color>>B&1)){destroy(b.c[q],false);if(G.c[b.c[q]].zone!=Z_BF)k++;}damage(src,PL(p),k+3,false);break;}
	case O_jovial:{int k=0;List*q=those(o,T_C,FL(W),-1);k=q->n;damage(src,PL(o),2*k,false);break;}
	case O_were:if(s->p>0){s->ep--;c->bt--;}break;
	case O_mold:if(!(lands(p,B)>1&&G.a[p]->yes(p,"Give up two Swamps for it?",src)&&sac_land(p,B,2)))move(src,Z_GY);break;
	case O_shimian:c->dive=(int16_t)src;break;
	case O_takkle:{int w=c?c->owner:p;Eff a;memset(&a,0,sizeof a);a.tgt=TG_cre;List*q=those(-1,T_C,0,-1);int i=choose(w,"Curse which creature next?",q,false);if(i<0)break;s->host=(int16_t)i;break;}
	case O_abyss:{static List q;q=*those(p,T_C,FL(nonart),-1);for(int k=0;k<q.n;k++)if(G.c[q.c[k]].pro>>B&1){del(&q,q.c[k]);k--;}int i=choose(p,"Give up which creature?",&q,false);if(i>=0)destroy(i,true);break;}
	case O_wretched:{List b=G.bf;for(int k=0;k<b.n;k++)if(fights(b.c[k],src))mark_ctl(b.c[k],src,1);break;}
	case O_tomb:{int k=1;for(int q=0;q<G.gy[p].n;q++)if(DF(G.gy[p].c[q])->types&T_C)k++;s->pst=(int16_t)k;break;}
	case O_backdraft:damage(src,t,G.sorc[tp]/2,false);break;
	case O_effigy:{int k=3+s->effn;targets(p,src,&(Eff){.op=O_dmg,.tgt=TG_cre,.n=(int16_t)k},0,&l);if(l.n){int i=G.a[p]->aim(p,src,&(Eff){.op=O_dmg,.tgt=TG_cre,.n=(int16_t)k},0,&l,false);if(i>=0)damage(src,i,k,false);}break;}
	case O_chain:{int w=whose(t,p);damage(src,t,3,false);if(payfor(w,"RR","Pay RR to send it on?",src)){Eff q=*e;q.op=O_dmg;q.n=3;q.tgt=TG_any;targets(w,src,&q,0,&l);int i=l.n?G.a[w]->aim(w,src,&q,0,&l,false):-1;if(i>=0&&G.depth<20){G.depth++;q.op=O_chain;run(&q,src,w,0,i);G.depth--;}}break;}
	case O_disharmony:off_combat(t);c->tapped=0;c->eotctl=(uint8_t)(p+1);recalc();break;
	case O_feint:c->ekw|=KW(nocd);for(int k=0;k<G.bf.n;k++)if(fights(G.bf.c[k],t)){ev_tap(G.bf.c[k]);G.c[G.bf.c[k]].ekw|=KW(nocd);}break;
	case O_ooze:s->ctr++;if(!(can_pay(p,"X",s->ctr,-1,false)&&G.a[p]->yes(p,"Pay 1 for each counter?",src)&&pay(p,"X",s->ctr,-1,false,false))){ev_tap(src);damage(src,PL(p),s->ctr,false);}break;
	case O_gnome:c->dull=1;break;
	case O_cocoon:if(c)ev_tap(t);s->ctr=3;break;
	case O_hatch:if(s->host<0)break;if(s->ctr>0)s->ctr--;else{G.c[s->host].ctr++;G.c[s->host].pkw|=K_FLY;move(src,Z_GY);}break;
	case O_eureka:for(int no=0,w=p;no<2&&!G.over;w=!w){l.n=0;for(int k=0;k<G.hand[w].n;k++)if(!(DF(G.hand[w].c[k])->types&(T_I|T_S))&&!DF(G.hand[w].c[k])->aura)add(&l,G.hand[w].c[k]);int i=choose(w,"Put which card into play?",&l,true);if(i<0){no++;continue;}no=0;del(&G.hand[w],i);G.c[i].zone=Z_NONE;enter(i,w);}break;
	case O_spuzzem:destroy(t,false);s->ekw|=KW(nocd);break;
	case O_greinc:{List b=G.bf;for(int k=0;k<b.n;k++){int i=b.c[k];if(G.c[i].zone!=Z_BF||G.c[i].wby!=t)continue;int w=G.c[i].ctl;destroy(i,true);if(G.c[i].zone==Z_BF)continue;l.n=0;for(int q=0;q<G.gy[w].n;q++)if(DF(G.gy[w].c[q])->types&T_C)add(&l,G.gy[w].c[q]);int j=choose(p,"Bring back which creature?",&l,false);if(j>=0)enter(j,w);}break;}
	case O_reinc:c->reinc=(uint8_t)(p+1);break;
	case O_typhoon:damage(src,PL(o),lands(o,U),false);break;
	case O_woodel:{int k=0;for(;;){int i=choose(p,"Give up a Forest for it?",those(p,T_L,FL(forest)|FL(untapped),-1),true);if(i<0)break;move(i,Z_GY);recalc();k++;}s->bp=s->bt=(int16_t)k;break;}
	case O_axelrod:if(c)for(int k=0;k<4;k++)if(c->hitby[k]==src){heal(p,1);damage(src,PL(o),1,false);break;}break;
	case O_gabriel:{s->ppro=0;s->pkw=0;if(G.a[p]->yes(p,"Give it flying?",src))s->pkw=K_FLY;else if(G.a[p]->yes(p,"Give it first strike?",src))s->pkw=K_FIRST;else if(G.a[p]->yes(p,"Give it trample?",src))s->pkw=K_TRAMPLE;else s->pkw=KW(ramp1)|KW(ramp2);break;}
	case O_halfdane:{int i=choose(p,"Become as big as which creature?",those(-1,T_C,FL(other),src),false);if(i>=0){s->psp=G.c[i].p;s->pst=G.c[i].t;}break;}
	case O_hazezon:if(n)G.haz[p]=1;else{List b=G.bf;for(int k=0;k<b.n;k++)if(named(b.c[k],"Sand Warrior"))move(b.c[k],Z_EX);}break;
	case O_nebu:{int d=G.a[p]->name(p,"Name a card");static List h;h=G.hand[o];for(int k=0;k<x&&h.n;k++){int i=h.c[rn(h.n)];del(&h,i);ev(EV_TOP,o,i,0);if(G.c[i].def==d)discard(o,i);}break;}
	case O_rasp:if(s->wasun&&s->ctr<7)s->ctr++;break;
	case O_rohgahh:if(!payfor(p,"RRR","Pay RRR for the kobolds?",src)){List b=G.bf;for(int k=0;k<b.n;k++)if(G.c[b.c[k]].ctl==p&&(b.c[k]==src||named(b.c[k],"Kobolds of Kher Keep"))){ev_tap(b.c[k]);give(b.c[k],o);}}break;
	case O_stangg:{int i=token(p,card_find("Stangg Twin"));s->link=(int16_t)i;if(i>=0)G.c[i].link=(int16_t)src;break;}
	case O_carpet:G.carpet[p]=1;break;
	case O_scare:G.scare[p]=1;break;
	case O_chaos:{static List q;q=*those(p,G.c[t].types&(T_A|T_C|T_L),0,-1);int i=choose(p,"Give which of yours?",&q,true);if(i<0)break;for(int w=0;w<2;w++){int z=w?t:i;List b=G.bf;for(int k=0;k<b.n;k++)if(G.c[b.c[k]].host==z)move(b.c[k],Z_GY);}give(i,o);give(t,p);break;}
	case O_vault:if(G.lib[p].n){int i=G.lib[p].c[G.lib[p].n-1];move(i,Z_EX);G.c[i].by=(int16_t)src;G.c[i].mark=7;}break;
	case O_vaultget:while(G.hand[p].n)discard(p,G.hand[p].c[0]);for(int k=0;k<G.nc;k++)if(G.c[k].by==src&&G.c[k].zone==Z_EX){G.c[k].by=-1;G.c[k].mark=0;move(k,Z_HAND);}move(src,Z_GY);break;
	case O_matrix:c->mx++;break;
	case O_mirror:{int a=G.life[0];G.life[0]=G.life[1];G.life[1]=a;break;}
	case O_north:G.north[p]=1;break;
	case O_sentinel:s->pst=(int16_t)(1+(c->p>0?c->p:0));break;
	case O_sword:{int k=0;for(;;){int i=choose(p,"Add which creature's power?",those(p,T_C,0,-1),true);if(i<0||i==t)break;k+=G.c[i].p>0?G.c[i].p:0;move(i,Z_EX);recalc();}damage(src,t,k,false);break;}
	case O_egg:{l.n=0;for(int k=0;k<G.hand[p].n;k++)if(DF(G.hand[p].c[k])->types&T_C)add(&l,G.hand[p].c[k]);for(int k=0;k<G.gy[p].n;k++)if(DF(G.gy[p].c[k])->types&T_C)add(&l,G.gy[p].c[k]);int i=choose(p,"Hatch which creature?",&l,true);if(i>=0){List*z=zl(G.c[i].zone,p);del(z,i);G.c[i].zone=Z_NONE;enter(i,p);}break;}
	case O_voodoo:if(!s->tapped){int k=s->ctr;destroy(src,true);damage(src,PL(p),k,false);}break;
	case O_martyr:G.martyr[p]=1;break;
	case O_cleansing:{List b=G.bf;for(int k=0;k<b.n;k++){int i=b.c[k];if(G.c[i].zone!=Z_BF||!(G.c[i].types&T_L))continue;int w=G.c[i].ctl;if(G.life[w]>1&&G.a[w]->yes(w,"Pay 1 life to keep the land?",i)){G.life[w]--;continue;}destroy(i,false);}break;}
	case O_fasting:if(++s->ctr>4)destroy(src,true);break;
	case O_festival:G.nofight=1;break;
	case O_cry:{List b=G.bf;for(int k=0;k<b.n;k++)if(G.c[b.c[k]].zone==Z_BF&&G.c[b.c[k]].types&T_C&&G.c[b.c[k]].color&1){int w=G.c[b.c[k]].ctl;move(b.c[k],Z_EX);draw(w,1);}break;}
	case O_preacher:{int i=choose(o,"Lose which creature?",those(o,T_C,0,-1),false);if(i>=0)mark_ctl(i,src,2);break;}
	case O_amnesia:{ev(EV_LOOK,tp,p,0);List h=G.hand[tp];for(int k=0;k<h.n;k++)if(!(DF(h.c[k])->types&T_L))discard(tp,h.c[k]);break;}
	case O_dance:{static List q;q=*those(-1,T_C,FL(tok),-1);int i=choose(p,"Copy which card?",&q,false);if(i<0){move(src,Z_GY);break;}int k=copy_of(p,G.c[i].def);if(k>=0){s->link=(int16_t)k;G.c[k].link=(int16_t)src;}break;}
	case O_deepwater:G.deep[p]=1;break;
	case O_sacland:{int i=choose(p,"Give up a land",those(p,T_L,0,-1),false);if(i>=0)move(i,Z_GY);else if(n)move(src,Z_GY);break;}
	case O_allergy:if(e->when==E_ON){s->choice=(uint8_t)G.a[p]->color(p,"Choose a color");break;}damage(src,PL(p),ncol(p,s->choice),false);break;
	case O_season:if(!(G.life[p]>2&&G.a[p]->yes(p,"Pay 2 life to keep it?",src)))move(src,Z_GY);else G.life[p]-=2;break;
	case O_banshee:damage(src,t,x/2,false);damage(src,PL(p),half_up(x),false);break;
	case O_cursea:{int h=s->host;if(h<0)break;int w=G.c[h].ctl;if(G.a[w]->yes(w,"Give up the artifact to be spared 2 damage?",h))move(h,Z_GY);else damage(src,PL(w),2,false);break;}
	case O_eater:if(s->tapped){move(t,Z_EX);s->tapped=0;}break;
	case O_frank:{int k=0;for(;k<x;k++){l.n=0;for(int q=0;q<G.gy[p].n;q++)if(DF(G.gy[p].c[q])->types&T_C)add(&l,G.gy[p].c[q]);if(!l.n)break;move(choose(p,"Use which body?",&l,false),Z_EX);if(G.a[p]->yes(p,"Make it +2/+0?",src))s->bp+=2;else if(G.a[p]->yes(p,"Make it +1/+1?",src)){s->bp++;s->bt++;}else s->bt+=2;}if(k<x)move(src,Z_GY);break;}
	case O_inquis:{ev(EV_LOOK,tp,p,0);int k=0;for(int q=0;q<G.hand[tp].n;q++)if(DF(G.hand[tp].c[q])->color&1)k++;damage(src,PL(tp),k,false);break;}
	case O_nameless:{int m=ncol(o,W);for(int k=0;k<G.gy[o].n;k++)if(DF(G.gy[o].c[k])->color&1)m++;if(m>=G.life[p])m=G.life[p]-1;int k=m>0?G.a[p]->num(p,"Life to pay",m,src):0;if(k<0)k=0;G.life[p]-=k;s->bp=s->bt=(int16_t)k;break;}
	case O_fallen:if(s->mark==3||s->fell>>o&1){s->mark=3;damage(src,PL(o),1,false);}break;
	case O_worms:if(count(p,T_L)>1&&G.a[p]->yes(p,"Give up two lands to end the Worms?",src)){sac_some(p,T_L,2,"Give up a land",-1);destroy(src,false);}else if(G.life[p]>5&&G.a[p]->yes(p,"Take 5 damage to end the Worms?",src)){damage(src,PL(p),5,false);destroy(src,false);}break;
	case O_flame:{int k=lands(p,R);damage(src,PL(o),k,false);damage(src,PL(p),half_up(k),false);break;}
	case O_gobdrop:case O_touch:{l.n=0;for(int k=0;k<G.hand[p].n;k++){Def*d=DF(G.hand[p].c[k]);if(e->op==O_touch?d->kw&K_BASIC&&d->land>>GR&1:strstr(d->sub,"Goblin")!=0)add(&l,G.hand[p].c[k]);}int i=choose(p,"Put which card into play?",&l,true);if(i>=0){del(&G.hand[p],i);G.c[i].zone=Z_NONE;enter(i,p);}break;}
	case O_bandits:if(!payfor(o,"2","Pay 2 to keep it?",t))mark_ctl(t,src,1);break;
	case O_spit:if(payfor(p,"1G","Pay 1G for first strike?",src))s->ekw|=K_FIRST;else if(c)c->ekw|=K_FIRST;break;
	case O_mirrorr:if(ISST(t)&&t-2000<G.ns&&G.st[t-2000].tgt==PL(p)&&x>=2*D[G.st[t-2000].def].cmc)G.st[t-2000].tgt=PL(o);break;
	case O_rune:c->ep+=2;c->rune=1;c->tie=(int16_t)src;c->mark=0;break;
	case O_crypt:while(G.gy[tp].n)move(G.gy[tp].c[0],Z_EX);break;
	case O_wandith:if(G.hand[tp].n){int i=G.hand[tp].c[rn(G.hand[tp].n)],k=DF(i)->types&T_L?1:DF(i)->cmc;ev(EV_TOP,tp,i,0);if(G.life[tp]>k&&G.a[tp]->yes(tp,"Pay life to keep this card?",i))G.life[tp]-=k;else discard(tp,i);}break;
	case O_sorrow:{static List q;q=*those(-1,T_C,FL(blk),-1);if(q.n<2)break;int a=choose(p,"Swap which blocker?",&q,false);del(&q,a);int b=choose(p,"With which blocker?",&q,false);if(can_block(a,G.c[b].blk)&&can_block(b,G.c[a].blk)){int16_t z=G.c[a].blk;G.c[a].blk=G.c[b].blk;G.c[b].blk=z;}break;}
	/* the twelve that toss dice */
	case O_jaguar:{l.n=0;for(int k=0;k<G.nc;k++)if(G.c[k].owner==o&&DF(k)->types&T_C&&kindof(k))add(&l,k);if(l.n){int i=l.c[rn(l.n)];s->choice=(uint8_t)kindof(i);ev(EV_SAY,src,p,DF(i)->sub);}break;}
	case O_jagbury:if(s->choice&&kindof(t)==s->choice)destroy(t,true);break;
	case O_callgrave:{l.n=0;int w=rn(2);for(int z=0;z<2&&!l.n;z++,w=!w)for(int k=0;k<G.gy[w].n;k++)if(DF(G.gy[w].c[k])->types&T_C)add(&l,G.gy[w].c[k]);if(l.n){int i=l.c[rn(l.n)],m=DF(i)->cmc;enter(i,p);damage(src,PL(p),m,false);}break;}
	case O_random:for(int k=n>0?n:x;k>0&&!G.over;k--)random_fx(src,p);break;
	case O_polka:{int k=0;while(can_pay(p,"R",0,-1,false)&&k<9&&G.a[p]->yes(p,"Pay R to tap one more?",src)&&pay(p,"R",0,-1,false,false))k++;while(k-->0){static List q;q=*those(-1,T_C,FL(untapped),-1);if(!q.n)break;int i=q.c[rn(q.n)];ev_tap(i);if(strstr(DF(i)->sub,"Goblin"))G.c[i].frozen++;}break;}
	case O_azar:{int i=token(p,card_find("Spawn of Azar"));if(i>=0){G.c[i].psp=(int16_t)(1+rn(3));G.c[i].pst=(int16_t)(1+rn(3));}break;}
	case O_catapult:for(int k=0;k<x;k++){int i=rnd_cre(-1);if(i<0)break;G.c[i].bt--;}break;
	case O_struggle:{int ty=(int[]){T_A,T_C,T_L}[rn(3)];static List a,b;a=*those(p,ty,0,-1);b=*those(o,ty,0,-1);if(a.n&&b.n){int i=a.c[rn(a.n)],j=b.c[rn(b.n)];give(i,o);give(j,p);ev(EV_SAY,j,p,"changes sides");}break;}
	case O_prism:s->lace=(uint8_t)(1+rn(5));break;
	case O_knights:s->ppro|=(uint8_t)(1<<rn(5));break;
	case O_kpump:s->ep+=(int16_t)rn(3);break;
	case O_pandora:{l.n=0;for(int k=0;k<G.nc;k++)if(DF(k)->types&T_C&&!istok(k))add(&l,k);if(l.n){int d=G.c[l.c[rn(l.n)]].def;for(int q=0;q<2;q++)if(flip(src))copy_of(q,d);}break;}
	case O_arena:{ev_tap(t);int i=choose(o,"Who fights in the arena?",those(o,T_C,0,-1),false);if(i>=0){ev_tap(i);duel_of(t,i);}break;}
	case O_sewers:if(c->atk)c->ekw|=K_UNBLOCK;else if(c->blk>=0){c->ekw|=KW(nocd);G.c[c->blk].ekw|=KW(nocd);}break;
	case O_mcrypt:if(!flip(src))damage(src,PL(p),n,false);break;
	case O_lichin:G.life[p]=0;break;
	case O_brine:for(int k=0;k<4;k++)if(s->hitby[k]>=0&&G.c[s->hitby[k]].zone==Z_BF){G.c[s->hitby[k]].psp=0;G.c[s->hitby[k]].pst=2;}break;
	case O_allerkeep:if(!(lands(p,U)>1&&G.a[p]->yes(p,"Give up two Islands for it?",src)&&sac_land(p,U,2)))move(src,Z_GY);break;
	default:break;
	}
}
