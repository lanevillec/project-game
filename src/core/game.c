#include "game.h"
#include <stdio.h>
#include <math.h>

// Forward declarations for internal subsystems
bool assets_load_all(Game* g);
void assets_unload_all(Game* g);
void level_make(Level* lvl);
static void level_make_procedural(Level* lvl, int levelIndex);
void input_handle(Game* g, float dt);
void systems_update(Game* g, float dt);
void render_frame(Game* g);

static void seed_rng() { srand((unsigned int)SDL_GetTicks()); }

static int irand(int a, int b) { return a + rand() % (b - a + 1); }
static float frand(float a, float b) { return a + (float)rand() / (float)RAND_MAX * (b - a); }

bool game_init(Game* g) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return false;
    }
    if (IMG_Init(IMG_INIT_PNG) == 0) {
        fprintf(stderr, "IMG_Init failed: %s\n", IMG_GetError());
        return false;
    }
    if (TTF_Init() != 0) {
        fprintf(stderr, "TTF_Init failed: %s\n", TTF_GetError());
        return false;
    }

    g->window = SDL_CreateWindow(
        "Finn the Cat - Platformer",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        WINDOW_WIDTH, WINDOW_HEIGHT,
        SDL_WINDOW_SHOWN
    );
    if (!g->window) {
        fprintf(stderr, "CreateWindow failed: %s\n", SDL_GetError());
        return false;
    }

    g->renderer = SDL_CreateRenderer(g->window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!g->renderer) {
        fprintf(stderr, "CreateRenderer failed: %s\n", SDL_GetError());
        return false;
    }

    // Build level (procedural by default)
    g->levelIndex = 1;
    seed_rng();
    level_make_procedural(&g->level, g->levelIndex);

    // Initialize gameplay state containers
    static Coin coins[20];
    static Enemy enemies[8];
    static Spring springs[8];
    static Spike spikes[16];
    static Gem gems[16];
    static HealthPickup healths[8];
    static Switch switches[4];
    static Saw saws[8];
    static Checkpoint checkpoints[4];
    static Tree trees[64];
    g->coins = coins;
    g->enemies = enemies;
    g->springs = springs;
    g->spikes = spikes; g->spikeCount = 0;
    g->gems = gems; g->gemCount = 0;
    g->healths = healths; g->healthCount = 0;
    g->switches = switches; g->switchCount = 0;
    g->saws = saws; g->sawCount = 0;
    g->checkpoints = checkpoints; g->checkpointCount = 0;
    g->hasKey = false; g->switchCooldown = 0.0f;
    g->respawnX = 40; g->respawnY = WINDOW_HEIGHT - 64 - 32;
    g->trees = trees; g->treeCount = 0;

    // Particles
    static struct Particle particles[256];
    g->particles = particles; g->particleMax = 256; g->particleCount = 0;

    // Load assets (textures, font, background)
    if (!assets_load_all(g)) return false;

    // Player
    g->player = (Player){ .x = 40, .y = WINDOW_HEIGHT - 64 - 32, .vx = 0, .vy = 0, .w = 32, .h = 32, .onGround = true, .facing = 1 };

    // Camera and world state
    g->camera.x = 0.0f;
    g->camera.lookAhead = 0.0f;
    g->camera.shakeTime = 0.0f;
    g->camera.shakeMag = 0.0f;
    g->camera.shakePhase = 0.0f;

    // Populate procedural entities for level 1
    game_restart_level(g);

    // State
    g->score = 0;
    g->win = false;
    g->dead = false;
    g->paused = false;
    g->title = true;
    g->fade = 1.0f;   // start black
    g->fadeDir = -1;  // fade-in
    g->health = MAX_HEALTH;
    g->coyoteTime = 0.0f;
    g->jumpBuffer = 0.0f;
    g->invincibleTimer = 0.0f;

    g->running = true;
    return true;
}

