#include "game.h"
#include <math.h>

static void tile_layer(Game* g, Texture* t, float parallax, int y) {
    if (!t || !t->tex) return;
    int tw = t->w ? t->w : 256; int th = t->h ? t->h : 128;
    float cx = g->camera.x;
    float offset = -fmodf(cx * parallax, (float)tw);
    for (float x = offset; x < WINDOW_WIDTH; x += tw) {
        SDL_Rect dst = { (int)x, y, tw, th };
        SDL_RenderCopy(g->renderer, t->tex, NULL, &dst);
    }
}

static void draw_platforms(Game* g) {
    for (int i = 0; i < g->level.platformCount; ++i) {
        Platform* pl = &g->level.platforms[i];
        SDL_Rect r = pl->rect; r.x -= (int)g->camera.x;
        if (!pl->active) {
            SDL_SetRenderDrawBlendMode(g->renderer, SDL_BLENDMODE_BLEND);
        }
        bool isGround = r.h > 40; // heuristic: tall rects are ground columns
        if (isGround && g->tileGround.tex) {
            // grass top strip
            if (g->tileGrassTop.tex) {
                int tw = g->tileGrassTop.w; int th = g->tileGrassTop.h; if (tw<=0) tw=32; if (th<=0) th=18;
                for (int x = r.x; x < r.x + r.w; x += tw) {
                    SDL_Rect dst = { x, r.y - (th-2), tw, th };
                    if (dst.x + dst.w > r.x + r.w) dst.w = (r.x + r.w) - dst.x;
                    SDL_RenderCopy(g->renderer, g->tileGrassTop.tex, NULL, &dst);
                }
            }
            // dirt tiles filling downwards within the rect
            int tw = g->tileGround.w; int th = g->tileGround.h; if (tw<=0) tw=32; if (th<=0) th=32;
            for (int y = r.y; y < r.y + r.h; y += th) {
                for (int x = r.x; x < r.x + r.w; x += tw) {
                    SDL_Rect dst = { x, y, tw, th };
                    if (dst.x + dst.w > r.x + r.w) dst.w = (r.x + r.w) - dst.x;
                    if (dst.y + dst.h > r.y + r.h) dst.h = (r.y + r.h) - dst.y;
                    SDL_RenderCopy(g->renderer, g->tileGround.tex, NULL, &dst);
                }
            }
        } else if (g->tilePlatform.tex) {
            int tw = g->tilePlatform.w; int th = g->tilePlatform.h; if (tw<=0) tw=32; if (th<=0) th=18;
            SDL_Rect top = { r.x, r.y, r.w, th };
            for (int x = top.x; x < top.x + top.w; x += tw) {
                SDL_Rect dst = { x, top.y, tw, th };
                if (dst.x + dst.w > top.x + top.w) dst.w = (top.x + top.w) - dst.x;
                SDL_RenderCopy(g->renderer, g->tilePlatform.tex, NULL, &dst);
            }
        } else {
            // Fallback: solid rects
            SDL_SetRenderDrawColor(g->renderer, 50, 50, 60, 255);
            SDL_RenderFillRect(g->renderer, &r);
        }
        if (!pl->active) {
            // Dim overlay to indicate inactive
            SDL_SetRenderDrawColor(g->renderer, 0,0,0,120);
            SDL_RenderFillRect(g->renderer, &r);
        }
    }
}

static void draw_finn(Game* g) {
    SDL_Rect src;
    bool movingHoriz = fabsf(g->player.vx) > 1.0f;
    bool airborne = !g->player.onGround;
    if (airborne) {
        src = g->finnJump;
    } else if (movingHoriz) {
        int frames = 6;
        float fps = 12.0f;
        int f = (int)(g->animTime * fps) % frames;
        src = g->finnRun[f];
    } else {
        int frames = 2;
        float fps = 2.0f;
        int f = (int)(g->animTime * fps) % frames;
        src = g->finnIdle[f];
    }

    SDL_Rect dst = { (int)roundf(g->player.x - g->camera.x), (int)roundf(g->player.y), g->player.w * 2, g->player.h * 2 };
    SDL_RendererFlip flip = (g->player.facing < 0) ? SDL_FLIP_HORIZONTAL : 0;
    if (g->invincibleTimer <= 0.0f || ((int)(g->animTime*20) % 2 == 0)) {
        SDL_RenderCopyEx(g->renderer, g->finnSheet.tex, &src, &dst, 0.0, NULL, flip);
    }
}

static void draw_springs(Game* g) {
    SDL_SetRenderDrawColor(g->renderer, 200, 80, 200, 255);
    for (int i=0;i<g->springCount;i++) if (g->springs[i].active) {
        SDL_Rect r = g->springs[i].rect; r.x -= (int)g->camera.x;
        SDL_RenderFillRect(g->renderer, &r);
    }
}

