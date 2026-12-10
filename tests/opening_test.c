#include <assert.h>
#include <stdio.h>
#include "src/story/story.h"
#include "src/core/game_core.h"
static StageProgress stage;
static EnemyGroup enemies;
int main(void) {
    Player p;Player_Init(&p);
    Story story={0};bool keys[SDL_SCANCODE_COUNT]={0};
    Story_BeginOpening(&story,&p);
    assert(Story_Locked(&story) && p.x<0);
    keys[SDL_SCANCODE_SPACE]=keys[SDL_SCANCODE_J]=keys[SDL_SCANCODE_A]=true;
    for(int i=0;i<400 && story.mode==STORY_INTRO_WALK;++i) {
        float oldX=p.x;
        Story_Update(&story,&stage,&p,&enemies,keys,0.01f);
        assert(p.x>=oldX && p.direction==PLAYER_RIGHT && !p.isAttacking && !p.isShooting);
    }
    assert(story.mode==STORY_INTRO_THOUGHT && p.x==INTRO_TARGET_X && !p.isMoving);
    assert(!Coffin_Overlap(Player_Body(&p),Room_CheckpointBody(&roomDefinitions[0])));
    assert(SDL_Init(SDL_INIT_VIDEO));
    SDL_Surface *surface=SDL_CreateSurface(320,240,SDL_PIXELFORMAT_RGBA32);
    SDL_Renderer *r=SDL_CreateSoftwareRenderer(surface);assert(r);
    SDL_SetRenderDrawColor(r,45,38,45,255);SDL_RenderClear(r);
    King_DrawPixels(r,p.x+8,p.y+8,undying_player_idle_right[0],16,16,0,false);
    Story_Draw(&story,NULL,r,&p);SDL_RenderPresent(r);
    assert(SDL_SaveBMP(surface,"bin/opening_preview.bmp"));
    SDL_DestroyRenderer(r);SDL_DestroySurface(surface);SDL_Quit();
    Story_Update(&story,&stage,&p,&enemies,keys,INTRO_THOUGHT_TIME-0.1f);
    assert(Story_Locked(&story));
    Story_Update(&story,&stage,&p,&enemies,keys,0.2f);
    assert(story.mode==STORY_NORMAL && !Story_Locked(&story) && p.attackWasDown);
    Game_Update(&p,keys,0);
    assert(!p.isAttacking && !p.isCharging);
    puts("Opening walk, thought timing, input lock, clear destination and held-Space handoff passed.");
}
