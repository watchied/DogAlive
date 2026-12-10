#include "src/audio/boss_music.h"
#include "src/audio/ending_music.h"
#include "src/audio/slash_sfx.h"
#include <SDL3/SDL.h>
#include <stdbool.h>
#include "src/core/game_core.h"
#include "assets/sprites/player/player_sprites.h"
#include "assets/sprites/enemies/eye_parasite_sprites.h"
#include "assets/sprites/enemies/flesh_slime_sprites.h"
#include "assets/sprites/enemies/bloodless_ghoul_sprites.h"
#include "src/enemies/bloodless_ghoul.h"
#include "assets/sprites/projectiles/arrow_sprites.h"
#include "src/combat/projectile.h"
#include "src/effects/running_effect.h"
#include "src/combat/enemy_group.h"
#include "src/ui/health_ui.h"
#include "src/core/stages.h"
#include "src/player/bow_input.h"
#include "src/effects/melee_slash.h"
#include "src/ui/slime_king_draw.h"
#include "src/ui/flesh_coffin_draw.h"
#include "src/effects/parry_effect.h"
#include "src/ui/room_objects_draw.h"
#include "src/story/story.h"
#include "src/audio/game_sfx_events.h"
#include "src/combat/soul_rewards.h"
#include "src/ui/level_ui.h"

typedef enum {
    GAME_MENU,      // หน้าก่อนเริ่มเกม
    GAME_PLAYING,   // กำลังเล่น
    GAME_PAUSED,    // หยุดเกม
    GAME_VICTORY,
    GAME_OVER      // ผู้เล่นตาย
} GameState;

#define MENU_SLIDE_TIME 0.8f // Seconds for the start screen to slide upward.

// Placeholder UI: replace this function with your own menu/pause/game-over art.
static void Draw_GameUI(SDL_Renderer *renderer, GameState state, float offsetY)
{
    if (state == GAME_PLAYING) return;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, state == GAME_MENU ? 255 : 190);
    SDL_FRect screen = {0, offsetY, GAME_WIDTH, GAME_HEIGHT};
    SDL_RenderFillRect(renderer, &screen);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    const char *title = state == GAME_MENU ? "DOG ALIVE" :
                        state == GAME_PAUSED ? "PAUSED" : state == GAME_VICTORY ? "DUNGEON CLEARED" : "GAME OVER";
    const char *action = state == GAME_MENU ? "Enter: Start" :
                         state == GAME_PAUSED ? "Esc: Resume" : state == GAME_OVER ? "Enter: Respawn" : "R: Restart";
    SDL_RenderDebugText(renderer, (GAME_WIDTH - strlen(title) * 8.0f) / 2, 88 + offsetY, title);
    SDL_RenderDebugText(renderer, (GAME_WIDTH - strlen(action) * 8.0f) / 2, 112 + offsetY, action);
    if (state == GAME_MENU) {
        SDL_RenderDebugText(renderer, 32, 200 + offsetY, "CHECKPOINTS - CLEAR TO EXIT");
        SDL_RenderDebugText(renderer, 48, 144 + offsetY, "WASD / Arrows: Move");
        SDL_RenderDebugText(renderer, 16, 160 + offsetY, "Space: Interact/Slash  J: Shoot");
        SDL_RenderDebugText(renderer, 16, 176 + offsetY, "Tap J:Shot  Hold J:Arrow type");
    } else {
        SDL_RenderDebugText(renderer, 104, 136 + offsetY, "M: Main menu");
    }
}