static void draw_coins(Game* g) {
    SDL_SetRenderDrawColor(g->renderer, 240, 210, 0, 255);
    for (int i=0; i<g->coinCount; ++i) if (g->coins[i].active) {
        SDL_Rect r = g->coins[i].rect;
        r.x -= (int)g->camera.x;
        SDL_RenderFillRect(g->renderer, &r);
    }
}

static void draw_enemies(Game* g) {
    SDL_SetRenderDrawColor(g->renderer, 200, 50, 50, 255);
    for (int i=0; i<g->enemyCount; ++i) if (g->enemies[i].alive) {
        SDL_Rect r = g->enemies[i].rect;
        r.x -= (int)g->camera.x;
        SDL_RenderFillRect(g->renderer, &r);
    }
}

static void draw_goal(Game* g) {
    SDL_Rect r = g->goal; r.x -= (int)g->camera.x;
    if (g->gemTex.tex) {
        SDL_RenderCopy(g->renderer, g->gemTex.tex, NULL, &r);
    } else {
        SDL_SetRenderDrawColor(g->renderer, 80, 200, 120, 255);
        SDL_RenderFillRect(g->renderer, &r);
    }
}

static void draw_background(Game* g) {
    SDL_SetRenderDrawColor(g->renderer, 160, 210, 255, 255);
    SDL_Rect sky = {0,0,WINDOW_WIDTH, WINDOW_HEIGHT};
    SDL_RenderFillRect(g->renderer, &sky);

    tile_layer(g, &g->bgClouds, 0.15f, 40);
    tile_layer(g, &g->bgHills,  0.35f, WINDOW_HEIGHT - 160);
    tile_layer(g, &g->bgSkyline,0.55f, WINDOW_HEIGHT - 180);
    tile_layer(g, &g->bgGrass,  0.90f, WINDOW_HEIGHT - 64 - 16);
}

static void draw_trees(Game* g) {
    // Stylized trees: trunk + textured canopy
    for (int i=0;i<g->treeCount;i++) {
        int x = g->trees[i].x - (int)g->camera.x;
        int y = g->trees[i].y;
        int h = g->trees[i].h;
        int v = g->trees[i].variant;
        // Trunk
        SDL_SetRenderDrawColor(g->renderer, 100, 70, 40, 255);
        SDL_Rect trunk = { x-4, y, 8, h };
        SDL_RenderFillRect(g->renderer, &trunk);
        // Canopy using leaf texture if available
        if (g->treeLeafTex.tex) {
            int lw = 36, lh = 36;
            SDL_Rect leaf1 = { x-18, y-20, lw, lh };
            SDL_Rect leaf2 = { x-24, y-34, lw, lh };
            SDL_Rect leaf3 = { x-10, y-44, lw, lh };
            SDL_RenderCopy(g->renderer, g->treeLeafTex.tex, NULL, &leaf1);
            SDL_RenderCopy(g->renderer, g->treeLeafTex.tex, NULL, &leaf2);
            SDL_RenderCopy(g->renderer, g->treeLeafTex.tex, NULL, &leaf3);
        } else {
            SDL_SetRenderDrawColor(g->renderer, (Uint8)(60+v*20), (Uint8)(160+v*10), 80, 255);
            SDL_Rect leaf1 = { x-18, y-14, 36, 18 };
            SDL_Rect leaf2 = { x-14, y-26, 28, 16 };
            SDL_Rect leaf3 = { x-10, y-36, 20, 12 };
            SDL_RenderFillRect(g->renderer, &leaf1);
            SDL_RenderFillRect(g->renderer, &leaf2);
            SDL_RenderFillRect(g->renderer, &leaf3);
        }
    }
}

