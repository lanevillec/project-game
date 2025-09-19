#include "game.h"

void level_make(Level* lvl) {
    static Platform platforms[64];
    int n = 0;

    // Terrain height per 100px segment for a natural ground line
    lvl->segCount = 0;
    for (int i=0;i<30;i++) {
        int base = WINDOW_HEIGHT - 64;
        // gentle hills + a cliff dip
        int hill = (int)(sinf(i*0.6f)*18.0f);
        int cliff = (i>10 && i<14) ? 80 : 0;
        lvl->groundY[i] = base - hill + cliff;
        lvl->segCount++;
    }

    // Ground platforms as terrain segments
    for (int i=0;i<lvl->segCount;i++) {
        int x = i*100;
        int gy = lvl->groundY[i];
        platforms[n].rect = (SDL_Rect){x, gy, 100, WINDOW_HEIGHT-gy};
        platforms[n].active = true; n++;
    }

    platforms[n].rect = (SDL_Rect){120, lvl->groundY[1]-90, 140, 20}; platforms[n].active=true; n++;
    platforms[n].rect = (SDL_Rect){360, lvl->groundY[3]-160, 150, 20}; platforms[n].active=true; n++;
    int sx = 700; int sh = WINDOW_HEIGHT - 140; int stepw = 120; int steph = 22;
    for (int i=0;i<5;i++) { platforms[n++].rect = (SDL_Rect){ sx + i*140, sh - i*40, stepw, steph }; }
    int ax = 1400; int ay = lvl->groundY[14] - 180;
    for (int i=0;i<6;i++) {
        int dx = i*120; int dy = (i<3)? i*20 : (5-i)*20;
        platforms[n].rect = (SDL_Rect){ ax + dx, ay - dy, 110, 20 }; platforms[n].active=true; n++;
    }
    platforms[n].rect = (SDL_Rect){2100, lvl->groundY[21]-160, 160, 20}; platforms[n].active=true; n++;
    platforms[n].rect = (SDL_Rect){2350, lvl->groundY[23]-200, 160, 20}; platforms[n].active=true; n++;
    platforms[n].rect = (SDL_Rect){2600, lvl->groundY[26]-140, 180, 20}; platforms[n].active=true; n++;

    platforms[n].rect = (SDL_Rect){-40, 0, 40, WINDOW_HEIGHT}; platforms[n].active=true; n++;
    platforms[n].rect = (SDL_Rect){WORLD_WIDTH, 0, 40, WINDOW_HEIGHT}; platforms[n].active=true; n++;

    lvl->platforms = platforms;
    lvl->platformCount = n;

    static struct MovingPlatform movers[2];
    lvl->movers = movers;
    lvl->moverCount = 0;
    if (n+1 < 64) {
        int idx = n;
    platforms[idx].rect = (SDL_Rect){ 1000, lvl->groundY[10]-100, 120, 20 }; platforms[idx].active=true;
        lvl->platformCount++;
        lvl->movers[lvl->moverCount++] = (struct MovingPlatform){ .index=idx, .minX=900, .maxX=1300, .speed=70.f, .dir=1, .prevX=1000 };
        n++;
    }
    if (n+1 < 64) {
        int idx = n;
    platforms[idx].rect = (SDL_Rect){ 2000, lvl->groundY[20]-140, 100, 20 }; platforms[idx].active=true;
        lvl->platformCount++;
        lvl->movers[lvl->moverCount++] = (struct MovingPlatform){ .index=idx, .minX=1900, .maxX=2300, .speed=90.f, .dir=-1, .prevX=2000 };
        n++;
    }
    // Toggle group initially inactive
    lvl->toggleCount = 0; lvl->toggleOn = false;
    if (n+3 < 64) {
        int idxA = n; platforms[n].rect=(SDL_Rect){ 1250, WINDOW_HEIGHT-180, 50, 18 }; platforms[n].active=false; n++;
        int idxB = n; platforms[n].rect=(SDL_Rect){ 1320, WINDOW_HEIGHT-210, 60, 18 }; platforms[n].active=false; n++;
        int idxC = n; platforms[n].rect=(SDL_Rect){ 1400, WINDOW_HEIGHT-240, 70, 18 }; platforms[n].active=false; n++;
        lvl->toggleIndices[lvl->toggleCount++] = idxA;
        lvl->toggleIndices[lvl->toggleCount++] = idxB;
        lvl->toggleIndices[lvl->toggleCount++] = idxC;
    }

    // Door near the goal
    lvl->doorIndex = -1;
    if (n+1 < 64) {
        int idx = n; platforms[idx].rect=(SDL_Rect){ WORLD_WIDTH-150, WINDOW_HEIGHT-64-60, 10, 60 }; platforms[idx].active=true; n++;
        lvl->doorIndex = idx;
    }

    // Falling platforms
    static struct FallingMeta fallers[4];
    lvl->fallers = fallers; lvl->fallerCount = 0;
    if (n+1 < 64) {
        int idx = n; platforms[idx].rect=(SDL_Rect){ 900, lvl->groundY[9]-140, 90, 18 }; platforms[idx].active=true; n++;
        lvl->platformCount = n;
        lvl->fallers[lvl->fallerCount++] = (struct FallingMeta){ .index=idx, .triggerDelay=0.4f, .timer=0, .triggered=false, .fallen=false, .fallSpeed=0 };
    }
    lvl->platformCount = n;
}