static void Reset_Game(StageProgress *stage, Player *p, EnemyGroup *enemies,
                       Projectile *arrows, SlimeShot *shots, RunningEffect *effect)
{
    Game_Init(p);
    *stage = (StageProgress){0};
    uint32_t seed = (uint32_t)SDL_GetPerformanceCounter();
    for (int i = 0; i < STAGE_COUNT; ++i) {
        if(Stage_IsDirt(i)) Floor_GenerateDirt(stage->floors[i], &seed);
        else Floor_Generate(stage->floors[i], &seed);
    }
    Stage_Load(0, p, enemies, arrows, shots, effect);
}
void Draw_Sprite_Simulated(SDL_Renderer *renderer, float x, float y, int w, int h, const uint16_t *sprite, bool flipX, bool flashWhite, bool flipY, bool flashPink)
{

    for (int py = 0; py < h; py++)
    {
        for (int px = 0; px < w; px++)
        {
            int srcX = flipX ? (w - 1 - px) : px;
            int srcY = flipY ? (h - 1 - py) : py;
            uint16_t color16 = sprite[srcY * w + srcX];

            if (color16 == 0x07E0)
                continue;

            uint8_t r = ((color16 >> 11) & 0x1F) * 255 / 31;
            uint8_t g = ((color16 >> 5) & 0x3F) * 255 / 63;
            uint8_t b = (color16 & 0x1F) * 255 / 31;

            if (flashWhite)
                r = g = b = 255;

            if (flashPink) {
                r = 255;
                g = 190;
                b = 190;
            }
            SDL_SetRenderDrawColor(renderer, r, g, b, 255);

            SDL_FRect rect = {
                x + px,
                y + py,
                1.0f,
                1.0f};
            SDL_RenderFillRect(renderer, &rect);
        }
    }
}

static SDL_Texture *CreateArrowTexture(SDL_Renderer *renderer, const uint16_t *sprite)
{
    SDL_Surface *surface = SDL_CreateSurface(
        ARROW_PROJECTILE_WIDTH, ARROW_PROJECTILE_HEIGHT, SDL_PIXELFORMAT_RGBA32);
    if (!surface)
        return NULL;
    for (int y = 0; y < surface->h; ++y) {
        Uint8 *row = (Uint8 *)surface->pixels + y * surface->pitch;
        for (int x = 0; x < surface->w; ++x) {
            uint16_t color = sprite[y * surface->w + x];
            Uint8 *pixel = row + x * 4;
            pixel[0] = ((color >> 11) & 31) * 255 / 31;
            pixel[1] = ((color >> 5) & 63) * 255 / 63;
            pixel[2] = (color & 31) * 255 / 31;
            pixel[3] = color == 0x07E0 ? 0 : 255;
        }
    }
    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_DestroySurface(surface);
    if (texture) {
        SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
    }
    return texture;
}

static void Draw_Projectiles(SDL_Renderer *renderer, SDL_Texture *const *textures,
                             const Projectile *shots)
{
    for (int i = 0; i < MAX_PROJECTILES; ++i) {
        const Projectile *b = &shots[i];
        if (!b->active)
            continue;
        double angle = atan2(b->vy, b->vx) * 180.0 / 3.14159265358979323846;
        // The shaft is on source row 7: rotate around its center, not the canvas center.
        SDL_FPoint pivot = {8.0f, 7.5f};
        SDL_FRect destination = {b->x - pivot.x, b->y - pivot.y,
            ARROW_PROJECTILE_WIDTH, ARROW_PROJECTILE_HEIGHT};
        SDL_Texture *texture = textures[b->type];
        SDL_RenderTextureRotated(renderer, texture, NULL, &destination,
                                 angle, &pivot, SDL_FLIP_NONE);
    }

}

static void Draw_ArrowEffects(SDL_Renderer *renderer, EnemyGroup *g)
{
    for (int i = 0; i < MAX_PROJECTILES; ++i) {
        const ArrowExplosion *e = &g->explosions[i];
        int frame = Explosion_Frame(e->timer, arrow_explosion_8frames_dark_frames_duration_ms,
            ARROW_EXPLOSION_8FRAMES_DARK_FRAMES_COUNT);
        if (frame < 0) continue;
        Draw_Sprite_Simulated(renderer, e->x - ARROW_EXPLOSION_8FRAMES_DARK_WIDTH / 2.0f,
            e->y - ARROW_EXPLOSION_8FRAMES_DARK_HEIGHT / 2.0f,
            ARROW_EXPLOSION_8FRAMES_DARK_WIDTH, ARROW_EXPLOSION_8FRAMES_DARK_HEIGHT,
            arrow_explosion_8frames_dark_frames[frame], false, false, false, false);
    }
    EnemyTarget targets[ENEMY_TARGET_CAPACITY];
    int n = EnemyGroup_Targets(g, targets);
    for (int i = 0; i < n; ++i) {
        EnemyTarget t = targets[i];
        if (t.hp <= 0 || g->burns[t.type][t.index].ticksLeft <= 0) continue;
        SDL_SetRenderDrawColor(renderer, 255, 115, 25, 255);
        for (int k = 0; k < 3; ++k) {
            float height = 3 + ((int)(g->burns[t.type][t.index].timer * 20) + k) % 3;
            SDL_FRect flame = {t.body.x + 3 + k * 4, t.body.y - height, 2, height};
            SDL_RenderFillRect(renderer, &flame);
        }
    }
}