void render_frame(Game* g) {
    SDL_SetRenderDrawColor(g->renderer, 135, 206, 235, 255);
    SDL_RenderClear(g->renderer);
    draw_background(g);
    // Decorations behind geometry
    draw_trees(g);

    draw_platforms(g);
    draw_goal(g);
    draw_springs(g);
    draw_coins(g);
    draw_enemies(g);
    // Spikes (textured tiling)
    if (g->spikeTex.tex) {
        for (int i=0;i<g->spikeCount;i++) if (g->spikes[i].active) {
            SDL_Rect r=g->spikes[i].rect; r.x-=(int)g->camera.x;
            int tw = g->spikeTex.w>0?g->spikeTex.w:16; int th = g->spikeTex.h>0?g->spikeTex.h:16;
            for (int x=r.x; x<r.x+r.w; x+=tw) {
                SDL_Rect d={x, r.y, tw, r.h}; if (d.x+d.w>r.x+r.w) d.w=(r.x+r.w)-d.x; SDL_RenderCopy(g->renderer, g->spikeTex.tex, NULL, &d);
            }
        }
    } else {
        SDL_SetRenderDrawColor(g->renderer, 120, 120, 120, 255);
        for (int i=0;i<g->spikeCount;i++) if (g->spikes[i].active) { SDL_Rect r=g->spikes[i].rect; r.x-=(int)g->camera.x; SDL_RenderFillRect(g->renderer,&r);}    
    }
    // Gems
    if (g->gemTex.tex) {
        for (int i=0;i<g->gemCount;i++) if (g->gems[i].active) { SDL_Rect r=g->gems[i].rect; r.x-=(int)g->camera.x; SDL_RenderCopy(g->renderer, g->gemTex.tex, NULL, &r);}    
    } else {
        SDL_SetRenderDrawColor(g->renderer, 80, 200, 255, 255);
        for (int i=0;i<g->gemCount;i++) if (g->gems[i].active) { SDL_Rect r=g->gems[i].rect; r.x-=(int)g->camera.x; SDL_RenderFillRect(g->renderer,&r);}    
    }
    // Health pickups
    SDL_SetRenderDrawColor(g->renderer, 220, 60, 90, 255);
    for (int i=0;i<g->healthCount;i++) if (g->healths[i].active) { SDL_Rect r=g->healths[i].rect; r.x-=(int)g->camera.x; SDL_RenderFillRect(g->renderer,&r);}    
    // Switches
    for (int i=0;i<g->switchCount;i++) {
        SDL_Rect r=g->switches[i].rect; r.x-=(int)g->camera.x;
        Texture* t = g->switches[i].on ? &g->switchOnTex : &g->switchOffTex;
        if (t->tex) SDL_RenderCopy(g->renderer, t->tex, NULL, &r); else { SDL_SetRenderDrawColor(g->renderer, 60,160,240,255); SDL_RenderFillRect(g->renderer,&r);}    
    }
    // Saws (rotating)
    for (int i=0;i<g->sawCount;i++) { SDL_Rect r=g->saws[i].rect; r.x-=(int)g->camera.x; if (g->sawTex.tex) {
            SDL_Point c = { r.w/2, r.h/2 }; SDL_RenderCopyEx(g->renderer, g->sawTex.tex, NULL, &r, g->saws[i].angle, &c, SDL_FLIP_NONE);
        } else { SDL_SetRenderDrawColor(g->renderer, 80,80,80,255); SDL_RenderFillRect(g->renderer,&r);} }
    // Checkpoints
    SDL_SetRenderDrawColor(g->renderer, 120, 200, 80, 255);
    for (int i=0;i<g->checkpointCount;i++){ SDL_Rect r=g->checkpoints[i].rect; r.x-=(int)g->camera.x; SDL_RenderFillRect(g->renderer,&r);}    
    draw_finn(g);

    // HUD: icons + shadowed text
    if (g->font) {
        // Hearts
        int hx = 12, hy = 12; int spacing = 20;
        for (int i=0; i<g->health; ++i) {
            SDL_Rect d = { hx + i*spacing, hy, 16, 14 };
            SDL_RenderCopy(g->renderer, g->uiHeart.tex, NULL, &d);
        }
        // Coin icon and score
        int cx = WINDOW_WIDTH - 160; int cy = 12;
        if (g->uiCoin.tex) {
            SDL_Rect d = { cx, cy+2, 16, 16 }; SDL_RenderCopy(g->renderer, g->uiCoin.tex, NULL, &d);
        }
        char buf[64]; snprintf(buf, sizeof(buf), "%d", g->score);
        SDL_Color fg = {20,20,20,255};
        SDL_Surface* ts = TTF_RenderText_Blended(g->font, buf, fg);
        if (ts) {
            SDL_Texture* tt = SDL_CreateTextureFromSurface(g->renderer, ts);
            SDL_Rect td = { cx+22, cy, ts->w, ts->h };
            SDL_Rect shadow = td; shadow.x += 2; shadow.y += 2;
            SDL_SetTextureColorMod(tt, 0,0,0); SDL_SetTextureAlphaMod(tt, 90);
            SDL_RenderCopy(g->renderer, tt, NULL, &shadow);
            SDL_SetTextureColorMod(tt, 255,255,255); SDL_SetTextureAlphaMod(tt, 255);
            SDL_RenderCopy(g->renderer, tt, NULL, &td);
            SDL_DestroyTexture(tt);
            SDL_FreeSurface(ts);
        }
    }

    // Pause overlay
    if (g->paused && g->font) {
        SDL_SetRenderDrawBlendMode(g->renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(g->renderer, 0, 0, 0, 120);
        SDL_Rect o = {0,0,WINDOW_WIDTH,WINDOW_HEIGHT}; SDL_RenderFillRect(g->renderer, &o);
        const char* text = "Paused";
        SDL_Color fg = {240,240,240,255};
        SDL_Surface* ts = TTF_RenderText_Blended(g->font, text, fg);
        if (ts) {
            SDL_Texture* tt = SDL_CreateTextureFromSurface(g->renderer, ts);
            SDL_Rect td = { (WINDOW_WIDTH-ts->w)/2, (WINDOW_HEIGHT-ts->h)/2, ts->w, ts->h };
            SDL_RenderCopy(g->renderer, tt, NULL, &td);
            SDL_DestroyTexture(tt);
            SDL_FreeSurface(ts);
        }
    }

    // Title screen
    if (g->title && g->font) {
        SDL_SetRenderDrawBlendMode(g->renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(g->renderer, 0, 0, 0, 80);
        SDL_Rect o = {0,0,WINDOW_WIDTH,WINDOW_HEIGHT}; SDL_RenderFillRect(g->renderer, &o);
        const char* title = "Finn the Cat";
        const char* subtitle = "A cozy platformer";
        const char* prompt = "Press Space to Start";
        SDL_Color fg = {245,245,245,255};
        SDL_Surface* t1 = TTF_RenderText_Blended(g->font, title, fg);
        SDL_Surface* t2 = TTF_RenderText_Blended(g->font, subtitle, fg);
        SDL_Surface* t3 = TTF_RenderText_Blended(g->font, prompt, fg);
        if (t1 && t2 && t3) {
            SDL_Texture* x1 = SDL_CreateTextureFromSurface(g->renderer, t1);
            SDL_Texture* x2 = SDL_CreateTextureFromSurface(g->renderer, t2);
            SDL_Texture* x3 = SDL_CreateTextureFromSurface(g->renderer, t3);
            int cy = WINDOW_HEIGHT/2 - 50;
            SDL_Rect r1 = { (WINDOW_WIDTH - t1->w)/2, cy, t1->w, t1->h };
            SDL_Rect r2 = { (WINDOW_WIDTH - t2->w)/2, cy + 28, t2->w, t2->h };
            SDL_Rect r3 = { (WINDOW_WIDTH - t3->w)/2, cy + 80, t3->w, t3->h };
            SDL_RenderCopy(g->renderer, x1, NULL, &r1);
            SDL_RenderCopy(g->renderer, x2, NULL, &r2);
            SDL_RenderCopy(g->renderer, x3, NULL, &r3);
            SDL_DestroyTexture(x1); SDL_DestroyTexture(x2); SDL_DestroyTexture(x3);
        }
        if (t1) SDL_FreeSurface(t1); if (t2) SDL_FreeSurface(t2); if (t3) SDL_FreeSurface(t3);
    }

    // Fade overlay
    if (g->fade > 0.0f) {
        SDL_SetRenderDrawBlendMode(g->renderer, SDL_BLENDMODE_BLEND);
        Uint8 a = (Uint8)(fminf(fmaxf(g->fade, 0.0f), 1.0f) * 255);
        SDL_SetRenderDrawColor(g->renderer, 0, 0, 0, a);
        SDL_Rect o = {0,0,WINDOW_WIDTH,WINDOW_HEIGHT}; SDL_RenderFillRect(g->renderer, &o);
    }

    // Vignette overlay for polish
    if (g->vignetteTex.tex) {
        SDL_SetRenderDrawBlendMode(g->renderer, SDL_BLENDMODE_BLEND);
        SDL_Rect d = {0,0,WINDOW_WIDTH,WINDOW_HEIGHT};
        SDL_RenderCopy(g->renderer, g->vignetteTex.tex, NULL, &d);
    }

    // Particles
    SDL_SetRenderDrawBlendMode(g->renderer, SDL_BLENDMODE_BLEND);
    for (int i=0;i<g->particleCount;i++) if (g->particles[i].active) {
        float t = g->particles[i].life / g->particles[i].maxLife;
        Uint8 a = (Uint8)((1.0f - t) * g->particles[i].a);
        SDL_SetRenderDrawColor(g->renderer, g->particles[i].r, g->particles[i].g, g->particles[i].b, a);
        SDL_Rect r = { (int)(g->particles[i].x - g->camera.x), (int)g->particles[i].y, (int)g->particles[i].size, (int)g->particles[i].size };
        SDL_RenderFillRect(g->renderer, &r);
    }

    SDL_RenderPresent(g->renderer);
}
