#include "game.h"

static void start_phase(Game *game, int phase_index)
{
    phase_init(&game->phase, phase_index);
    game->phase_index = phase_index;
    game->attempts = ATTEMPTS_PER_PHASE;
    game->last_test_failed = false;
    game->phase_points = 0;
    game->result_presenting = false;
    game->result_ticks_remaining = 0;
    game->screen = SCREEN_PLAYING;
}

void game_init(Game *game, int record)
{
    *game = (Game){.screen = SCREEN_MENU, .record = record};
}

void game_start(Game *game)
{
    game->score = 0;
    start_phase(game, 0);
}

bool game_confirm(Game *game)
{
    if (game->screen != SCREEN_PLAYING || game->result_presenting) return false;

    phase_start_experiment(&game->phase);
    game->result_presenting = true;
    game->result_ticks_remaining = 2 * EXPERIMENT_RESULT_TICKS;
    game->last_test_failed = !phase_goal_met(&game->phase);
    if (game->last_test_failed) --game->attempts;
    return true;
}

bool game_tick(Game *game)
{
    if (!game->result_presenting) return false;
    if (game->result_ticks_remaining > 0) {
        --game->result_ticks_remaining;
        if (game->result_ticks_remaining > 0)
            return game->result_ticks_remaining == EXPERIMENT_RESULT_TICKS;
    }

    if (game->last_test_failed) {
        phase_end_experiment(&game->phase);
        game->result_presenting = false;
        if (game->attempts == 0) game->screen = SCREEN_GAME_OVER;
        return true;
    }

    game->phase_points = 100 + 25 * game->attempts;
    game->score += game->phase_points;
    if (game->score > game->record) game->record = game->score;
    phase_end_experiment(&game->phase);
    game->result_presenting = false;
    game->screen = game->phase_index + 1 < PHASE_COUNT ? SCREEN_PHASE_COMPLETE : SCREEN_GAME_COMPLETE;
    return true;
}

bool game_next_phase(Game *game)
{
    if (game->screen != SCREEN_PHASE_COMPLETE) return false;
    start_phase(game, game->phase_index + 1);
    return true;
}