// Procedural generator: produces terrain segments, floating/moving platforms,
// hazards and collectibles based on levelIndex (difficulty).
static void level_make_procedural(Level* lvl, int levelIndex) {
    static Platform platforms[96];
    static struct MovingPlatform movers[8];
    static struct FallingMeta fallers[8];
    lvl->platforms = platforms; lvl->platformCount = 0;
    lvl->movers = movers; lvl->moverCount = 0;
    lvl->fallers = fallers; lvl->fallerCount = 0;
    lvl->toggleCount = 0; lvl->toggleOn = false; lvl->doorIndex = -1;

    int segments = 30;
    lvl->segCount = segments;
    int base = WINDOW_HEIGHT - 64;
    // Difficulty influences amplitude, pits, and noise
    float amp = 10.0f + fminf(30.0f, levelIndex * 3.5f);
    float noise = 8.0f + fminf(20.0f, levelIndex * 2.0f);
    int pitStart = 8 + (levelIndex % 5);
    int pitWidth = 1 + (levelIndex % 3);

    for (int i=0;i<segments;i++) {
        int hill = (int)(sinf(i*0.55f) * amp);
        int jitter = irand(-(int)noise, (int)noise);
        int cliff = (i>=pitStart && i<pitStart+pitWidth) ? 90 + 10*(levelIndex%4) : 0;
        lvl->groundY[i] = base - hill + jitter + cliff;
    }

    // Ground segments
    for (int i=0;i<segments;i++) {
        int x = i*100; int gy = lvl->groundY[i];
        platforms[lvl->platformCount++] = (Platform){ .rect={x, gy, 100, WINDOW_HEIGHT-gy}, .active=true };
    }

    // A few floating platforms and moving ones ramping with difficulty
    int floaters = 4 + levelIndex;
    for (int i=0;i<floaters && lvl->platformCount<96;i++) {
        int si = irand(2, segments-3);
        int fx = si*100 + irand(-10, 40);
        int fy = lvl->groundY[si] - irand(120, 220);
        int w = irand(90, 150);
        platforms[lvl->platformCount++] = (Platform){ .rect={fx, fy, w, 18}, .active=true };
    }
    int moversN = fmin(3 + levelIndex/2, 6);
    for (int i=0;i<moversN && lvl->platformCount<96;i++) {
        int si = irand(4, segments-6);
        int y = lvl->groundY[si] - irand(100, 180);
        int x = si*100; int w = irand(90, 130);
        int idx = lvl->platformCount;
        platforms[lvl->platformCount++] = (Platform){ .rect={x, y, w, 18}, .active=true };
        int minX = x - irand(80, 140), maxX = x + irand(120, 200);
        float sp = 60.f + 10.f * levelIndex + frand(-10, 10);
        movers[lvl->moverCount++] = (struct MovingPlatform){ .index=idx, .minX=minX, .maxX=maxX, .speed=sp, .dir=(i%2?1:-1), .prevX=x };
    }

    // Toggle platforms (a small staircase) gated by a door near end
    int toggleN = 3;
    int baseX = WORLD_WIDTH - 700;
    for (int i=0;i<toggleN && lvl->platformCount<96;i++) {
        int idx = lvl->platformCount;
        int x = baseX + i*70; int y = WINDOW_HEIGHT - 220 - i*24; int w = 60 + i*10;
        platforms[lvl->platformCount++] = (Platform){ .rect={x, y, w, 18}, .active=false };
        lvl->toggleIndices[lvl->toggleCount++] = idx;
    }
    if (lvl->platformCount<96) {
        int idx = lvl->platformCount;
        platforms[lvl->platformCount++] = (Platform){ .rect={ WORLD_WIDTH-150, WINDOW_HEIGHT-64-60, 10, 60 }, .active=true };
        lvl->doorIndex = idx;
    }

    // Falling platforms sprinkled
    int fallN = fmin(2 + levelIndex/3, 6);
    for (int i=0;i<fallN && lvl->platformCount<96;i++) {
        int si = irand(3, segments-3);
        int x = si*100 + irand(-20, 20);
        int y = lvl->groundY[si] - irand(140, 220);
        int idx = lvl->platformCount;
        platforms[lvl->platformCount++] = (Platform){ .rect={ x, y, irand(70,110), 18 }, .active=true };
        fallers[lvl->fallerCount++] = (struct FallingMeta){ .index=idx, .triggerDelay=frand(0.3f,0.6f), .timer=0, .triggered=false, .fallen=false, .fallSpeed=0 };
    }
}

