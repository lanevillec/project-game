#include "game.h"
#include <stdio.h>
#include <math.h>

static bool load_texture(Game* g, const char* path, Texture* out) {
    SDL_Surface* surf = IMG_Load(path);
    if (!surf) {
        fprintf(stderr, "IMG_Load failed: %s\n", IMG_GetError());
        return false;
    }
    out->w = surf->w;
    out->h = surf->h;
    out->tex = SDL_CreateTextureFromSurface(g->renderer, surf);
    SDL_FreeSurface(surf);
    if (!out->tex) {
        fprintf(stderr, "CreateTextureFromSurface failed: %s\n", SDL_GetError());
        return false;
    }
    return true;
}


static SDL_Texture* make_tiled_pattern(SDL_Renderer* r, int w, int h, SDL_Color base, SDL_Color accent, int shape) {
    SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_RGBA32);
    if (!s) return NULL;
    Uint32 cbase = SDL_MapRGBA(s->format, base.r, base.g, base.b, base.a);
    Uint32 caccent = SDL_MapRGBA(s->format, accent.r, accent.g, accent.b, accent.a);
    SDL_FillRect(s, NULL, cbase);
    if (shape == 0) {
        SDL_Rect r1 = {20,10,60,30}, r2={-30,20,80,35}, r3={60,30,50,25};
        SDL_FillRect(s,&r1,caccent); SDL_FillRect(s,&r2,caccent); SDL_FillRect(s,&r3,caccent);
    } else if (shape == 1) {
        SDL_Rect h1={0,h-40,w/2,35}, h2={w/2-40,h-35,w/2+40,30};
        SDL_FillRect(s,&h1,caccent); SDL_FillRect(s,&h2,caccent);
    } else if (shape == 2) {
        for (int x=10;x<w;x+=60) { SDL_Rect b={x,h-70,40,60}; SDL_FillRect(s,&b,caccent);}    
    } else if (shape == 3) {
        for (int x=0;x<w;x+=8) { SDL_Rect g={x,h-8,4,8}; SDL_FillRect(s,&g,caccent);}    
    }
    SDL_Texture* tex = SDL_CreateTextureFromSurface(r, s);
    SDL_FreeSurface(s);
    return tex;
}

static SDL_Texture* make_circle(SDL_Renderer* r, int size, SDL_Color fill, SDL_Color stroke) {
    SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, size, size, 32, SDL_PIXELFORMAT_RGBA32);
    if (!s) return NULL;
    Uint32 a = SDL_MapRGBA(s->format, 0,0,0,0);
    SDL_FillRect(s, NULL, a);
    int cx=size/2, cy=size/2; int rad=size/2-1;
    for (int y=0;y<size;y++) for (int x=0;x<size;x++) {
        int dx=x-cx, dy=y-cy; int d = dx*dx+dy*dy;
        if (d <= rad*rad) {
            Uint8 rr=fill.r,gg=fill.g,bb=fill.b,aa=fill.a;
            if (d > (rad-3)*(rad-3)) { rr=stroke.r; gg=stroke.g; bb=stroke.b; aa=stroke.a; }
            Uint32* p=(Uint32*)((Uint8*)s->pixels + y*s->pitch)+x; *p=SDL_MapRGBA(s->format, rr,gg,bb,aa);
        }
    }
    SDL_Texture* t = SDL_CreateTextureFromSurface(r, s); SDL_FreeSurface(s); return t;
}

static SDL_Texture* make_spike(SDL_Renderer* r, int w, int h, SDL_Color col) {
    SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_RGBA32);
    if (!s) return NULL;
    Uint32 a = SDL_MapRGBA(s->format,0,0,0,0); SDL_FillRect(s,NULL,a);
    // simple triangle
    for (int y=0;y<h;y++) {
        int left = (w/2) - (y*w)/h/2; int right = (w/2) + (y*w)/h/2;
        for (int x=left; x<right; x++) {
            if (x>=0 && x<w) {
                Uint32* p=(Uint32*)((Uint8*)s->pixels + y*s->pitch)+x;
                *p = SDL_MapRGBA(s->format, col.r, col.g, col.b, col.a);
            }
        }
    }
    SDL_Texture* t = SDL_CreateTextureFromSurface(r, s); SDL_FreeSurface(s); return t;
}

