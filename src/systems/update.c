#include "game.h"
#include <math.h>
#include <stdbool.h>

// physics API
void physics_integrate_and_collide(Game* g, float dt);

static bool aabb_intersect(SDL_Rect a, SDL_Rect b) {
    return a.x < b.x + b.w && a.x + a.w > b.x && a.y < b.y + b.h && a.y + a.h > b.y;
}

void systems_update(Game* g, float dt) {
    // Title screen interaction: any movement/jump unpauses to start
    if (g->title) {
        const Uint8* ks = SDL_GetKeyboardState(NULL);
        if (ks[SDL_SCANCODE_SPACE] || ks[SDL_SCANCODE_K] || ks[SDL_SCANCODE_LEFT] || ks[SDL_SCANCODE_RIGHT] || ks[SDL_SCANCODE_A] || ks[SDL_SCANCODE_D]) {
            g->title = false;
            g->fadeDir = 1; // brief fade-out then back in
            g->fade = 0.0f;
        }
    }

    // Fade animation
    if (g->fadeDir != 0) {
        g->fade += g->fadeDir * dt * 1.5f;
        if (g->fade <= 0.0f) { g->fade = 0.0f; g->fadeDir = 0; }
        if (g->fade >= 1.0f) { g->fade = 1.0f; g->fadeDir = -1; }
    }

    if (!g->dead && !g->win && !g->paused && !g->title) {
        physics_integrate_and_collide(g, dt);

        // Coins
        SDL_Rect pr = { (int)g->player.x, (int)g->player.y, g->player.w, g->player.h };
        for (int i=0; i<g->coinCount; ++i) if (g->coins[i].active) {
            SDL_Rect cr = g->coins[i].rect;
            cr.y += (int)(sinf((g->animTime * 2.5f) + i) * 2.0f);
            if (aabb_intersect(pr, cr)) {
                g->coins[i].active = false;
                g->score += 1;
                // spawn particles
                for (int k=0;k<16 && g->particleCount<g->particleMax;k++){
                    struct Particle* p = &g->particles[g->particleCount++];
                    *p=(struct Particle){ .x=cr.x+cr.w/2, .y=cr.y+cr.h/2, .vx=((float)(rand()%100)-50)*2, .vy=((float)(rand()%100)-80), .life=0, .maxLife=0.4f, .r=240,.g=210,.b=0,.a=255, .size=2, .active=true };
                }
            }
        }

        // Springs
        for (int i=0;i<g->springCount;i++) if (g->springs[i].active) {
            SDL_Rect sr = g->springs[i].rect;
            SDL_Rect top = { sr.x, sr.y - 4, sr.w, 6 };
            if (aabb_intersect(pr, top) && g->player.vy >= 0) {
                g->player.vy = -JUMP_VELOCITY * (0.6f + 0.2f * g->springs[i].power);
                g->player.onGround = false;
            }
        }

        // Enemies
        for (int i=0; i<g->enemyCount; ++i) if (g->enemies[i].alive) {
            Enemy* en = &g->enemies[i];
            if (en->type == ENEMY_WALKER) {
                en->rect.x += (int)(en->vx * dt);
                if (en->rect.x < 0) { en->rect.x = 0; en->vx = -en->vx; }
                if (en->rect.x + en->rect.w > WORLD_WIDTH) { en->rect.x = WORLD_WIDTH - en->rect.w; en->vx = -en->vx; }
            } else if (en->type == ENEMY_FLYER) {
                en->t += dt; float bob = sinf(en->t*2.5f) * en->range;
                en->rect.y = (int)(en->baseY + bob);
                // slow drift
                en->rect.x += (int)(cosf(en->t)*20.0f*dt);
            } else {
                // SLIME: hop periodically
                en->jumpTimer -= dt; if (en->jumpTimer <= 0) { en->vy = -300.0f; en->jumpTimer = 1.2f; }
                en->vy += GRAVITY * dt * 0.6f; en->rect.y += (int)(en->vy * dt);
            }
            SDL_Rect pr2 = { (int)g->player.x, (int)g->player.y, g->player.w, g->player.h };
            if (aabb_intersect(pr2, en->rect)) {
                if (g->player.vy > 150.0f) {
                    en->alive = false;
                    g->player.vy = -JUMP_VELOCITY * 0.6f;
                    g->camera.shakeTime = 0.12f; g->camera.shakeMag = 2.0f;
                    for (int k=0;k<20 && g->particleCount<g->particleMax;k++){
                        struct Particle* p=&g->particles[g->particleCount++];
                        *p=(struct Particle){ .x=en->rect.x+en->rect.w/2, .y=en->rect.y, .vx=((float)(rand()%200)-100), .vy=-((float)(rand()%120)), .life=0, .maxLife=0.5f, .r=220,.g=80,.b=80,.a=255, .size=2, .active=true };
                    }
                } else {
                    if (g->invincibleTimer <= 0.0f) {
                        g->health -= 1;
                        g->invincibleTimer = INVINCIBLE_TIME;
                        g->camera.shakeTime = 0.18f; g->camera.shakeMag = 3.0f;
                        for (int k=0;k<18 && g->particleCount<g->particleMax;k++){
                            struct Particle* p=&g->particles[g->particleCount++];
                            *p=(struct Particle){ .x=g->player.x+g->player.w/2, .y=g->player.y+g->player.h/2, .vx=((float)(rand()%200)-100), .vy=((float)(rand()%120)-60), .life=0, .maxLife=0.5f, .r=255,.g=255,.b=255,.a=255, .size=2, .active=true };
                        }
                        if (g->health <= 0) g->dead = true;
                    }
                }
            }
        }

        // Goal
        SDL_Rect pr3 = { (int)g->player.x, (int)g->player.y, g->player.w, g->player.h };
        if (aabb_intersect(pr3, g->goal)) {
            g->win = true;
        }

        // Camera follow with look-ahead and optional shake
        float desiredLook = (g->player.facing >= 0 ? 1.0f : -1.0f) * 120.0f;
        g->camera.lookAhead += (desiredLook - g->camera.lookAhead) * fminf(1.0f, dt * 4.0f);
        float target = g->player.x + (g->player.w * 0.5f) + g->camera.lookAhead - (WINDOW_WIDTH * 0.5f);
        if (target < 0) target = 0;
        float maxCam = (WORLD_WIDTH > WINDOW_WIDTH) ? (WORLD_WIDTH - WINDOW_WIDTH) : 0;
        if (target > maxCam) target = maxCam;
        g->camera.x += (target - g->camera.x) * fminf(1.0f, dt * 6.0f);
        if (g->camera.shakeTime > 0.0f) {
            g->camera.shakeTime = fmaxf(0.0f, g->camera.shakeTime - dt);
            g->camera.shakePhase += dt * 60.0f;
            float jitter = sinf(g->camera.shakePhase*0.9f)*0.5f + cosf(g->camera.shakePhase*1.3f)*0.5f;
            g->camera.x += jitter * g->camera.shakeMag;
        }

        // Saws (moving small circular hazards with rotation)
        for (int i=0;i<g->sawCount;i++) {
            g->saws[i].rect.x += (int)(g->saws[i].vx * dt);
            g->saws[i].angle += 360.0f * dt * (g->saws[i].vx>=0?1.0f:-1.0f);
            if (g->saws[i].angle > 360.0f) g->saws[i].angle -= 360.0f;
            if (g->saws[i].angle < 0.0f) g->saws[i].angle += 360.0f;
            if (g->saws[i].rect.x < 1600 || g->saws[i].rect.x > 2100) g->saws[i].vx = -g->saws[i].vx;
            SDL_Rect prS = { (int)g->player.x, (int)g->player.y, g->player.w, g->player.h };
            if (aabb_intersect(prS, g->saws[i].rect) && g->invincibleTimer<=0.0f) {
                g->health -= 1; g->invincibleTimer = INVINCIBLE_TIME; g->camera.shakeTime=0.15f; g->camera.shakeMag=3.0f;
                if (g->health <= 0) g->dead = true;
            }
        }

        // Spikes
        for (int i=0;i<g->spikeCount;i++) if (g->spikes[i].active) {
            SDL_Rect prS = { (int)g->player.x, (int)g->player.y, g->player.w, g->player.h };
            if (aabb_intersect(prS, g->spikes[i].rect) && g->invincibleTimer<=0.0f) {
                g->health -= 1; g->invincibleTimer = INVINCIBLE_TIME; g->camera.shakeTime=0.15f; g->camera.shakeMag=3.0f;
                if (g->health <= 0) g->dead = true;
            }
        }

        // Gems (higher value collectibles)
        for (int i=0;i<g->gemCount;i++) if (g->gems[i].active) {
            SDL_Rect prG = { (int)g->player.x, (int)g->player.y, g->player.w, g->player.h };
            if (aabb_intersect(prG, g->gems[i].rect)) {
                g->gems[i].active = false; g->score += g->gems[i].value; g->camera.shakeTime=0.08f; g->camera.shakeMag=1.5f;
                for (int k=0;k<18 && g->particleCount<g->particleMax;k++){
                    struct Particle* p=&g->particles[g->particleCount++];
                    *p=(struct Particle){ .x=g->gems[i].rect.x+g->gems[i].rect.w/2, .y=g->gems[i].rect.y+g->gems[i].rect.h/2, .vx=((float)(rand()%160)-80), .vy=((float)(rand()%100)-50), .life=0, .maxLife=0.45f, .r=80,.g=200,.b=255,.a=255, .size=2, .active=true };
                }
            }
        }

        // Health pickups
        for (int i=0;i<g->healthCount;i++) if (g->healths[i].active) {
            SDL_Rect prH = { (int)g->player.x, (int)g->player.y, g->player.w, g->player.h };
            if (aabb_intersect(prH, g->healths[i].rect)) {
                g->healths[i].active = false; if (g->health < MAX_HEALTH) g->health += 1;
            }
        }

        // Switches toggle a group of platforms and door
        if (g->switchCooldown > 0.0f) g->switchCooldown = fmaxf(0.0f, g->switchCooldown - dt);
        for (int i=0;i<g->switchCount;i++) {
            SDL_Rect prW = { (int)g->player.x, (int)g->player.y, g->player.w, g->player.h };
            if (aabb_intersect(prW, g->switches[i].rect) && g->switchCooldown <= 0.0f) {
                g->switches[i].on = !g->switches[i].on; g->switchCooldown = 0.4f;
                g->camera.shakeTime=0.10f; g->camera.shakeMag=2.0f;
                for (int k=0;k<14 && g->particleCount<g->particleMax;k++){
                    struct Particle* p=&g->particles[g->particleCount++];
                    *p=(struct Particle){ .x=g->switches[i].rect.x+9, .y=g->switches[i].rect.y+9, .vx=((float)(rand()%140)-70), .vy=((float)(rand()%100)-40), .life=0, .maxLife=0.35f, .r=60,.g=160,.b=240,.a=255, .size=2, .active=true };
                }
                // Toggle group platforms
                g->level.toggleOn = g->switches[i].on;
                for (int t=0; t<g->level.toggleCount; ++t) {
                    int idx = g->level.toggleIndices[t]; g->level.platforms[idx].active = g->level.toggleOn;
                }
                // Door opens when switch is on
                if (g->level.doorIndex >= 0) g->level.platforms[g->level.doorIndex].active = !g->switches[i].on;
            }

            // Particles simulation (always)
            for (int i=0;i<g->particleCount;i++) if (g->particles[i].active) {
                struct Particle* p=&g->particles[i];
                p->life += dt; if (p->life >= p->maxLife) { p->active=false; continue; }
                p->x += p->vx * dt * 0.02f; p->y += p->vy * dt * 0.02f;
                p->vy += 300.0f * dt; // gravity-ish
            }
        }

        // Falling platforms trigger and drop
        for (int i=0;i<g->level.fallerCount;i++) {
            struct FallingMeta* fm = &g->level.fallers[i];
            Platform* pl = &g->level.platforms[fm->index];
            SDL_Rect prTop = { (int)g->player.x, (int)g->player.y + g->player.h - 2, g->player.w, 2 };
            SDL_Rect top = { pl->rect.x, pl->rect.y-2, pl->rect.w, 6 };
            if (!fm->triggered && g->player.vy >= 0 && pl->active && aabb_intersect(prTop, top)) {
                fm->triggered = true; fm->timer = fm->triggerDelay;
            }
            if (fm->triggered && !fm->fallen) {
                fm->timer -= dt; if (fm->timer <= 0) { fm->fallSpeed += 1200.0f * dt; pl->rect.y += (int)fminf(400.0f, fm->fallSpeed*dt); if (pl->rect.y > WINDOW_HEIGHT) { fm->fallen = true; pl->active = false; } }
            }
        }

        // Checkpoints
        for (int i=0;i<g->checkpointCount;i++) if (!g->checkpoints[i].reached) {
            SDL_Rect prC = { (int)g->player.x, (int)g->player.y, g->player.w, g->player.h };
            if (aabb_intersect(prC, g->checkpoints[i].rect)) {
                g->checkpoints[i].reached = true; g->respawnX = g->player.x; g->respawnY = g->player.y;
            }
        }
    }

    // Timers
    if (g->player.onGround) g->coyoteTime = COYOTE_TIME; else g->coyoteTime = fmaxf(0.0f, g->coyoteTime - dt);
    if (g->jumpBuffer > 0.0f) g->jumpBuffer = fmaxf(0.0f, g->jumpBuffer - dt);
    if (g->invincibleTimer > 0.0f) g->invincibleTimer = fmaxf(0.0f, g->invincibleTimer - dt);

    // Buffered jump
    if (g->jumpBuffer > 0.0f && g->coyoteTime > 0.0f && !g->dead && !g->win && !g->paused && !g->title) {
        g->player.vy = -JUMP_VELOCITY;
        g->player.onGround = false;
        g->jumpBuffer = 0.0f;
        g->coyoteTime = 0.0f;
    }

    g->animTime += dt;
}
