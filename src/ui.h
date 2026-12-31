/* Pixels, buttons and the small windows every screen shares. 320 x 240. */
#ifndef UI_H
#define UI_H
#include "ai.h"
#ifndef VERSION                             /* tools/build.sh gives the number in the file VERSION */
#define VERSION "test"
#endif
#define SW 320
#define SH 240
enum{B_UP=1,B_DOWN=2,B_LEFT=4,B_RIGHT=8,B_A=16,B_B=32,B_X=64,B_Y=128,B_L=256,B_R=512,B_SEL=1024,B_START=2048,B_QUIT=4096};
/* the platform: plat_sdl.c, plat_miyoo.c or plat_test.c */
bool pf_init(void); void pf_show(const uint32_t*px); int pf_keys(void); void pf_done(void);
extern uint32_t scr[SW*SH];
enum{C_BG=0x16141c,C_INK=0xf0e8d0,C_DIM=0x9c9480,C_GOLD=0xffce5c,C_RED=0xe85848,C_LINE=0x96784a,C_BLUE=0x242c50,C_OPP=0x401c24,C_ME=0x16382c,C_GREEN=0x70d870};
extern const uint32_t COLR[7];              /* W U B R G colorless/artifact land */
void rect(int x,int y,int w,int h,uint32_t c); void frame(int x,int y,int w,int h,uint32_t c); void panel(int x,int y,int w,int h);
int text(int x,int y,const char*s,uint32_t c); int texth(int x,int y,const char*s,uint32_t c); int textn(int x,int y,int w,const char*s,uint32_t c);
int wrap(int x,int y,int w,int maxy,const char*s,uint32_t c); void center(int y,const char*s,uint32_t c); void centerh(int y,const char*s,uint32_t c);
void sprite(int x,int y,const char*const*rows,const uint32_t*pal,bool flip);
int textb(int x,int y,const char*s,uint32_t c); int headw(const char*s);    /* the plain bold letters; how wide texth is */
enum{P_TOWN,P_VILLAGE,P_CASTLE_W,P_CASTLE_U,P_CASTLE_B,P_CASTLE_R,P_CASTLE_G};   /* the order of tools/look.py */
void stone(int x,int y,int w,int h,uint32_t c,int up);      /* speckled stone, up: raised 1, sunk -1, flat 0 */
void mat(int x,int y,int w,int h,int sign,uint32_t c);      /* stone with the mana sign 0-4 pressed in, -1: all five */
int spr_w(int id); int spr_h(int id); void blit(int id,int x,int y,bool flip); void title_bar(const char*s); void bullseye(int x,int y); void swirl(int x,int y);
extern const uint32_t MATC[5]; uint32_t lum(uint32_t c,int percent);
void pip(int x,int y,char c); int cost_draw(int right,int y,const char*c); void wood(void);
void art_load(const char*path); void art(int def,int x,int y,bool big,int dim);
void tile(int def,int x,int y); void card(int def,int x,int y,int h,const char*pt);
void keys(const char*s);                    /* "A Cast  B Back" along the bottom */
int key(void);                              /* shows the picture, waits a frame, gives the buttons just pressed */
void hold(int frames);                      /* the same, until a button or the time is up */
int menu(const char*title,const char*const*it,int n,int at); bool ask(const char*q,int def); void say(const char*title,const char*s);
void read_card(int def,const char*pt); int number(const char*q,int max);
int grid(const char*title,const int*defs,int n,bool optional);
uint32_t frame_col(int def);
extern void(*quitting)(void);                /* called when the window closes or the console switches off */
extern bool opt_big; extern char home[256];
extern int foe_color;                       /* the sign on the next foe's table; -1: the main color of the deck */
bool duel_screen(const int*me,int nme,const int*op,int nop,int lme,int lop,const char*foe,int skill);   /* true: won */
/* a deck and a collection: how many of each card */
typedef struct{uint8_t n[MAXDEF];}Pile;
int pile_size(const Pile*p); int pile_list(const Pile*p,int*out); void pile_auto(Pile*deck,const Pile*own,int colors,int size);
void deck_builder(Pile*deck,const Pile*own,const char*title);
bool pile_save(const Pile*p,const char*file); bool pile_load(Pile*p,const char*file);
void world_menu(void);
#endif
