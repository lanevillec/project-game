#ifndef GAME_H
#define GAME_H

typedef enum { ENEMY_WALKER=0, ENEMY_FLYER=1, ENEMY_SLIME=2 } EnemyType;

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <stdbool.h>

#define WINDOW_WIDTH 960
#define WINDOW_HEIGHT 540
#define WORLD_WIDTH 3000
#define GRAVITY 2000.0f
#define MOVE_SPEED 300.0f
#define JUMP_VELOCITY 750.0f
#define COYOTE_TIME 0.08f
#define JUMP_BUFFER_TIME 0.10f
#define INVINCIBLE_TIME 1.0f
#define MAX_HEALTH 3

// World units are pixels for simplicity

typedef struct Texture {
    SDL_Texture* tex;
    int w;
    int h;
} Texture;

typedef struct Player {
    float x, y;     // top-left
    float vx, vy;
    int w, h;
    bool onGround;
    int facing; // -1 left, 1 right
} Player;

typedef struct Platform {
    SDL_Rect rect; // in screen/world pixels
    bool active;   // toggled/door/falling support
} Platform;

typedef struct Level {
    Platform* platforms;
    int platformCount;
    struct MovingPlatform { int index; int minX, maxX; float speed; int dir; int prevX; } *movers;
    int moverCount;
    // Toggle group of platforms
    int toggleIndices[8];
    int toggleCount;
    bool toggleOn;
    // Door represented as a platform index; when opened, platform becomes inactive
    int doorIndex;
    // Falling platforms metadata
    struct FallingMeta { int index; float triggerDelay; float timer; bool triggered; bool fallen; float fallSpeed; } *fallers;
    int fallerCount;
    // Terrain segments for ground/cliffs
    int groundY[32];
    int segCount;
} Level;

typedef struct Camera {
    float x; // horizontal camera scroll
    float lookAhead; // smoothed look-ahead amount
    float shakeTime; // remaining shake time (seconds)
    float shakeMag;  // shake magnitude in pixels
    float shakePhase; // internal phase for shake noise
} Camera;

typedef struct Coin {
    SDL_Rect rect;
    bool active;
} Coin;

typedef struct Enemy {
    SDL_Rect rect; // position in world coordinates
    float vx;
    bool alive;
    EnemyType type;
    float t;       // time accumulator
    float baseY;   // for flyers
    float range;   // for flyers bob range
    float vy;      // for slimes
    float jumpTimer; // for slimes
} Enemy;

typedef struct Spike { SDL_Rect rect; bool active; } Spike;
typedef struct Gem { SDL_Rect rect; bool active; int value; } Gem;
typedef struct HealthPickup { SDL_Rect rect; bool active; } HealthPickup;
typedef struct KeyItem { SDL_Rect rect; bool active; } KeyItem;
typedef struct Switch { SDL_Rect rect; bool on; int groupId; } Switch;
typedef struct Saw { SDL_Rect rect; float vx; float angle; } Saw;
typedef struct Checkpoint { SDL_Rect rect; bool reached; } Checkpoint;

typedef struct Spring {
    SDL_Rect rect;
    int power;     // multiplier for jump velocity (e.g., 1..2)
    bool active;
} Spring;

typedef struct Tree { int x, y, h, variant; } Tree;

typedef struct Game {
    SDL_Window* window;
    SDL_Renderer* renderer;
    bool running;

    Texture finnSheet; // sprite sheet
    SDL_Rect finnIdle[2];
    SDL_Rect finnRun[6];
    SDL_Rect finnJump;

    float animTime;
    int animFrame;

    Player player;
    Level level;
    Camera camera;

    // collectibles and hazards
    Coin* coins;
    int coinCount;
    Enemy* enemies;
    int enemyCount;

    // springs (bouncers)
    Spring* springs;
    int springCount;

    // new interactives
    Spike* spikes; int spikeCount;
    Gem* gems; int gemCount;
    HealthPickup* healths; int healthCount;
    KeyItem key; bool hasKey;
    Switch* switches; int switchCount;
    Saw* saws; int sawCount;
    Checkpoint* checkpoints; int checkpointCount;
    float switchCooldown;
    float respawnX, respawnY;

    // Decorations
    Tree* trees; int treeCount;

    // goal
    SDL_Rect goal;

    // state
    int score;
    bool win;
    bool dead;
    bool paused;
    bool title;       // title screen active
    float fade;       // 0..1 fade amount (1 = black)
    int fadeDir;      // -1 fade-in, 0 none, 1 fade-out
    int health;
    float coyoteTime;
    float jumpBuffer;
    float invincibleTimer;

    TTF_Font* font;

    // Background layers
    Texture bgClouds;
    Texture bgHills;
    Texture bgSkyline;
    Texture bgGrass;

    // World tiles and sprites (generated)
    Texture tileGround;     // base dirt tile 32x32
    Texture tileGrassTop;   // grass top strip 32x18
    Texture tilePlatform;   // floating platform tile 32x18
    Texture spikeTex;       // spike 16x16
    Texture sawTex;         // saw/gear 32x32
    Texture switchOffTex;   // switch off 16x16
    Texture switchOnTex;    // switch on 16x16
    Texture gemTex;         // gem 18x18
    Texture treeLeafTex;    // canopy 36x36
    Texture vignetteTex;    // radial vignette screen-sized or tilable

    // UI icons
    Texture uiHeart;
    Texture uiCoin;

    // Particles (simple additive-ish quads)
    struct Particle { float x,y,vx,vy,life,maxLife; Uint8 r,g,b,a; float size; bool active; } *particles;
    int particleCount; int particleMax;

    // progression
    int levelIndex; // 1-based
} Game;

bool game_init(Game* g);
void game_quit(Game* g);
void game_loop(Game* g);

// Level progression helpers
void game_next_level(Game* g);
void game_restart_level(Game* g);

#endif // GAME_H
