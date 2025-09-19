#include "game.h"
#include <math.h>
#include <stdbool.h>

static bool aabb_intersect(SDL_Rect a, SDL_Rect b) {
    return a.x < b.x + b.w && a.x + a.w > b.x && a.y < b.y + b.h && a.y + a.h > b.y;
}

static void resolve_player_collisions(Player* p, Level* lvl, float prevY) {
    SDL_Rect prX = { (int)roundf(p->x), (int)roundf(prevY), p->w, p->h };
    for (int i=0; i<lvl->platformCount; ++i) {
    if (!lvl->platforms[i].active) continue;
    SDL_Rect r = lvl->platforms[i].rect;
        if (aabb_intersect(prX, r)) {
            if (p->vx > 0) {
                prX.x = r.x - prX.w;
            } else if (p->vx < 0) {
                prX.x = r.x + r.w;
            }
            p->vx = 0;
        }
    }
    p->x = (float)prX.x;

    SDL_Rect prY = { (int)roundf(p->x), (int)roundf(p->y), p->w, p->h };
    p->onGround = false;
    for (int i=0; i<lvl->platformCount; ++i) {
    if (!lvl->platforms[i].active) continue;
    SDL_Rect r = lvl->platforms[i].rect;
        if (aabb_intersect(prY, r)) {
            if (p->vy > 0) {
                prY.y = r.y - prY.h;
                p->onGround = true;
            } else if (p->vy < 0) {
                prY.y = r.y + r.h;
            }
            p->vy = 0;
        }
    }
    p->y = (float)prY.y;
}

void physics_integrate_and_collide(Game* g, float dt) {
    // Gravity
    g->player.vy += GRAVITY * dt;

    // Integrate
    float prevY = g->player.y;
    g->player.x += g->player.vx * dt;
    g->player.y += g->player.vy * dt;

    // Move moving platforms
    for (int i=0; i<g->level.moverCount; ++i) {
        struct MovingPlatform* mv = &g->level.movers[i];
        Platform* pl = &g->level.platforms[mv->index];
        mv->prevX = pl->rect.x;
        pl->rect.x += (int)(mv->speed * mv->dir * dt);
        if (pl->rect.x < mv->minX) { pl->rect.x = mv->minX; mv->dir *= -1; }
        if (pl->rect.x > mv->maxX) { pl->rect.x = mv->maxX; mv->dir *= -1; }
    }

    // Collide/resolve
    resolve_player_collisions(&g->player, &g->level, prevY);

    // Carry with moving platform when on top
    for (int i=0; i<g->level.moverCount; ++i) {
        struct MovingPlatform* mv = &g->level.movers[i];
        Platform* pl = &g->level.platforms[mv->index];
        SDL_Rect pr = { (int)g->player.x, (int)g->player.y, g->player.w, g->player.h };
        SDL_Rect r = pl->rect;
        SDL_Rect top = { r.x, r.y - 2, r.w, 2 };
        if (g->player.onGround && aabb_intersect(pr, top)) {
            int dx = pl->rect.x - mv->prevX;
            g->player.x += dx;
        }
    }

    // Clamp to world
    if (g->player.x < 0) g->player.x = 0;
    float maxX = (WORLD_WIDTH - g->player.w);
    if (g->player.x > maxX) g->player.x = maxX;
    if (g->player.y > WINDOW_HEIGHT - g->player.h - 1) g->player.y = WINDOW_HEIGHT - g->player.h - 1;
}
