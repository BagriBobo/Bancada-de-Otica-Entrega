#ifndef GAME_H
#define GAME_H

#include "phase.h"

enum { ATTEMPTS_PER_PHASE = 3, EXPERIMENT_RESULT_TICKS = 8 };

typedef enum {
    SCREEN_MENU, SCREEN_INSTRUCTIONS, SCREEN_PLAYING, SCREEN_PHASE_COMPLETE,
    SCREEN_GAME_OVER, SCREEN_GAME_COMPLETE
} GameScreen;

typedef struct {
    GameScreen screen;
    Phase phase;
    int phase_index;
    int attempts;
    int score;
    int phase_points;
    int record;
    bool last_test_failed;
    bool result_presenting;
    int result_ticks_remaining;
} Game;

void game_init(Game *game, int record);
void game_start(Game *game);
bool game_confirm(Game *game);
bool game_next_phase(Game *game);
bool game_tick(Game *game);

#endif
