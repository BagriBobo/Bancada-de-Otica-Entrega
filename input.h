#ifndef INPUT_H
#define INPUT_H

#include <allegro5/allegro.h>
#include "game.h"

typedef enum { INPUT_IGNORE, INPUT_REDRAW, INPUT_QUIT } InputResult;

typedef struct {
    bool piece_placed;
    int placed_socket;
    bool sensor_activated;
} InputFeedback;

InputResult input_handle(Game *game, const ALLEGRO_EVENT *event);
InputResult input_handle_with_feedback(Game *game, const ALLEGRO_EVENT *event,
                                       InputFeedback *feedback);

#endif