static SDL_Texture* make_platform(SDL_Renderer* r, int w, int h, SDL_Color top, SDL_Color side) {
    SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_RGBA32);
    if (!s) return NULL;
    Uint32 a = SDL_MapRGBA(s->format,0,0,0,0); SDL_FillRect(s,NULL,a);
    Uint32 ct = SDL_MapRGBA(s->format, top.r,top.g,top.b,top.a);
    Uint32 cs = SDL_MapRGBA(s->format, side.r,side.g,side.b,side.a);
    SDL_Rect trect={0,0,w,h-4}; SDL_FillRect(s,&trect,ct);
    SDL_Rect brect={0,h-4,w,4}; SDL_FillRect(s,&brect,cs);
    SDL_Texture* tex = SDL_CreateTextureFromSurface(r, s); SDL_FreeSurface(s); return tex;
}

static bool make_placeholder_finn(Game* g, Texture* out) {
    const int w = 32, h = 32, frames = 9;
    SDL_Surface* surf = SDL_CreateRGBSurfaceWithFormat(0, w*frames, h, 32, SDL_PIXELFORMAT_RGBA32);
    if (!surf) return false;
    Uint32 gray = SDL_MapRGBA(surf->format, 0x80,0x88,0x90,0xFF);
    Uint32 white= SDL_MapRGBA(surf->format, 0xFF,0xFF,0xFF,0xFF);
    Uint32 pink = SDL_MapRGBA(surf->format, 0xFF,0xC0,0xCB,0xFF);
    Uint32 black= SDL_MapRGBA(surf->format, 0x00,0x00,0x00,0xFF);

    for (int f=0; f<frames; ++f) {
        SDL_Rect frame = { f*w, 0, w, h };
        SDL_FillRect(surf, &frame, SDL_MapRGBA(surf->format, 0,0,0,0));
        SDL_Rect head = { f*w + 6, 6, 20, 18 };
        SDL_FillRect(surf, &head, gray);
        SDL_Rect chest = { f*w + 12, 18, 8, 6 };
        SDL_FillRect(surf, &chest, white);
        SDL_Rect le = { f*w + 8, 4, 4, 4 };
        SDL_Rect re = { f*w + 20, 4, 4, 4 };
        SDL_FillRect(surf, &le, pink);
        SDL_FillRect(surf, &re, pink);
        SDL_Rect e1 = { f*w + 10, 12, 4, 4 };
        SDL_Rect e2 = { f*w + 18, 12, 4, 4 };
        SDL_FillRect(surf, &e1, black);
        SDL_FillRect(surf, &e2, black);
        SDL_Rect m = { f*w + 14, 20, 4, 2 };
        SDL_FillRect(surf, &m, black);
        if (f>=2 && f<8) {
            int dx = (f%2)?1:-1;
            e1.x += dx; e2.x += dx; m.x += dx;
            SDL_FillRect(surf, &e1, black);
            SDL_FillRect(surf, &e2, black);
            SDL_FillRect(surf, &m, black);
        }
        if (f==8) {
            le.y -= 1; re.y -= 1;
            SDL_FillRect(surf, &le, pink);
            SDL_FillRect(surf, &re, pink);
        }
    }

    out->w = surf->w;
    out->h = surf->h;
    out->tex = SDL_CreateTextureFromSurface(g->renderer, surf);
    SDL_FreeSurface(surf);
    return out->tex != NULL;
}

