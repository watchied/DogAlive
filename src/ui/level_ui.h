#ifndef LEVEL_UI_H
#define LEVEL_UI_H
#include "src/player/progression.h"
typedef struct { bool open; int selected; bool insufficient; } LevelMenu;
static inline void LevelMenu_Open(LevelMenu *menu,Player *p) {
    *menu=(LevelMenu){.open=true};
    p->isMoving=p->isSprinting=p->isCharging=false;p->chargeTimer=0;
    p->moveWasDown=0;p->sprintButton=0;
    for(int i=0;i<4;++i) p->tapRemaining[i]=0;
}
static inline void LevelMenu_Key(LevelMenu *menu,Player *p,SDL_Scancode key) {
    if(key==SDL_SCANCODE_W) { menu->selected=(menu->selected+STAT_COUNT-1)%STAT_COUNT;menu->insufficient=false; }
    if(key==SDL_SCANCODE_S) { menu->selected=(menu->selected+1)%STAT_COUNT;menu->insufficient=false; }
    if(key==SDL_SCANCODE_J) menu->insufficient=!Progression_Upgrade(p,(PlayerStat)menu->selected);
    if(key==SDL_SCANCODE_SPACE) { menu->open=false;p->attackWasDown=true; }
}
static inline void LevelHUD_Draw(SDL_Renderer *r,const Player *p) {
    SDL_SetRenderDrawColor(r,225,215,165,255);
    SDL_RenderDebugTextFormat(r,8,214,"Soul %d",p->progression.souls);
}
static inline void LevelMenu_Draw(SDL_Renderer *r,const LevelMenu *menu,const Player *p) {
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r,0,0,0,210);SDL_FRect screen={0,0,GAME_WIDTH,GAME_HEIGHT};SDL_RenderFillRect(r,&screen);
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(r,245,235,195,255);
    SDL_RenderDebugText(r,16,12,"CHECKPOINT");
    SDL_RenderDebugTextFormat(r,16,28,"Soul %d  Cost %d",p->progression.souls,Progression_Cost(p));
    const char *names[STAT_COUNT]={"STR","DEX","HP","STA"};
    for(int i=0;i<STAT_COUNT;++i) {
        SDL_SetRenderDrawColor(r,i==menu->selected?255:165,i==menu->selected?220:175,i==menu->selected?100:185,255);
        float y=52+i*30;
        SDL_RenderDebugTextFormat(r,16,y,"%c %s +%d",i==menu->selected?'>':' ',names[i],p->progression.ranks[i]);
    }
    SDL_SetRenderDrawColor(r,255,180,140,255);
    if(menu->insufficient) SDL_RenderDebugText(r,16,184,"Not enough Soul");
    SDL_SetRenderDrawColor(r,220,220,225,255);
    SDL_RenderDebugText(r,16,204,"W/S: Select   J: Upgrade");
    SDL_RenderDebugText(r,16,220,"Space: Exit");
}
#endif
