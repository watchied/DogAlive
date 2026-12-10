#include <assert.h>
#include <stdio.h>
#include "src/combat/soul_rewards.h"
#include "src/ui/level_ui.h"
#include "src/core/room_interactions.h"
#include "src/core/game_core.h"
static EnemyGroup enemies;
static StageProgress stage;
static Projectile arrows[MAX_PROJECTILES];
static SlimeShot shots[SLIME_SHOT_CAPACITY];
int main(void) {
    Player p;Player_Init(&p);
    assert(Progression_Cost(&p)==100 && p.progression.souls==0);
    assert(!Progression_Upgrade(&p,STAT_HP));
    p.progression.baseHP=100;p.progression.baseAttack=100;p.progression.baseArrow=20;
    Progression_AddSouls(&p,1000);
    assert(Progression_Upgrade(&p,STAT_HP) && p.maxHP==103 && p.progression.souls==900);
    assert(Progression_Cost(&p)==120);
    assert(Progression_Upgrade(&p,STAT_HP) && p.maxHP==106);
    assert(Progression_Cost(&p)==144);
    assert(Progression_Upgrade(&p,STAT_HP) && p.maxHP==109 && p.progression.souls==636);
    assert(Progression_Cost(&p)==173);
    assert(Progression_Upgrade(&p,STAT_STR) && p.attackDamage==104 && p.maxHP==109);
    assert(Progression_Cost(&p)==208);
    assert(Progression_Upgrade(&p,STAT_DEX) && p.arrowDamage==21);
    Progression_AddSouls(&p,1000);
    p.shootTimer=p.shootCooldown*0.5f;
    assert(Progression_Upgrade(&p,STAT_STA));
    assert(fabsf(p.maxStamina-PLAYER_MAX_STAMINA*1.04f)<0.001f);
    assert(fabsf(p.staminaRegen-PLAYER_STAMINA_REGEN*1.01f)<0.001f);
    assert(fabsf(p.shootCooldown-PLAYER_SHOOT_COOLDOWN/1.01f)<0.001f);
    assert(fabsf(p.shootTimer/p.shootCooldown-0.5f)<0.001f);
    bool keys[SDL_SCANCODE_COUNT]={0};p.stamina=0;
    Game_Update(&p,keys,0.1f);assert(fabsf(p.stamina-p.staminaRegen*0.1f)<0.001f);
    Player fresh;Player_Init(&fresh);
    EnemyGroup_InitCounts(&enemies,1,1,1);
    Souls_Collect(&fresh,&enemies,1);assert(fresh.progression.souls==0);
    enemies.ghouls[0].hp=0;Souls_Collect(&fresh,&enemies,1);assert(fresh.progression.souls==20);
    Souls_Collect(&fresh,&enemies,1);assert(fresh.progression.souls==20);
    enemies.slimes[0].hp=0;enemies.eyes[0].hp=0;
    Souls_Collect(&fresh,&enemies,5);assert(fresh.progression.souls==80);
    King_Init(&enemies.king,160,120);enemies.king.hp=0;
    Souls_Collect(&fresh,&enemies,STAGE_BOSS_ROOM);assert(fresh.progression.souls==380);
    stage.saved[1]=enemies;enemies=stage.saved[1];
    Souls_Collect(&fresh,&enemies,1);assert(fresh.progression.souls==380);
    LevelMenu menu={0};LevelMenu_Open(&menu,&p);assert(menu.open);
    LevelMenu_Key(&menu,&p,SDL_SCANCODE_W);assert(menu.selected==STAT_STA);
    LevelMenu_Key(&menu,&p,SDL_SCANCODE_S);assert(menu.selected==STAT_STR);
    int upgrades=p.progression.upgrades;
    LevelMenu_Key(&menu,&p,SDL_SCANCODE_J);assert(p.progression.upgrades==upgrades+1);
    LevelMenu_Key(&menu,&p,SDL_SCANCODE_SPACE);assert(!menu.open && p.attackWasDown);
    RunningEffect effect={0};stage.index=0;
    int souls=p.progression.souls;int maxHP=p.maxHP;float regen=p.staminaRegen;
    Stage_Respawn(&stage,&p,&enemies,arrows,shots,&effect);
    assert(p.progression.souls==souls && p.maxHP==maxHP && p.staminaRegen==regen);
    assert(p.progression.upgrades==upgrades+1);
    Player_Init(&fresh);assert(fresh.progression.upgrades==0 && fresh.progression.souls==0);
    assert(SDL_Init(SDL_INIT_VIDEO));
    SDL_Surface *surface=SDL_CreateSurface(320,240,SDL_PIXELFORMAT_RGBA32);
    SDL_Renderer *renderer=SDL_CreateSoftwareRenderer(surface);assert(renderer);
    LevelMenu_Open(&menu,&p);menu.selected=STAT_STA;LevelMenu_Draw(renderer,&menu,&p);
    SDL_RenderPresent(renderer);assert(SDL_SaveBMP(surface,"bin/level_menu_preview.bmp"));
    SDL_DestroyRenderer(renderer);SDL_DestroySurface(surface);SDL_Quit();
    puts("Soul rewards, repeat claims, stacking costs, base stats, stamina/bow regeneration, menu and respawn passed.");
}