static void populate_entities_for_level(Game* g) {
    // reset counts
    g->coinCount = 0; g->springCount = 0; g->enemyCount = 0; g->spikeCount=0; g->gemCount=0; g->healthCount=0; g->switchCount=0; g->sawCount=0; g->checkpointCount=0; g->treeCount=0;

    // Coins: arcs across the level
    int clouds = 3 + g->levelIndex;
    for (int i=0;i<clouds && g->coinCount<20;i++) {
        int si = irand(2, g->level.segCount-2);
        int baseX = si*100 + irand(-20, 50);
        int baseY = g->level.groundY[si] - irand(140, 220);
        int count = irand(4, 7);
        for (int c=0;c<count && g->coinCount<20;c++) {
            int cx = baseX + c*22; int cy = baseY + (int)(sinf(c*0.6f)*14.0f);
            g->coins[g->coinCount++] = (Coin){ .rect={cx, cy, 16, 16}, .active=true };
        }
    }

    // Enemies scale with level
    int walkers = 2 + g->levelIndex;
    for (int i=0;i<walkers && g->enemyCount<8;i++) {
        int si = irand(1, g->level.segCount-2);
        int x = si*100 + irand(10, 60); int y = g->level.groundY[si]-20;
        float vx = (i%2?1:-1) * (70.0f + 5.0f*g->levelIndex);
        g->enemies[g->enemyCount++] = (Enemy){ .rect={x,y,28,20}, .vx=vx, .alive=true, .type=ENEMY_WALKER };
    }
    int flyers = fmin(1 + g->levelIndex/2, 3);
    for (int i=0;i<flyers && g->enemyCount<8;i++) {
        int si = irand(3, g->level.segCount-4);
        int x = si*100 + irand(0, 80); int by = g->level.groundY[si] - irand(140, 220);
        g->enemies[g->enemyCount++] = (Enemy){ .rect={x,by,24,18}, .vx=0, .alive=true, .type=ENEMY_FLYER, .t=0, .baseY=(float)by, .range=(float)irand(20,40) };
    }
    if (g->enemyCount<8) {
        int si = irand(2, g->level.segCount-2); int x = si*100 + 40; int y = g->level.groundY[si]-18;
        g->enemies[g->enemyCount++] = (Enemy){ .rect={x,y,22,18}, .vx=0, .alive=true, .type=ENEMY_SLIME, .vy=0, .jumpTimer=frand(0.5f,1.2f) };
    }

    // Springs
    int springN = fmin(1 + g->levelIndex/2, 3);
    for (int i=0;i<springN;i++) {
        int si = irand(2, g->level.segCount-2); int x = si*100 + irand(0,80); int y = g->level.groundY[si]-10;
        g->springs[g->springCount++] = (Spring){ .rect={x,y,28,10}, .power=2, .active=true };
    }

    // Saws and spikes
    int sawN = fmin(1 + g->levelIndex/2, 3);
    for (int i=0;i<sawN;i++) {
        int si = irand(8, g->level.segCount-4); int x = si*100 + irand(0,60); int y = g->level.groundY[si]-18;
        g->saws[g->sawCount++] = (Saw){ .rect={x,y,18,18}, .vx=(i%2?90.0f:-90.0f), .angle=0 };
    }
    int spikeN = fmin(2 + g->levelIndex, 8);
    for (int i=0;i<spikeN;i++) {
        int si = irand(2, g->level.segCount-2); int x = si*100 + irand(20,60); int y = g->level.groundY[si]-10;
        g->spikes[g->spikeCount++] = (Spike){ .rect={x,y,30,10}, .active=true };
    }

    // Gems and health
    int gemN = fmin(2 + g->levelIndex/2, 6);
    for (int i=0;i<gemN;i++) {
        int si = irand(2, g->level.segCount-2); int x = si*100 + irand(0,80); int y = g->level.groundY[si] - irand(160, 240);
        g->gems[g->gemCount++] = (Gem){ .rect={x,y,18,18}, .active=true, .value=5 };
    }
    if (g->levelIndex % 2 == 1) {
        int si = irand(3, g->level.segCount-3); int x = si*100 + 30; int y = g->level.groundY[si]-16;
        g->healths[g->healthCount++] = (HealthPickup){ .rect={x,y,16,16}, .active=true };
    }

    // Switch near middle to open door
    int si = g->level.segCount/2; int sx = si*100 + 20; int sy = g->level.groundY[si]-20;
    g->switches[g->switchCount++] = (Switch){ .rect={sx,sy,18,18}, .on=false, .groupId=1 };

    // Checkpoint after midpoint
    int ci = (g->level.segCount*3)/4; int cx = ci*100 + 20; int cy = g->level.groundY[ci]-36;
    g->checkpoints[g->checkpointCount++] = (Checkpoint){ .rect={cx,cy,16,36}, .reached=false };

    // Goal near end
    g->goal = (SDL_Rect){ WORLD_WIDTH - 120, WINDOW_HEIGHT - 64 - 48, 32, 48 };

    // Trees decoration
    for (int i=2;i<g->level.segCount && g->treeCount<32;i+=irand(2,4)) {
        int x = i*100 + irand(-10,50); int h = 50 + irand(0,20); int gy = g->level.groundY[i]; int y = gy - h;
        g->trees[g->treeCount++] = (Tree){ .x=x, .y=y, .h=h, .variant=(i%3) };
    }
}

