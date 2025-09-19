#include "game.h"

void input_handle(Game* g, float dt) {
    (void)dt;
    const Uint8* ks = SDL_GetKeyboardState(NULL);

    if (g->title) return; // ignore input until title dismissed

    float ax = 0.0f;
    if (ks[SDL_SCANCODE_LEFT] || ks[SDL_SCANCODE_A]) { ax -= 1.0f; }
    if (ks[SDL_SCANCODE_RIGHT] || ks[SDL_SCANCODE_D]) { ax += 1.0f; }
    g->player.vx = ax * MOVE_SPEED;
    if (ax != 0) g->player.facing = (ax > 0) ? 1 : -1;

    static bool jumpHeld = false;
    static bool resetHeld = false;
    static bool pauseHeld = false;
    bool jumpNow = ks[SDL_SCANCODE_SPACE] || ks[SDL_SCANCODE_K];
    if (jumpNow && !jumpHeld) {
        g->jumpBuffer = JUMP_BUFFER_TIME;
    }
    jumpHeld = jumpNow;

    bool resetNow = ks[SDL_SCANCODE_R] != 0;
    if (resetNow && !resetHeld) {
        game_restart_level(g);
    }
    resetHeld = resetNow;

    // Advance to next level when win and pressing Space
    static bool advanceHeld = false;
    bool advanceNow = (ks[SDL_SCANCODE_SPACE] || ks[SDL_SCANCODE_K]);
    if (g->win && advanceNow && !advanceHeld) {
        game_next_level(g);
    }
    advanceHeld = advanceNow;

    bool pauseNow = ks[SDL_SCANCODE_P] != 0;
    if (pauseNow && !pauseHeld) g->paused = !g->paused;
    pauseHeld = pauseNow;
}
