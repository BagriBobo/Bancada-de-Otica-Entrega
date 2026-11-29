#include "input.h"
#include "view.h"

static InputResult handle_click(Game *game, Vec2 point)
{
    switch (view_action_at(game->screen, point)) {
    case ACTION_PLAY:
        game_start(game);
        return INPUT_REDRAW;
    case ACTION_INSTRUCTIONS:
        game->screen = SCREEN_INSTRUCTIONS;
        return INPUT_REDRAW;
    case ACTION_MENU:
        game->screen = SCREEN_MENU;
        return INPUT_REDRAW;
    case ACTION_TEST:
        if (game->result_presenting) return INPUT_IGNORE;
        return game_confirm(game) ? INPUT_REDRAW : INPUT_IGNORE;
    case ACTION_NEXT:
        return game_next_phase(game) ? INPUT_REDRAW : INPUT_IGNORE;
    case ACTION_EXIT:
        return INPUT_QUIT;
    case ACTION_NONE:
        if (game->screen == SCREEN_PLAYING) {
            Vec2 phase_point;
            if (view_screen_to_phase(&game->phase, point, &phase_point) &&
                phase_click(&game->phase, phase_point)) return INPUT_REDRAW;
        }
        return INPUT_IGNORE;
    }
    return INPUT_IGNORE;
}

InputResult input_handle_with_feedback(Game *game, const ALLEGRO_EVENT *event,
                                       InputFeedback *feedback)
{
    *feedback = (InputFeedback){.placed_socket = -1};
    if (game->screen != SCREEN_PLAYING) return input_handle(game, event);

    Phase *phase = &game->phase;
    bool was_lit = false;
    int sockets[MAX_PIECES];
    int piece_count = phase->layout->piece_count;
    for (int i = 0; i < phase->layout->target_count; ++i)
        was_lit = was_lit || phase_sensor_lit(phase, i);
    for (int i = 0; i < piece_count; ++i) sockets[i] = phase->pieces[i].socket;

    InputResult result = input_handle(game, event);
    bool assembly_input = event->type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN ||
        event->type == ALLEGRO_EVENT_MOUSE_BUTTON_UP || event->type == ALLEGRO_EVENT_MOUSE_AXES ||
        (event->type == ALLEGRO_EVENT_KEY_DOWN &&
         (event->keyboard.keycode == ALLEGRO_KEY_Q || event->keyboard.keycode == ALLEGRO_KEY_E));
    if (result == INPUT_REDRAW && game->screen == SCREEN_PLAYING &&
        !game->result_presenting && assembly_input)
        game->last_test_failed = false;
    if (result != INPUT_REDRAW || game->screen != SCREEN_PLAYING) return result;

    if (event->type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN &&
        view_action_at(game->screen, (Vec2){event->mouse.x, event->mouse.y}) == ACTION_TEST) {
        for (int i = 0; i < phase->layout->target_count; ++i)
            feedback->sensor_activated = feedback->sensor_activated || phase_sensor_lit(phase, i);
    } else {
        bool now_lit = false;
        for (int i = 0; i < phase->layout->target_count; ++i)
            now_lit = now_lit || phase_sensor_lit(phase, i);
        feedback->sensor_activated = !was_lit && now_lit;
    }
    for (int i = 0; i < piece_count; ++i) {
        int socket = phase->pieces[i].socket;
        if (socket >= 0 && socket != sockets[i]) {
            feedback->piece_placed = true;
            feedback->placed_socket = socket;
            break;
        }
    }
    return result;
}

InputResult input_handle(Game *game, const ALLEGRO_EVENT *event)
{
    if (event->type == ALLEGRO_EVENT_DISPLAY_CLOSE ||
        (event->type == ALLEGRO_EVENT_KEY_DOWN && event->keyboard.keycode == ALLEGRO_KEY_ESCAPE))
        return INPUT_QUIT;
    if (game->result_presenting) {
        if (event->type == ALLEGRO_EVENT_DISPLAY_EXPOSE ||
            event->type == ALLEGRO_EVENT_DISPLAY_SWITCH_IN) return INPUT_REDRAW;
        return INPUT_IGNORE;
    }
    if (event->type == ALLEGRO_EVENT_DISPLAY_EXPOSE) return INPUT_REDRAW;
    if (event->type == ALLEGRO_EVENT_DISPLAY_SWITCH_OUT) {
        return phase_drag_cancel(&game->phase) ? INPUT_REDRAW : INPUT_IGNORE;
    }
    if (event->type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN && event->mouse.button == 1) {
        Vec2 point = {event->mouse.x, event->mouse.y};
        Vec2 phase_point;
        if (game->screen == SCREEN_PLAYING &&
            view_screen_to_phase(&game->phase, point, &phase_point) &&
            phase_drag_begin(&game->phase, phase_point)) return INPUT_REDRAW;
        return handle_click(game, point);
    }
    if (event->type == ALLEGRO_EVENT_MOUSE_AXES && game->phase.dragging) {
        Vec2 phase_point;
        if (!view_screen_to_phase(&game->phase, (Vec2){event->mouse.x, event->mouse.y},
                                  &phase_point)) return INPUT_IGNORE;
        return phase_drag_move(&game->phase, phase_point) ? INPUT_REDRAW : INPUT_IGNORE;
    }
    if (event->type == ALLEGRO_EVENT_MOUSE_BUTTON_UP && event->mouse.button == 1 &&
        game->phase.dragging) {
        Vec2 phase_point;
        if (!view_screen_to_phase(&game->phase, (Vec2){event->mouse.x, event->mouse.y},
                                  &phase_point)) phase_point = (Vec2){-10000, -10000};
        return phase_drag_end(&game->phase, phase_point) ? INPUT_REDRAW : INPUT_IGNORE;
    }
    if (event->type == ALLEGRO_EVENT_KEY_DOWN) {
        if (game->screen != SCREEN_PLAYING) return INPUT_IGNORE;
        if (event->keyboard.keycode == ALLEGRO_KEY_Q && phase_rotate(&game->phase, -1)) return INPUT_REDRAW;
        if (event->keyboard.keycode == ALLEGRO_KEY_E && phase_rotate(&game->phase, 1)) return INPUT_REDRAW;
    }
    return INPUT_IGNORE;
}
