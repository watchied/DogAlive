#ifndef SOUL_REWARDS_H
#define SOUL_REWARDS_H
#include "src/core/stages.h"
#include "src/player/progression.h"
// Rooms 5..9 are inside the cave; starting/garden/entrance rooms are outside.
static inline bool Souls_InsideDungeon(int room) { return room>=5 && room<=STAGE_COFFIN_ROOM; }
static inline void Souls_Claim(Player *p,bool *claimed,int hp,int reward) {
    if(hp<=0 && !*claimed) { *claimed=true;Progression_AddSouls(p,reward); }
}
static inline void Souls_Collect(Player *p,EnemyGroup *g,int room) {
    int reward=Souls_InsideDungeon(room)?SOUL_REWARD_DUNGEON:SOUL_REWARD_OUTSIDE;
    for(int i=0;i<g->ghoulCount;++i) Souls_Claim(p,&g->soulClaimed[0][i],g->ghouls[i].hp,reward);
    for(int i=0;i<g->slimeCount;++i) Souls_Claim(p,&g->soulClaimed[1][i],g->slimes[i].hp,reward);
    for(int i=0;i<g->eyeCount;++i) Souls_Claim(p,&g->soulClaimed[2][i],g->eyes[i].hp,reward);
    if(g->king.active) Souls_Claim(p,&g->kingSoulClaimed,g->king.hp,SOUL_REWARD_SLIME_KING);
    if(g->coffin.active) Souls_Claim(p,&g->coffinSoulClaimed,g->coffin.hp,SOUL_REWARD_COFFIN);
}
#endif
