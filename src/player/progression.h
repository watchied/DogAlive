#ifndef PLAYER_PROGRESSION_H
#define PLAYER_PROGRESSION_H
#include <math.h>
#include <limits.h>
#include "src/player/player.h"
static inline int Progression_Cost(const Player *p) {
    double cost=LEVEL_FIRST_COST*pow(LEVEL_COST_MULTIPLIER,p->progression.upgrades);
    return !isfinite(cost) || cost>=INT_MAX?INT_MAX:(int)ceil(cost-1e-8);
}
static inline void Progression_AddSouls(Player *p,int amount) {
    if(amount>0) p->progression.souls=p->progression.souls>INT_MAX-amount?INT_MAX:p->progression.souls+amount;
}
static inline void Progression_Apply(Player *p) {
    PlayerProgression *v=&p->progression;
    p->attackDamage=(int)lround(v->baseAttack*(1+STAT_STR_BONUS*v->ranks[STAT_STR]));
    p->arrowDamage=(int)lround(v->baseArrow*(1+STAT_DEX_BONUS*v->ranks[STAT_DEX]));
    p->maxHP=(int)lround(v->baseHP*(1+STAT_HP_BONUS*v->ranks[STAT_HP]));
    p->maxStamina=(float)(v->baseStamina*(1+STAT_STA_BONUS*v->ranks[STAT_STA]));
    p->shootCooldown=(float)(v->baseBowCooldown/(1+STAT_BOW_REGEN_BONUS*v->ranks[STAT_STA]));
    p->staminaRegen=(float)(v->baseRegen*(1+STAT_REGEN_BONUS*v->ranks[STAT_STA]));
}
static inline bool Progression_Upgrade(Player *p,PlayerStat stat) {
    int cost=Progression_Cost(p);
    if(stat<0 || stat>=STAT_COUNT || p->hp<=0 || p->progression.souls<cost || cost==INT_MAX) return false;
    p->progression.souls-=cost;
    ++p->progression.upgrades;++p->progression.ranks[stat];
    float oldCooldown=p->shootCooldown;
    Progression_Apply(p);
    if(oldCooldown>0) p->shootTimer*=p->shootCooldown/oldCooldown;
    p->hp=p->maxHP;p->stamina=p->maxStamina;
    return true;
}
#endif