bool assets_load_all(Game* g) {
    // Finn sheet
    if (!load_texture(g, "assets/finn.png", &g->finnSheet)) {
        fprintf(stderr, "Failed to load assets/finn.png, generating placeholder...\n");
        if (!make_placeholder_finn(g, &g->finnSheet)) {
            fprintf(stderr, "Could not create placeholder texture.\n");
            return false;
        }
    }

    // Define clips
    int x = 0, y = 0, w = 32, h = 32;
    for (int i = 0; i < 2; ++i) { g->finnIdle[i] = (SDL_Rect){x, y, w, h}; x += w; }
    for (int i = 0; i < 6; ++i) { g->finnRun[i] = (SDL_Rect){x, y, w, h}; x += w; }
    g->finnJump = (SDL_Rect){x, y, w, h};

    g->animTime = 0.0f;
    g->animFrame = 0;

    // Background generated textures
    g->bgClouds.tex = make_tiled_pattern(g->renderer, 256, 128, (SDL_Color){0,0,0,0}, (SDL_Color){255,255,255,220}, 0);
    g->bgHills.tex = make_tiled_pattern(g->renderer, 256, 128, (SDL_Color){0,0,0,0}, (SDL_Color){110,170,110,255}, 1);
    g->bgSkyline.tex = make_tiled_pattern(g->renderer, 256, 160, (SDL_Color){0,0,0,0}, (SDL_Color){90,130,170,255}, 2);
    g->bgGrass.tex = make_tiled_pattern(g->renderer, 256, 32, (SDL_Color){0,0,0,0}, (SDL_Color){70,160,70,255}, 3);
    int tw,th; if (g->bgClouds.tex) SDL_QueryTexture(g->bgClouds.tex,NULL,NULL,&tw,&th), g->bgClouds.w=tw, g->bgClouds.h=th;
    if (g->bgHills.tex) SDL_QueryTexture(g->bgHills.tex,NULL,NULL,&tw,&th), g->bgHills.w=tw, g->bgHills.h=th;
    if (g->bgSkyline.tex) SDL_QueryTexture(g->bgSkyline.tex,NULL,NULL,&tw,&th), g->bgSkyline.w=tw, g->bgSkyline.h=th;
    if (g->bgGrass.tex) SDL_QueryTexture(g->bgGrass.tex,NULL,NULL,&tw,&th), g->bgGrass.w=tw, g->bgGrass.h=th;

    // World tiles/sprites
    g->tileGround.tex   = make_platform(g->renderer, 32, 32, (SDL_Color){110,85,60,255}, (SDL_Color){90,70,50,255});
    g->tileGrassTop.tex = make_platform(g->renderer, 32, 18, (SDL_Color){80,170,80,255}, (SDL_Color){60,140,60,255});
    g->tilePlatform.tex = make_platform(g->renderer, 32, 18, (SDL_Color){130,130,145,255}, (SDL_Color){100,100,120,255});
    g->spikeTex.tex     = make_spike(g->renderer, 16, 16, (SDL_Color){210,210,210,255});
    g->sawTex.tex       = make_circle(g->renderer, 32, (SDL_Color){180,180,190,255}, (SDL_Color){90,90,100,255});
    // switches
    g->switchOffTex.tex = make_platform(g->renderer, 16, 16, (SDL_Color){70,90,120,255}, (SDL_Color){50,70,100,255});
    g->switchOnTex.tex  = make_platform(g->renderer, 16, 16, (SDL_Color){60,160,240,255}, (SDL_Color){40,120,200,255});
    // gem and tree
    g->gemTex.tex       = make_platform(g->renderer, 18, 18, (SDL_Color){80,200,255,255}, (SDL_Color){60,150,220,255});
    g->treeLeafTex.tex  = make_platform(g->renderer, 36, 36, (SDL_Color){70,160,70,255}, (SDL_Color){60,130,60,255});
    // vignette: reuse a big circle to darken edges when overlayed
    g->vignetteTex.tex  = make_circle(g->renderer, 512, (SDL_Color){0,0,0,90}, (SDL_Color){0,0,0,150});

    // Query sizes
    if (g->tileGround.tex) SDL_QueryTexture(g->tileGround.tex,NULL,NULL,&tw,&th), g->tileGround.w=tw,g->tileGround.h=th;
    if (g->tileGrassTop.tex) SDL_QueryTexture(g->tileGrassTop.tex,NULL,NULL,&tw,&th), g->tileGrassTop.w=tw,g->tileGrassTop.h=th;
    if (g->tilePlatform.tex) SDL_QueryTexture(g->tilePlatform.tex,NULL,NULL,&tw,&th), g->tilePlatform.w=tw,g->tilePlatform.h=th;
    if (g->spikeTex.tex) SDL_QueryTexture(g->spikeTex.tex,NULL,NULL,&tw,&th), g->spikeTex.w=tw,g->spikeTex.h=th;
    if (g->sawTex.tex) SDL_QueryTexture(g->sawTex.tex,NULL,NULL,&tw,&th), g->sawTex.w=tw,g->sawTex.h=th;
    if (g->switchOffTex.tex) SDL_QueryTexture(g->switchOffTex.tex,NULL,NULL,&tw,&th), g->switchOffTex.w=tw,g->switchOffTex.h=th;
    if (g->switchOnTex.tex) SDL_QueryTexture(g->switchOnTex.tex,NULL,NULL,&tw,&th), g->switchOnTex.w=tw,g->switchOnTex.h=th;
    if (g->gemTex.tex) SDL_QueryTexture(g->gemTex.tex,NULL,NULL,&tw,&th), g->gemTex.w=tw,g->gemTex.h=th;
    if (g->treeLeafTex.tex) SDL_QueryTexture(g->treeLeafTex.tex,NULL,NULL,&tw,&th), g->treeLeafTex.w=tw,g->treeLeafTex.h=th;
    if (g->vignetteTex.tex) SDL_QueryTexture(g->vignetteTex.tex,NULL,NULL,&tw,&th), g->vignetteTex.w=tw,g->vignetteTex.h=th;

    // Font (optional)
    g->font = TTF_OpenFont("/System/Library/Fonts/Supplemental/Arial Unicode.ttf", 14);
    if (!g->font) {
        fprintf(stderr, "TTF_OpenFont warning: %s\n", TTF_GetError());
    }

    // UI icons (generate simple shapes)
    // Heart 16x14
    {
        SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, 16, 14, 32, SDL_PIXELFORMAT_RGBA32);
        if (s) {
            Uint32 r = SDL_MapRGBA(s->format, 220, 50, 70, 255);
            Uint32 a = SDL_MapRGBA(s->format, 0, 0, 0, 0);
            SDL_FillRect(s, NULL, a);
            // crude heart pixels
            for (int y=0;y<14;y++){
                for (int x=0;x<16;x++){
                    bool dot = (y<4 && ((x>1&&x<7)||(x>8&&x<14))) ||
                               (y>=4 && y<8 && (x>0&&x<15)) ||
                               (y>=8 && y<12 && (x>2&&x<13)) ||
                               (y==12 && (x>4&&x<11));
                    if (dot) {
                        Uint32* p=(Uint32*)((Uint8*)s->pixels + y*s->pitch)+x; *p=r;
                    }
                }
            }
            g->uiHeart.tex = SDL_CreateTextureFromSurface(g->renderer, s);
            g->uiHeart.w = 16; g->uiHeart.h = 14; SDL_FreeSurface(s);
        }
    }
    // Coin 12x12
    {
        SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, 12, 12, 32, SDL_PIXELFORMAT_RGBA32);
        if (s) {
            Uint32 y = SDL_MapRGBA(s->format, 240,200,0,255);
            Uint32 a = SDL_MapRGBA(s->format, 0,0,0,0);
            SDL_FillRect(s, NULL, a);
            for (int iy=2; iy<10; ++iy) for (int ix=2; ix<10; ++ix) {
                if ((ix-6)*(ix-6) + (iy-6)*(iy-6) <= 16) {
                    Uint32* p=(Uint32*)((Uint8*)s->pixels + iy*s->pitch)+ix; *p=y;
                }
            }
            g->uiCoin.tex = SDL_CreateTextureFromSurface(g->renderer, s);
            g->uiCoin.w = 12; g->uiCoin.h = 12; SDL_FreeSurface(s);
        }
    }

    return true;
}

