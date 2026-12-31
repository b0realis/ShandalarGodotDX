#ifndef AI_H
#define AI_H
#include "game.h"
extern Agent AI;
extern int ai_skill[2];            /* 0 a beginner, 1 decent, 2 its best */
int worth(int i); int def_worth(int d);
int deck_make(int colors,int size,int power,int*out);   /* a deck of the colors, power 0..3 */
#endif