void game_restart_level(Game* g) {
    // Place and reset dynamic entities and state for current levelIndex
    populate_entities_for_level(g);
    g->player = (Player){ .x = 40, .y = WINDOW_HEIGHT - 64 - 32, .vx = 0, .vy = 0, .w = 32, .h = 32, .onGround = true, .facing = 1 };
    g->camera.x = 0.0f; g->camera.lookAhead=0; g->camera.shakeTime=0; g->camera.shakeMag=0; g->camera.shakePhase=0;
    g->score = 0; g->win = false; g->dead = false; g->paused=false; g->title=false; g->fade=0.0f; g->fadeDir=0; g->health=MAX_HEALTH;
    g->coyoteTime=0; g->jumpBuffer=0; g->invincibleTimer=0; g->respawnX=40; g->respawnY=WINDOW_HEIGHT-64-32;
    g->particleCount = 0;
}

void game_next_level(Game* g) {
    g->levelIndex++;
    level_make_procedural(&g->level, g->levelIndex);
    game_restart_level(g);
}

void game_quit(Game* g) {
    assets_unload_all(g);
    if (g->renderer) SDL_DestroyRenderer(g->renderer);
    if (g->window) SDL_DestroyWindow(g->window);
    TTF_Quit();
    IMG_Quit();
    SDL_Quit();
}

void game_loop(Game* g) {
    const float targetDt = 1.0f / 60.0f;
    Uint64 now = SDL_GetPerformanceCounter();
    Uint64 last = now;
    double freq = (double)SDL_GetPerformanceFrequency();

    while (g->running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) g->running = false;
        }

        now = SDL_GetPerformanceCounter();
        float dt = (float)((now - last) / freq);
        last = now;
        if (dt > 0.05f) dt = 0.05f;

        input_handle(g, dt);
        systems_update(g, dt);

        render_frame(g);

        SDL_Delay((Uint32)(targetDt * 1000.0f));
    }
}