void assets_unload_all(Game* g) {
    // Textures
    if (g->finnSheet.tex) SDL_DestroyTexture(g->finnSheet.tex), g->finnSheet.tex = NULL;
    if (g->bgClouds.tex) SDL_DestroyTexture(g->bgClouds.tex), g->bgClouds.tex = NULL;
    if (g->bgHills.tex) SDL_DestroyTexture(g->bgHills.tex), g->bgHills.tex = NULL;
    if (g->bgSkyline.tex) SDL_DestroyTexture(g->bgSkyline.tex), g->bgSkyline.tex = NULL;
    if (g->bgGrass.tex) SDL_DestroyTexture(g->bgGrass.tex), g->bgGrass.tex = NULL;

    if (g->uiHeart.tex) SDL_DestroyTexture(g->uiHeart.tex), g->uiHeart.tex = NULL;
    if (g->uiCoin.tex) SDL_DestroyTexture(g->uiCoin.tex), g->uiCoin.tex = NULL;

    // Generated world textures
    if (g->tileGround.tex) SDL_DestroyTexture(g->tileGround.tex), g->tileGround.tex=NULL;
    if (g->tileGrassTop.tex) SDL_DestroyTexture(g->tileGrassTop.tex), g->tileGrassTop.tex=NULL;
    if (g->tilePlatform.tex) SDL_DestroyTexture(g->tilePlatform.tex), g->tilePlatform.tex=NULL;
    if (g->spikeTex.tex) SDL_DestroyTexture(g->spikeTex.tex), g->spikeTex.tex=NULL;
    if (g->sawTex.tex) SDL_DestroyTexture(g->sawTex.tex), g->sawTex.tex=NULL;
    if (g->switchOffTex.tex) SDL_DestroyTexture(g->switchOffTex.tex), g->switchOffTex.tex=NULL;
    if (g->switchOnTex.tex) SDL_DestroyTexture(g->switchOnTex.tex), g->switchOnTex.tex=NULL;
    if (g->gemTex.tex) SDL_DestroyTexture(g->gemTex.tex), g->gemTex.tex=NULL;
    if (g->treeLeafTex.tex) SDL_DestroyTexture(g->treeLeafTex.tex), g->treeLeafTex.tex=NULL;
    if (g->vignetteTex.tex) SDL_DestroyTexture(g->vignetteTex.tex), g->vignetteTex.tex=NULL;

    if (g->font) TTF_CloseFont(g->font), g->font = NULL;
}
