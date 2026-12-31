/* ShandalarGodotDX: the duel. Plain C99, no allocation after start-up. */
#ifndef GAME_H
#define GAME_H
#include <stdint.h>
#include <stdbool.h>
#define MAXDEF 1000
#define MAXC 700            /* cards in one duel, tokens included */
#define MAXAB 8
/* numbers the card table spells with a letter: X, the target's mana value, the target's hand, counters here, power here, what was given up */
enum{XN=-99,NM=-98,NK=-97,NN=-96,NP=-95,NS=-94,NH=-93};
#define PL(p) (1000+(p))    /* a player as a target */
#define ST(i) (2000+(i))    /* a stack item as a target */
#define ISPL(t) ((t)>=1000&&(t)<2000)
#define ISST(t) ((t)>=2000)
enum{W,U,B,R,GR,CL};        /* colors; CL = colorless mana */
enum{T_C=1,T_A=2,T_E=4,T_I=8,T_S=16,T_L=32};
#define KWS X(fly)X(reach)X(first)X(trample)X(vigil)X(haste)X(def)X(nountap)X(must)X(fear)X(invis)X(unblock)X(token)X(basic)\
 X(noatk)X(band)X(nofly)X(shroud)X(shroudsp)X(noaura)X(noartblk)X(nobig)X(nowallblk)X(flywall)X(artwhite)X(ramp1)X(ramp2)X(noblock)\
 X(nocd)X(nocdt)X(nodmg)X(nodeal)X(nowalk)X(nofirst)X(noband)X(nodef)X(nodmgart)X(nodmgartc)X(shrart)X(nodmgcre)X(nodmgblk)X(nodmgench)\
 X(nodmgwall)X(nodmgsp)X(entap)X(noredblk)X(legwalk)
enum{
#define X(a) KB_##a,
KWS
#undef X
KB_COUNT};
#define KW(a) (1ull<<KB_##a)
#define K_FLY KW(fly)
#define K_REACH KW(reach)
#define K_FIRST KW(first)
#define K_TRAMPLE KW(trample)
#define K_VIGIL KW(vigil)
#define K_HASTE KW(haste)
#define K_DEF KW(def)
#define K_NOUNTAP KW(nountap)
#define K_MUST KW(must)
#define K_FEAR KW(fear)
#define K_INVIS KW(invis)
#define K_UNBLOCK KW(unblock)
#define K_TOKEN KW(token)
#define K_BASIC KW(basic)
enum{E_DO=1,E_AB,E_UP,E_AURA,E_AND,E_ON,E_ST};
/* filters: cre.fly.opp = a flying creature an opponent controls */
#define FLTS X(W)X(U)X(B)X(R)X(G)X(fly)X(nofly)X(atk)X(blk)X(fight)X(tapped)X(untapped)X(opp)X(own)X(nonart)X(art)X(noB)X(noW)X(leg)X(wall)X(nowall)\
 X(enchd)X(bare)X(plains)X(isl)X(swamp)X(mount)X(forest)X(djinn)X(goblin)X(dwarf)X(orc)X(kobold)X(keep)X(eleph)X(asm)X(weak)X(other)X(one)X(weaker)X(light)\
 X(islw)X(basic)X(cre)X(noncre)X(inst)X(ench)X(is)X(ia)X(mine)X(tok)X(tough3)X(cmcx)X(foe)X(onland)X(onown)X(dmgd)X(walled)X(kill)X(attd)X(tb)X(redm)X(blui)
