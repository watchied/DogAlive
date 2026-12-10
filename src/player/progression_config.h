#ifndef PROGRESSION_CONFIG_H
#define PROGRESSION_CONFIG_H
#define SOUL_REWARD_OUTSIDE 20
#define SOUL_REWARD_DUNGEON 30
#define SOUL_REWARD_SLIME_KING 300
#define SOUL_REWARD_COFFIN 300
#define LEVEL_FIRST_COST 100
#define LEVEL_COST_MULTIPLIER 1.20
#define STAT_STR_BONUS 0.04
#define STAT_DEX_BONUS 0.05
#define STAT_HP_BONUS 0.03
#define STAT_STA_BONUS 0.04
#define STAT_REGEN_BONUS 0.01
#define STAT_BOW_REGEN_BONUS 0.01
// All bonuses are additive percentages of the initial value.
typedef enum { STAT_STR, STAT_DEX, STAT_HP, STAT_STA, STAT_COUNT } PlayerStat;
typedef struct {
    int souls, upgrades, ranks[STAT_COUNT];
    int baseHP, baseAttack, baseArrow;
    float baseStamina, baseRegen, baseBowCooldown;
} PlayerProgression;
#endif