static void Update_PlayerDeath(Player *p, float dt)
{
    if (p->hp > 0 || p->deathFinished)
        return;
    if (!p->deathStarted) {
        p->deathStarted = true;
        p->deathFrame = 0;
        p->deathTimer = 0.0f;
        p->isMoving = p->isSprinting = p->isAttacking = p->isShooting = false;
        p->isMovingUp = p->isMovingDown = p->isMovingLeft = p->isMovingRight = false;
        return; // Show the first death frame before advancing its timer.
    }
    p->deathTimer += dt;
    while (p->deathTimer >= undying_player_dead_duration_ms[p->deathFrame] / 1000.0f) {
        p->deathTimer -= undying_player_dead_duration_ms[p->deathFrame] / 1000.0f;
        if (p->deathFrame + 1 >= UNDYING_PLAYER_DEAD_COUNT) {
            p->deathFinished = true;
            p->deathTimer = 0.0f;
            break;
        }
        p->deathFrame++;
    }
}

int main(void)
{
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        return 1;
    }

    SDL_Window *window = SDL_CreateWindow("STM32 RPG Simulator", GAME_WIDTH * PC_WINDOW_SCALE, GAME_HEIGHT * PC_WINDOW_SCALE, SDL_WINDOW_RESIZABLE);
    SDL_Renderer *renderer = window ? SDL_CreateRenderer(window, NULL) : NULL;
    if (renderer && !SDL_SetRenderLogicalPresentation(renderer, GAME_WIDTH, GAME_HEIGHT,
                                                      SDL_LOGICAL_PRESENTATION_INTEGER_SCALE)) {
        SDL_Log("Could not set logical display: %s", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    SDL_Texture *arrowTexture[3] = {0};
    if (renderer) {
        arrowTexture[0] = CreateArrowTexture(renderer, arrow_projectile_arrow[0]);
        arrowTexture[1] = CreateArrowTexture(renderer, arrow_projectile_fire_arrow[0]);
        arrowTexture[2] = CreateArrowTexture(renderer, arrow_projectile_bomb_arrow[0]);
    }
    if (!arrowTexture[0] || !arrowTexture[1] || !arrowTexture[2]) {
        for (int i = 0; i < 3; ++i) SDL_DestroyTexture(arrowTexture[i]);
        SDL_Log("Could not create arrow renderer/texture: %s", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    SDL_Texture *floorAtlas = Floor_CreateAtlas(renderer);
    if (!floorAtlas) {
        SDL_Log("Could not create floor atlas: %s", SDL_GetError());
        for (int i = 0; i < 3; ++i) SDL_DestroyTexture(arrowTexture[i]);
        SDL_DestroyRenderer(renderer); SDL_DestroyWindow(window); SDL_Quit();
        return 1;
    }
    Projectile projectiles[MAX_PROJECTILES] = {0};
    RunningEffect runningEffect = {0};

    Player player;
    EnemyGroup enemies;
    StageProgress stage;
    BowInput bowInput = {0};
    LevelMenu levelMenu = {0};
    SlimeShot slimeShots[SLIME_SHOT_CAPACITY] = {0};
    Reset_Game(&stage, &player, &enemies, projectiles, slimeShots, &runningEffect);
    GameState gameState = GAME_MENU;
    bool menuSliding=false;
    float menuSlideTimer=0;
    BossMusic bossMusic={0};
    EndingMusic endingMusic={0};
    SlashSfx slashSfx={0};
    GameSfxSystem gameSfx={0};
    Story story={0};
    StoryArt storyArt={0};
    if(!StoryArt_Init(&storyArt,renderer)) {
        SDL_Log("Unable to load story backgrounds: %s",SDL_GetError());
        StoryArt_Close(&storyArt);SDL_DestroyTexture(floorAtlas);
        for(int i=0;i<3;++i) SDL_DestroyTexture(arrowTexture[i]);
        SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();return 1;
    }
    if (!SlashSfx_Init(&slashSfx)) SDL_Log("Slash sound unavailable: %s", SDL_GetError());
    if (!GameSfx_Init(&gameSfx.audio, slashSfx.device))
        SDL_Log("Game effects unavailable: %s", SDL_GetError());

    bool running = true;
    uint64_t lastTime = SDL_GetTicks();

    while (running)
    {
        uint64_t currentTime = SDL_GetTicks();
        float deltaTime = (currentTime - lastTime) / 1000.0f;
        lastTime = currentTime;
        if (deltaTime > 0.05f)
            deltaTime = 0.05f;

        SDL_Event event;
        bool shootRequested = false;
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_EVENT_QUIT)
            {
                running = false;
            }
            if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST) {
                player.isCharging = false; player.chargeTimer = 0;
                bowInput = (BowInput){0};
                shootRequested = false;
            }
            if (event.type == SDL_EVENT_KEY_UP && event.key.scancode == SDL_SCANCODE_J &&
                gameState == GAME_PLAYING && !levelMenu.open && player.hp > 0) {
                uint64_t time = event.key.timestamp ? event.key.timestamp / 1000000 : SDL_GetTicks();
                shootRequested |= BowInput_Release(&bowInput, &player, time);
            }
            if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat)
            {
                SDL_Scancode key = event.key.scancode;
                if(menuSliding) continue;
                /* A+B (Space+J on PC) is reserved for the paused boss shortcut. */
                const bool *held = SDL_GetKeyboardState(NULL);
                if (gameState == GAME_PAUSED && player.hp > 0 &&
                    (key == SDL_SCANCODE_SPACE || key == SDL_SCANCODE_J) &&
                    held[SDL_SCANCODE_SPACE] && held[SDL_SCANCODE_J]) {
                    stage.saved[stage.index] = enemies;
                    stage.visited[stage.index] = true;
                    stage.index = STAGE_FINAL_ROOM;
                    stage.completed = false; stage.returningHome = false;
                    story = (Story){0}; levelMenu.open = false;
                    Stage_Load(stage.index, &player, &enemies, projectiles, slimeShots, &runningEffect);
                    player.walkOnly = false;
                    player.attackWasDown = true;
                    bowInput = (BowInput){0}; shootRequested = false;
                    menuSliding = false; menuSlideTimer = 0;
                    gameState = GAME_PLAYING; deltaTime = 0;
                    continue;
                }

                if(levelMenu.open) {
                    LevelMenu_Key(&levelMenu,&player,key);
                    bowInput=(BowInput){0};shootRequested=false;deltaTime=0;
                    continue;
                }
                if(gameState==GAME_PLAYING && story.mode==STORY_NORMAL && key==SDL_SCANCODE_SPACE &&
                    Room_Interact(&stage,&player)) {
                    player.attackWasDown=true;
                    const RoomDefinition *room=&roomDefinitions[stage.index];
                    if(room->checkpoint && Room_Near(&player,room->checkpointX,room->checkpointY)) {
                        LevelMenu_Open(&levelMenu,&player);
                        bowInput=(BowInput){0};shootRequested=false;
                    }
                    continue;
                }
                if(gameState==GAME_PLAYING && story.mode==STORY_NORMAL && !story.helper && player.hp>0 && key>=SDL_SCANCODE_1 && key<=SDL_SCANCODE_0) {
                    int target=key==SDL_SCANCODE_0?9:key-SDL_SCANCODE_1;
                    stage.saved[stage.index]=enemies;stage.visited[stage.index]=true;
                    stage.index=target;stage.completed=false;
                    Stage_Load(target,&player,&enemies,projectiles,slimeShots,&runningEffect);
                    if(stage.visited[target]) enemies=stage.saved[target];
                    bowInput=(BowInput){0};shootRequested=false;deltaTime=0;
                }
                if (gameState == GAME_PLAYING && story.mode==STORY_NORMAL && player.hp > 0 && key == SDL_SCANCODE_J)
                    BowInput_Press(&bowInput, event.key.timestamp ? event.key.timestamp / 1000000 : SDL_GetTicks());
                if (gameState == GAME_OVER && key == SDL_SCANCODE_RETURN) {
                    story=(Story){0};
                    Stage_Respawn(&stage, &player, &enemies, projectiles, slimeShots, &runningEffect);
                    player.attackWasDown = SDL_GetKeyboardState(NULL)[SDL_SCANCODE_SPACE];
                    bowInput = (BowInput){0}; shootRequested = false;
                    gameState = GAME_PLAYING; deltaTime = 0;
                } else if ((gameState == GAME_MENU && key == SDL_SCANCODE_RETURN) ||
                    (gameState != GAME_MENU && key == SDL_SCANCODE_R)) {
                    menuSliding=gameState==GAME_MENU;menuSlideTimer=0;
                    story=(Story){0};
                    Reset_Game(&stage, &player, &enemies, projectiles, slimeShots, &runningEffect);
                    Story_BeginOpening(&story,&player);
                    bowInput = (BowInput){0}; shootRequested = false;
                    gameState = GAME_PLAYING;
                    deltaTime = 0;
                } else if (key == SDL_SCANCODE_ESCAPE) {
                    player.isCharging = false; player.chargeTimer = 0;
                    bowInput = (BowInput){0}; shootRequested = false;
                    if (gameState == GAME_PLAYING) gameState = GAME_PAUSED;
                    else if (gameState == GAME_PAUSED) {
                        gameState = GAME_PLAYING;
                        deltaTime = 0;
                    }
                } else if (key == SDL_SCANCODE_M &&
                           (gameState == GAME_PAUSED || gameState == GAME_OVER || gameState == GAME_VICTORY)) {
                    gameState = GAME_MENU;
                }
            }
        }

        if(menuSliding) {
            menuSlideTimer=fminf(MENU_SLIDE_TIME,menuSlideTimer+deltaTime);
            if(menuSlideTimer>=MENU_SLIDE_TIME) { menuSliding=false;deltaTime=0; }
        }
        const bool *keyboardState = SDL_GetKeyboardState(NULL);
        if (levelMenu.open || gameState != GAME_PLAYING || story.mode!=STORY_NORMAL || player.hp <= 0 || !(SDL_GetWindowFlags(window) & SDL_WINDOW_INPUT_FOCUS)) {
            bowInput = (BowInput){0}; shootRequested = false;
        } else BowInput_Update(&bowInput, &player, SDL_GetTicks());

        if(gameState==GAME_PLAYING && !levelMenu.open && !menuSliding) {
            Story_Update(&story,&stage,&player,&enemies,keyboardState,deltaTime);
            if(Story_Locked(&story)) {
                shootRequested=false;bowInput=(BowInput){0};
                Projectiles_Reset(projectiles);memset(slimeShots,0,sizeof(slimeShots));
                player.parryEffectTimer=fmaxf(0,player.parryEffectTimer-deltaTime*Story_TimeScale(&story));
            }
        }
        // Freeze all simulation timers and actors while a menu is open.
        if (gameState == GAME_PLAYING && !levelMenu.open && !menuSliding && !Story_Locked(&story)) {
            player.collisionGraceTimer = fmaxf(0.0f, player.collisionGraceTimer - deltaTime);
            player.invincibilityTimer = fmaxf(0.0f, player.invincibilityTimer - deltaTime);
            player.hitFlashTimer = fmaxf(0.0f, player.hitFlashTimer - deltaTime);
            player.parryEffectTimer = fmaxf(0.0f,player.parryEffectTimer-deltaTime);
            Room_Update(&stage, &player, deltaTime);
            if (player.hp > 0)
            {
                float oldX = player.x, oldY = player.y;
                bool walkKeys[SDL_SCANCODE_COUNT];
                const bool *movementKeys=keyboardState;
                if(story.mode==STORY_RETURN) {
                    memcpy(walkKeys,keyboardState,sizeof(walkKeys));
                    walkKeys[SDL_SCANCODE_SPACE]=false;movementKeys=walkKeys;
                }
                Game_Update(&player, movementKeys, deltaTime);
                if(stage.index==STAGE_ENTRANCE_ROOM) Entrance_Clamp(&player);
                Player_UpdatePotion(&player, deltaTime);
                Room_BlockMovement(&roomDefinitions[stage.index], &player, oldX, oldY);
                Stage_ClampPlayer(&player);
                SlimeShots_CheckPlayerAttack(slimeShots, &player);
                EnemyGroup_Melee(&enemies, &player);
                Projectiles_Recharge(&player, deltaTime);
                EnemyGroup_UpdateArrowEffects(&enemies, deltaTime);
                EnemyGroup_Arrows(&enemies, projectiles, deltaTime);
                Projectiles_UpdateShooting(projectiles, &player, deltaTime);
                if ((SDL_GetWindowFlags(window) & SDL_WINDOW_INPUT_FOCUS) &&
                    shootRequested) {
                    if(player.potionSelected) Player_UsePotion(&player);
                    else Projectiles_Shoot(projectiles, &player);
                }
            }
            if(story.mode!=STORY_RETURN && !enemies.coffin.rescueRequested)
                EnemyGroup_Update(&enemies, &player, slimeShots, deltaTime);
            if(enemies.coffin.active && enemies.coffin.state==FC_DEAD && story.mode==STORY_NORMAL) {
                story.helper=true;Story_Enter(&story,STORY_RETURN);
                stage.returningHome=true;stage.completed=false;player.walkOnly=true;
                Projectiles_Reset(projectiles);memset(slimeShots,0,sizeof(slimeShots));
            }
            if (player.hp == 0)
            {
                Projectiles_Reset(projectiles);
                memset(slimeShots, 0, sizeof(slimeShots));
                player.isMoving = false;
                player.isSprinting = false;
                player.isAttacking = false;
                player.isCharging = false; player.chargeTimer = 0;
                player.isShooting = false;
                player.potionUseTimer = 0;
                Update_PlayerDeath(&player, deltaTime);
            }
            RunningEffect_Update(&runningEffect, &player, deltaTime);
            Story_DogCollision(&story,&stage,&player,&enemies);
            Souls_Collect(&player,&enemies,stage.index);
            int previousStage = stage.index;
            Stage_Update(&stage, &player, &enemies, projectiles, slimeShots, &runningEffect);
            if (stage.index != previousStage) bowInput = (BowInput){0};
            if (stage.completed && story.mode!=STORY_RETURN) gameState = GAME_VICTORY;
            if (player.deathFinished) gameState = GAME_OVER;
        }
        bool coffinEncounter=(gameState==GAME_PLAYING || gameState==GAME_PAUSED) &&
            stage.index==STAGE_COFFIN_ROOM && player.hp>0 && enemies.coffin.active &&
            enemies.coffin.state!=FC_DORMANT && enemies.coffin.state!=FC_DEATH && enemies.coffin.state!=FC_DEAD;
        BossMusic_Update(&bossMusic,coffinEncounter,gameState==GAME_PAUSED || levelMenu.open);
        if(story.endingRestart) { EndingMusic_Update(&endingMusic,false,false);story.endingRestart=false; }
        bool endingPlaying=(story.mode==STORY_SLIDES || story.mode==STORY_WHITE) &&
            (gameState==GAME_PLAYING || gameState==GAME_PAUSED);
        EndingMusic_Update(&endingMusic,endingPlaying,gameState==GAME_PAUSED);
        GameSfxSnapshot soundState=GameSfx_Capture(gameState,&stage,&story,&player,
                                                   &enemies,projectiles,slimeShots);
        GameSfx_Observe(&gameSfx,&soundState,deltaTime);
        SlashSfx_Update(&slashSfx, &player, gameState==GAME_PLAYING && !levelMenu.open && !Story_Locked(&story));
        SDL_SetWindowTitle(window, gameState == GAME_MENU ? "Dog Alive | Enter: Start" :
            gameState == GAME_PAUSED ? "Paused | Esc: Resume | R: Restart | M: Main menu" :
            gameState == GAME_VICTORY ? "Dungeon cleared | R: Restart | M: Main menu" :
            gameState == GAME_OVER ? "Game over | Enter: Respawn | R: New run | M: Main menu" :
            "WASD/Arrows: move/aim | Space: interact/slash | Tap J: shoot | Hold J: arrow type | Esc: pause | R: restart");

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        if (gameState != GAME_MENU && story.mode<STORY_DEATH) {
            if(stage.index==STAGE_ENTRANCE_ROOM) {
                Story_Background(renderer,&storyArt,story.mode==STORY_EXIT_WALK?0:1,1,0);
                SDL_SetRenderDrawColor(renderer,255,255,255,255);
                SDL_RenderDebugText(renderer,96,224,"Enter the cave");
            } else Stage_Draw(renderer, floorAtlas, &stage, &enemies);
            Coffin_DrawGround(renderer,&enemies.coffin);
            for(int i=0;i<COFFIN_DUST_CAPACITY;++i) if(enemies.slimeDust.dust[i].life>0)
                King_DrawPixels(renderer,enemies.slimeDust.dust[i].x,enemies.slimeDust.dust[i].y,
                    blood_dust_frames[0],BLOOD_DUST_WIDTH,BLOOD_DUST_HEIGHT,0,false);
            Room_Draw(renderer, &stage, &player);
            if (player.isCharging) {
                SDL_FRect charge = {player.x - 4, player.y - 6, 24, 3};
                SDL_SetRenderDrawColor(renderer, 45, 45, 50, 255);
                SDL_RenderFillRect(renderer, &charge);
                charge.w *= player.chargeTimer / PLAYER_CHARGE_TIME;
                SDL_SetRenderDrawColor(renderer, 255, player.chargeTimer >= PLAYER_CHARGE_TIME ? 240 : 130, 60, 255);
                SDL_RenderFillRect(renderer, &charge);
            }
            for (int i = 0; i < RUNNING_EFFECT_CAPACITY; ++i) {
                const RunningPuff *puff = &runningEffect.puffs[i];
                if (puff->active)
                    Draw_Sprite_Simulated(renderer, puff->x, puff->y,
                        RUNNING_WIDTH, RUNNING_HEIGHT, RunningEffect_GetSprite(puff),
                        puff->flipX, false, puff->flipY, false);
            }

            // ดึง Pointer ของภาพตาม Index เฟรมปัจจุบันที่อัปเดตจาก Game_Update
            const uint16_t *const *walkSprites;
            const uint16_t *const *attackSprites;
            const uint16_t *const *shootSprites;
            const uint16_t *idleSprite;

            switch (player.direction)
            {
            case PLAYER_UP:
                walkSprites = undying_player_walk_back;
                attackSprites = undying_player_melee_back;
                shootSprites = undying_player_range_back;
                idleSprite = undying_player_idle_back[0];
                break;

            case PLAYER_DOWN:
                walkSprites = undying_player_walk_front;
                attackSprites = undying_player_melee_front;
                shootSprites = undying_player_range_front;
                idleSprite = undying_player_idle_front[0];
                break;

            case PLAYER_LEFT:
                walkSprites = undying_player_walk_left;
                attackSprites = undying_player_melee_left;
                shootSprites = undying_player_range_left;
                idleSprite = undying_player_idle_left[0];
                break;

            default:
                walkSprites = undying_player_walk_right;
                attackSprites = undying_player_melee_right;
                shootSprites = undying_player_range_right;
                idleSprite = undying_player_idle_right[0];
                break;
            }

            const uint16_t *currentSprite;

            if (player.hp <= 0)
            {
                currentSprite = undying_player_dead[player.deathFrame];
            }
            else if (player.isShooting)
            {
                currentSprite = shootSprites[player.currentFrame];
            }
            else if (player.isAttacking)
            {
                currentSprite = attackSprites[player.currentFrame];
            }
            else if (player.isMoving)
            {
                currentSprite = walkSprites[player.currentFrame];
            }
            else
            {
                currentSprite = idleSprite;
            }

            Draw_Sprite_Simulated(
                renderer,
                player.x,
                player.y,
                16,
                16,
                currentSprite,
                false, false, false, player.hitFlashTimer > 0.0f);

            for (int enemyIndex = 0; enemyIndex < enemies.ghoulCount; ++enemyIndex) {
            const Ghoul ghoul = enemies.ghouls[enemyIndex];
            if (!ghoul.deathFinished)
            {
                Draw_Sprite_Simulated(
                    renderer, ghoul.x, ghoul.y,
                    BLOODLESS_GHOUL_MELEE_ENEMY_WIDTH,
                    BLOODLESS_GHOUL_MELEE_ENEMY_HEIGHT,
                    Ghoul_GetSprite(&ghoul),
                    ghoul.direction == PLAYER_LEFT,
                    ghoul.hitFlashTimer > 0.0f, false, false);
            }

            }
            for (int enemyIndex = 0; enemyIndex < enemies.slimeCount; ++enemyIndex) {
            const FleshSlime slime = enemies.slimes[enemyIndex];
            if (!slime.deathFinished)
                Draw_Sprite_Simulated(renderer, slime.x, slime.y,
                    FLESH_SLIME_RANGE_ENEMY_WIDTH, FLESH_SLIME_RANGE_ENEMY_HEIGHT,
                    FleshSlime_GetSprite(&slime), slime.direction == PLAYER_LEFT,
                    slime.hitFlashTimer > 0, false, false);
            }
            for (int enemyIndex = 0; enemyIndex < enemies.eyeCount; ++enemyIndex) {
            const EyeParasite eye = enemies.eyes[enemyIndex];
            if (eye.state == EYE_PARASITE_ATTACK) {
                float cx = eye.x + ACTOR_HALF_SIZE, cy = eye.y + ACTOR_HALF_SIZE;
                float radius = EYE_PARASITE_BLAST_RADIUS;
                SDL_SetRenderDrawColor(renderer, 255, 180, 60, 255);
                SDL_FPoint ring[65];
                for (int i = 0; i <= 64; ++i) {
                    float angle = i * 6.28318530718f / 64;
                    ring[i] = (SDL_FPoint){cx + cosf(angle) * radius, cy + sinf(angle) * radius};
                }
                SDL_RenderLines(renderer, ring, 65);
            }
            if (!eye.deathFinished)
                Draw_Sprite_Simulated(renderer, eye.x, eye.y,
                    EYE_PARASITE_BOMB_ENEMY_WIDTH, EYE_PARASITE_BOMB_ENEMY_HEIGHT,
                    EyeParasite_GetSprite(&eye), eye.direction == PLAYER_LEFT,
                    eye.hitFlashTimer > 0, false, false);
            int burstFrame = Explosion_Frame(eye.explosionTimer, flesh_burst_frames_duration_ms,
                FLESH_BURST_FRAMES_COUNT);
            if (burstFrame >= 0)
                Draw_Sprite_Simulated(renderer,
                    eye.x + ACTOR_HALF_SIZE - FLESH_BURST_WIDTH / 2.0f,
                    eye.y + ACTOR_HALF_SIZE - FLESH_BURST_HEIGHT / 2.0f,
                    FLESH_BURST_WIDTH, FLESH_BURST_HEIGHT,
                    flesh_burst_frames[burstFrame], false, false, false, false);
            }
            for (int i = 0; i < SLIME_SHOT_CAPACITY; ++i) {
                const SlimeShot *s = &slimeShots[i];
                if (s->active)
                    // The visible bullet is centered at (8, 10) in its 16x16 canvas.
                    Draw_Sprite_Simulated(renderer, s->x - 8, s->y - 10,
                        SLIME_BULLET_WIDTH, SLIME_BULLET_HEIGHT, s->ordinarySlime?slime_bullet_slime[0]:slime_bullet_flesh_slime[0],
                        false, s->hitFlashTimer > 0, false, false);
            }
            Draw_Projectiles(renderer, arrowTexture, projectiles);
            King_Draw(renderer, &enemies.king);
            Coffin_Draw(renderer, &enemies.coffin);
            MeleeSlash_Player(renderer, &player);
            ParryEffect_Draw(renderer,&player);
            for (int i = 0; i < enemies.ghoulCount; ++i)
                MeleeSlash_Ghoul(renderer, &enemies.ghouls[i]);
            Draw_ArrowEffects(renderer, &enemies);

            if(story.mode!=STORY_RESCUE && story.mode!=STORY_EXIT_WALK && !Story_Opening(&story)) {
                HUD_Draw(renderer, &player);
                LevelHUD_Draw(renderer,&player);
            }
        }
        if(gameState!=GAME_MENU) {
            Story_Draw(&story,&storyArt,renderer,&player);
            if(story.mode==STORY_RESCUE) ParryEffect_Draw(renderer,&player);
        }
        Draw_GameUI(renderer, gameState, 0);
        if(menuSliding) {
            float progress=menuSlideTimer/MENU_SLIDE_TIME;
            float eased=progress*progress*(3-2*progress);
            Draw_GameUI(renderer,GAME_MENU,-GAME_HEIGHT*eased);
        }
        if(levelMenu.open) LevelMenu_Draw(renderer,&levelMenu,&player);

        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    BossMusic_Close(&bossMusic);
    EndingMusic_Close(&endingMusic);
    GameSfx_Close(&gameSfx.audio);
    SlashSfx_Close(&slashSfx);
    StoryArt_Close(&storyArt);
    SDL_DestroyTexture(floorAtlas);
    for (int i = 0; i < 3; ++i) SDL_DestroyTexture(arrowTexture[i]);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