enum{
#define X(a) FB_##a,
FLTS
#undef X
FB_COUNT};
#define FL(a) (1ull<<FB_##a)
#define OPS X(none)X(dmg)X(life)X(draw)X(destroy)X(bury)X(swords)X(disint)X(bounce)X(counter)X(pump)X(gain)X(regen)\
 X(prevent)X(preventme)X(salve)X(mana)X(tap)X(untap)X(twiddle)X(discard)X(discardr)X(reanim)X(animdead)X(raise)X(regrow)\
 X(tutor)X(wipe)X(quake)X(hurricane)X(walk)X(twister)X(wheel)X(lace)X(berserk)X(psi)X(artil)X(drain)X(fog)X(cop)X(balance)\
 X(blast)X(sink)X(spellblast)X(manashort)X(sacmana)X(simul)X(channel)X(whelp)X(look)X(token)X(pest)X(sacself)X(untapself)\
 X(untaphost)X(karma)X(surge)X(vise)X(pit)X(hordes)\
 X(exile)X(ctr)X(perm)X(setpt)X(setpow)X(pgain)X(steal)X(gear)X(freeze)X(noreg)X(fight)X(mill)X(poison)X(doom)X(doomc)X(back)X(tint)X(become)\
 X(switch)X(tax)X(taxm)X(manax)X(manac)X(wind)X(jail)X(redir)X(halflife)X(drainpower)X(hack)X(sleight)X(siren)X(blaze)X(volcano)X(contract)\
 X(darkpact)X(attorney)X(earthbind)X(orders)X(fork)X(camo)X(forestize)X(kudzu)X(vital)X(arrange)X(peek)X(mire)X(mask)X(monolith)X(landtax)\
 X(carrion)X(tapmana)X(erosion)X(hurkyl)X(leviathan)X(mindbomb)X(sindbad)X(erg)X(ragman)X(poltergeist)X(bloodlust)X(manaclash)X(tempest)X(dust)\
 X(winds)X(nafs)X(rebirth)X(wilds)X(dervish)X(winterblast)X(lamp)X(unctr)X(both)X(suleiman)X(tablet)X(tower)X(warmachine)X(clay)X(shift)X(tetra)\
 X(rack)X(avenger)X(abu)X(serdjinn)X(witches)X(flipout)X(rukh)X(cyclone)X(honey)X(erhnam)X(ghazban)X(meta)X(bird)X(save)X(ring)X(tie)X(polarity)\
 X(drafna)X(transmute)X(grem)X(yawg)X(artisans)X(mkart)X(cane)X(sylex)X(intervene)X(glife)X(authority)X(petra)X(remench)X(sanct)X(recolor)\
 X(elder)X(alter)X(flash)X(delusion)X(invoke)X(juxtapose)X(later)X(recall)X(reverb)X(gold)X(eve)X(slug)X(gdoom)X(hellfire)X(jovial)X(were)X(mold)\
 X(shimian)X(takkle)X(abyss)X(wretched)X(tomb)X(backdraft)X(effigy)X(chain)X(disharmony)X(feint)X(ooze)X(gnome)X(cocoon)X(hatch)X(eureka)X(spuzzem)\
 X(greinc)X(reinc)X(typhoon)X(woodel)X(axelrod)X(gabriel)X(halfdane)X(hazezon)X(nebu)X(rasp)X(rohgahh)X(stangg)X(carpet)X(chaos)X(vault)X(vaultget)\
 X(matrix)X(mirror)X(north)X(sentinel)X(sword)X(egg)X(voodoo)X(martyr)X(cleansing)X(fasting)X(festival)X(cry)X(preacher)X(amnesia)X(dance)X(deepwater)\
 X(sacland)X(allergy)X(banshee)X(cursea)X(eater)X(frank)X(inquis)X(nameless)X(season)X(fallen)X(worms)X(flame)X(gobdrop)X(touch)X(bandits)X(spit)X(mirrorr)\
 X(rune)X(scare)X(crypt)X(wandith)X(barge)X(haven)X(sorrow)X(jaguar)X(jagbury)X(callgrave)X(random)X(polka)X(azar)X(catapult)X(struggle)X(prism)X(knights)\
 X(kpump)X(pandora)X(bazaar)X(arena)X(sewers)X(mcrypt)X(leech)X(lichin)X(brine)X(allerkeep)
enum{
#define X(a) O_##a,
OPS
#undef X
O_COUNT};
#define TGTS X(none)X(any)X(player)X(playerS)X(opp)X(you)X(cre)X(nbcre)X(wall)X(tapped)X(weakcre)X(blocker)X(owncre)X(art)X(ench)\
 X(ae)X(land)X(acl)X(perm)X(permB)X(redany)X(blueany)X(spell)X(spellG)X(spellB)X(gycre)X(gyall)X(gyany)X(self)X(host)\
 X(cl)X(aura)X(abil)X(gx)X(gxa)X(oth)X(ctl)X(hctl)X(same)X(oppl)
enum{
#define X(a) TG_##a,
TGTS
#undef X
TG_COUNT};
#define EVS X(enter)X(dies)X(leaves)X(atk)X(blk)X(bbl)X(bnb)X(unb)X(eoc)X(dealt)X(hitp)X(tap)X(atap)X(cast)X(ocast)X(end)X(myend)X(odraw)X(mydraw)\
 X(hostdies)X(artdies)X(hurt)X(mana)X(credies)
enum{
#define X(a) V_##a,
EVS
#undef X
V_COUNT};
#define TAGS X(castle)X(conversion)X(crusade)X(bodyguard)X(animate)X(clone)X(control)X(copyart)X(bond)X(lifetap)X(lordmer)X(terrain)\
 X(island)X(venom)X(stasis)X(badmoon)X(presence)X(blackx)X(gloom)X(hypno)X(nether)X(swamps)X(paralyze)X(pest)X(rats)X(ghoul)\
 X(sengir)X(zombiemaster)X(goblinking)X(ironclaw)X(warlord)X(flare)X(barbs)X(oriflamme)X(sedge)X(smoke)X(wolf)X(basilisk)\
 X(fastbond)X(fungus)X(livinglands)X(lure)X(enchantress)X(wild)X(ankh)X(cupW)X(cupU)X(cupB)X(cupR)X(cupG)X(dingus)X(gauntlet)\
 X(mine)X(juggernaut)X(kormus)X(vault)X(meek)X(disk)X(soulnet)X(sunglasses)X(orb)\
 X(consecrate)X(sanctuary)X(vesuvan)X(lich)X(river)X(hydra)X(two)X(liege)X(clock)X(charge)X(leng)X(timevault)X(mob)X(brainwash)X(kismet)X(flux)\
 X(tortoise)X(levi)X(exiledies)X(mountatk)X(tired)X(magnetic)X(sylvan)X(song)X(stay)X(fellwar)X(rack4)X(factory)X(jihad)X(noland)X(gbeast)X(ali)\
 X(nomad)X(kird)X(bottle)X(desert)X(damping)X(martyrs)X(powerart)X(avenger)X(workshop)X(urza)X(akron)X(voices)X(nimbus)X(offW)X(offU)X(offB)X(offR)X(offG)\
 X(guardians)X(lifeblood)X(moat)X(caltrops)X(dreams)X(equil)X(purge)X(puppet)X(cloak)X(chains)X(evileye)X(imprison)X(shadows)X(bogardan)X(effigy)X(caverns)\
 X(phoenix)X(arboria)X(turtle)X(ichneumon)X(plane)X(wombat)X(revelation)X(dakkon)X(johan)X(ancients)X(bhorse)X(foret)X(matrix)X(gate)X(calendar)X(wallure)\
 X(voodoo)X(tabernacle)X(fastingt)X(vortex)X(kelp)X(waterwurm)X(seasont)X(wormst)X(moon)X(caves)X(shrine)X(flarg)X(lurker)X(people)X(twin)X(jag)X(gem)
enum{
#define X(a) S_##a,
TAGS
#undef X
S_COUNT};
/* extra costs and moments */
enum{Q_SACC=1,Q_SACA=2,Q_SACF=4,Q_SACS=8,Q_SACG=16,Q_DISC=32,Q_DISR=64,Q_DISL=128,Q_LAST=256,Q_UPK=512,Q_MYT=1024,Q_NEAR=2048,Q_COMB=4096,Q_ANY=8192,
	Q_EXS=1<<14,Q_TWICE=1<<15,Q_ALLC=1<<16,Q_TWOC=1<<17,Q_GYC=1<<18,Q_MAIN=1<<19,Q_EXC=1<<20,Q_SEVEN=1<<21,Q_FOE=1<<22,Q_ANYUP=1<<23,Q_EOC=1<<24,
	Q_ATT=1<<25,Q_BLK=1<<26,Q_HTAP=1<<27,Q_RESTED=1<<28,Q_LATE=1<<29,Q_FOEUP=1<<30,Q_FOET=1u<<31};
typedef struct{
	uint16_t op; uint8_t when,tgt,tap,sac,ctr,once,who,mode,ev,all,cnt,life,pr,wk;   /* who: 0 me 1 each 2 host 3 opp. mode: 0 free 1 pay 2 may. all: 1 every one, 2 pick cnt */
	int16_t n,n2; uint32_t req; uint64_t arg,f; char cost[10];
}Eff;
typedef struct{
	const char*name,*sub,*text; char cost[10],set;
	uint8_t types,aura,color,land,pro,walk,cmc,nab,leg,world,tagged; int8_t p,t; uint64_t kw,af; uint32_t only; Eff ab[MAXAB]; uint32_t tags[8];
}Def;
enum{Z_NONE,Z_LIB,Z_HAND,Z_BF,Z_GY,Z_EX,Z_STACK,Z_ANTE};
#define NOSET (-100)
typedef struct{
	int16_t def,odef,host,atk,ctr,dmg,ep,et,p,t,sengir; uint8_t owner,own0,ctl,ctl0,zone,tapped,sick,blocked,regen,prev,noregen;
	uint8_t color,land,pro,walk,types,lace,choice,doom,used,cop,ex,uses; uint64_t kw,ekw,pkw; int16_t blk,blk2;
	int16_t bp,bt,sp,st,psp,pst,ani,anit,lent,link,by,tie,fby,dive,hitby[4],redir,effn; uint8_t lentk,eotctl,frozen,band,blkall,stuck,attl,atkd,fought,walled,till,tillw,tilla,mark;
	uint8_t ewalk,epro,ppro,tint,mire,dull,hk,sl,mono,rune,glyph,gd,reinc,save,mx,swap,slug,fell,side,wasun,mfr,wait; int16_t wby;
}Card;                      /* blk: the attacker this one blocks; atk: 1 attacking */
typedef struct{int16_t card,x,tgt,def; int8_t ab; uint8_t p,copy,rev;}Item;
enum{A_PASS,A_PLAY,A_AB,A_CONCEDE};
typedef struct{int8_t kind,ab; int16_t card,x,tgt;}Act;
enum{P_UPKEEP,P_DRAW,P_MAIN1,P_ATTACK,P_BLOCK,P_MAIN2,P_END};
typedef struct{int16_t n,c[MAXC];}List;
typedef struct Agent{
	Act (*act)(int p);
	void(*attack)(int p,List*out);                /* fill with attackers */
	void(*block)(int p);                          /* sets G.c[b].blk */
	int (*pick)(int p,const char*why,List*l,bool optional);
	bool(*yes)(int p,const char*why,int card);
	int (*color)(int p,const char*why);
	int (*aim)(int p,int src,Eff*e,int x,List*l,bool optional);   /* a target, players too */
	int (*num)(int p,const char*why,int max,int card);
	int (*name)(int p,const char*why);            /* any card there is */
}Agent;
enum{EV_CAST,EV_ABILITY,EV_RESOLVE,EV_DAMAGE,EV_DIE,EV_PHASE,EV_ATTACK,EV_BLOCK,EV_LOOK,EV_SAY,EV_TURN,EV_TOP};
typedef struct{int mask,kind,src;}Shield;          /* mask: colors, 32 artifact, 64 any. kind: 0 prevent, v life, h half, e strike back, f all but one, p to a creature */
typedef struct{
	Card c[MAXC]; int nc;
	List lib[2],hand[2],gy[2],ante[2],bf;
	int life[2],pool[2][6],turn,turnno,phase,over,winner,landplays[2],extra[2],fog,prev[2],hurt[2],died,surge[2],channel[2],draws;
	Shield sh[2][16]; int nsh[2],poison[2],sanct[2],later[2],lamp[2],ring[2],last[2],rukh[2],haz[2],eve[2],asp[2],arth[2],carpet[2],scare[2],martyr[2],north[2],deep[2];
	int attd[2],acted[2],acting[2],inst[2],sorc[2],nofight,eoc,camo,payart,payspell,actor,depth,entx,rev,step,bandn;
	Item st[40]; int ns; Agent*a[2]; const char*name[2];
	void(*ev)(int ev,int a,int b,const char*s);
}Game;
extern Game G; extern Def D[MAXDEF]; extern int ND,duel_stake[2];
void cards_load(char*text); int card_find(const char*name);
#define DF(i) (&D[G.c[i].def])
static inline bool has_tag(const Def*d,int t){return d->tags[t>>5]>>(t&31)&1;}
#define HT(d,a) has_tag(d,S_##a)
static inline bool tag(int i,int t){return has_tag(&D[G.c[i].def],t);}
uint32_t rnd(void); void rseed(uint32_t s); int rn(int n);
void duel(const int*d0,int n0,const int*d1,int n1,int life0,int life1,int first);
void recalc(void); int nstat(int tag,int who);     /* who -1 = both */
Eff*abil(int i,int k); int nabil(int i);
void targets(int p,int src,Eff*e,int x,List*l); bool needs_target(Eff*e);
Eff*spell_eff(int i); int aura_tgt(Def*d); bool match(int p,int src,int t,uint64_t f,int x);
void cost_of(int p,int i,int k,char*out);          /* k<0: the spell itself */
bool can_pay(int p,const char*cost,int x,int skip,bool blackx); int max_x(int p,const char*cost,int skip,bool blackx);
bool can_play(int p,int i); bool can_use(int p,int i,int k);
bool can_attack(int i); bool can_block(int b,int a); bool playable(int p,List*l);
int mana_now(int p); int amount(int v,int src,int x,int t); bool shielded_from(int p,int mask);
int holder(int i);         /* after the duel: who goes home with the card */
#endif
