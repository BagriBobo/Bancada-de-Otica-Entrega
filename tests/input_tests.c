#include "../input.h"
#include "../view.h"

#include <allegro5/allegro_image.h>
#include <allegro5/allegro_primitives.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(bool passed, const char *description)
{
    if (!passed) {
        fprintf(stderr, "FALHOU: %s\n", description);
        exit(EXIT_FAILURE);
    }
    printf("OK: %s\n", description);
}

static InputResult click(Game *game, int x, int y)
{
    ALLEGRO_EVENT event = {.mouse = {.type = ALLEGRO_EVENT_MOUSE_BUTTON_DOWN,
                                    .button = 1, .x = x, .y = y}};
    InputResult result = input_handle(game, &event);
    event.mouse.type = ALLEGRO_EVENT_MOUSE_BUTTON_UP;
    input_handle(game, &event);
    return result;
}

static Vec2 button_center(GameScreen screen, ViewAction action)
{
    Rect bounds = view_action_bounds(screen, action);
    return (Vec2){(bounds.left + bounds.right) / 2.0,
                  (bounds.top + bounds.bottom) / 2.0};
}

static Vec2 phase_inventory_center(const Phase *phase, int piece)
{
    Rect slot = phase_inventory_slot(phase, piece);
    return (Vec2){(slot.left + slot.right) / 2.0, slot.top + 50};
}

static Vec2 inventory_center(const Phase *phase, int piece)
{
    Vec2 center = phase_inventory_center(phase, piece);
    return view_inventory_to_screen(phase->layout, center);
}

static Vec2 board_point(int x, int y)
{
    return view_board_to_screen((Vec2){x, y});
}

static InputResult click_board(Game *game, int x, int y)
{
    Vec2 point = board_point(x, y);
    return click(game, (int)floor(point.x), (int)floor(point.y));
}

static InputResult click_point(Game *game, Vec2 point)
{
    return click(game, (int)floor(point.x), (int)floor(point.y));
}

static InputResult click_action(Game *game, GameScreen screen, ViewAction action)
{
    return click_point(game, button_center(screen, action));
}

static Vec2 drag_point(int x, int y)
{
    if (x >= 40 && x <= 760 && y >= 106 && y <= 458) return board_point(x, y);
    return (Vec2){x, y};
}

static void drag_in_window(Game *game, ViewTransform transform, int start_x, int start_y,
                           int end_x, int end_y)
{
    Vec2 logical_start = drag_point(start_x, start_y);
    Vec2 logical_end = drag_point(end_x, end_y);
    Vec2 start = view_to_logical(transform, (Vec2){
        transform.offset_x + transform.scale * logical_start.x,
        transform.offset_y + transform.scale * logical_start.y});
    Vec2 end = view_to_logical(transform, (Vec2){
        transform.offset_x + transform.scale * logical_end.x,
        transform.offset_y + transform.scale * logical_end.y});
    ALLEGRO_EVENT event = {.mouse = {.type = ALLEGRO_EVENT_MOUSE_BUTTON_DOWN,
                                    .button = 1, .x = (int)floor(start.x), .y = (int)floor(start.y)}};
    input_handle(game, &event);
    event.mouse.type = ALLEGRO_EVENT_MOUSE_AXES;
    event.mouse.x = (int)floor(end.x);
    event.mouse.y = (int)floor(end.y);
    input_handle(game, &event);
    event.mouse.type = ALLEGRO_EVENT_MOUSE_BUTTON_UP;
    event.mouse.button = 1;
    input_handle(game, &event);
}

static bool pixel_has_color(int x, int y, unsigned char r, unsigned char g, unsigned char b)
{
    unsigned char actual_r, actual_g, actual_b;

    al_unmap_rgb(al_get_pixel(al_get_target_bitmap(), x, y), &actual_r, &actual_g, &actual_b);
    return actual_r == r && actual_g == g && actual_b == b;
}

static bool pixel_has_color_near(int x, int y, unsigned char r, unsigned char g, unsigned char b)
{
    for (int dy = -5; dy <= 5; ++dy) {
        for (int dx = -5; dx <= 5; ++dx) {
            if (pixel_has_color(x + dx, y + dy, r, g, b)) return true;
        }
    }
    return false;
}

static bool lamp_has_color(const Game *game, unsigned char r, unsigned char g, unsigned char b)
{
    Vec2 lamp = view_board_to_screen(game->phase.layout->targets[0].lamp);
    return pixel_has_color_near((int)lamp.x, (int)lamp.y, r, g, b);
}

static InputResult click_in_window(Game *game, ViewTransform transform, int logical_x, int logical_y)
{
    int screen_x = (int)floorf(transform.offset_x + transform.scale * logical_x);
    int screen_y = (int)floorf(transform.offset_y + transform.scale * logical_y);
    Vec2 logical = view_to_logical(transform, (Vec2){screen_x, screen_y});

    return click(game, (int)floor(logical.x), (int)floor(logical.y));
}

static void test_physical_size(int width, int height, const UiFonts *fonts, const SceneView *view)
{
    Game game;
    ViewTransform transform = view_transform_for_size(width, height);
    Vec2 menu_button = button_center(SCREEN_MENU, ACTION_PLAY);
    Vec2 mouse_on_button = {transform.offset_x + transform.scale * menu_button.x,
                            transform.offset_y + transform.scale * menu_button.y};

    check(fabs(view_to_logical(transform, mouse_on_button).x - menu_button.x) < 0.01 &&
          fabs(view_to_logical(transform, mouse_on_button).y - menu_button.y) < 0.01,
          "converte coordenadas do mouse sem deformar a interface");
    ALLEGRO_BITMAP *frame = al_create_bitmap(width, height);
    check(frame != NULL, "cria quadro em memoria para testar o tamanho fisico");
    al_set_target_bitmap(frame);
    game_init(&game, 0);
    check(click_in_window(&game, transform, (int)menu_button.x, (int)menu_button.y) == INPUT_REDRAW &&
          game.screen == SCREEN_PLAYING, "botao de jogar responde no tamanho fisico testado");
    Vec2 inventory = inventory_center(&game.phase, 0);
    drag_in_window(&game, transform, (int)inventory.x, (int)inventory.y, 290, 330);
    check(game.phase.pieces[0].socket == 1,
          "drag posiciona a peca no encaixe correto no tamanho fisico testado");
    drag_in_window(&game, transform, 290, 330, 700, 200);
    check(game.phase.pieces[0].socket == 1,
          "soltar em local invalido mantem a peca no encaixe anterior");
    drag_in_window(&game, transform, 290, 330, 210, 330);
    check(game.phase.pieces[0].socket == 0,
          "drag move uma peca ja posicionada para outro encaixe livre");
    drag_in_window(&game, transform, 210, 330, (int)inventory.x, (int)inventory.y);
    check(game.phase.pieces[0].socket == -1,
          "drag devolve uma peca posicionada ao inventario");
    drag_in_window(&game, transform, (int)inventory.x, (int)inventory.y, 290, 330);
    check(game.phase.pieces[0].socket == 1,
          "drag do inventario continua funcional apos retorno da peca");
    ALLEGRO_EVENT rotate = {.keyboard = {.type = ALLEGRO_EVENT_KEY_DOWN, .keycode = ALLEGRO_KEY_Q}};
    check(input_handle(&game, &rotate) == INPUT_REDRAW && !phase_goal_met(&game.phase),
          "montagem nao ativa o sensor depois de mover e girar a peca");
    phase_start_experiment(&game.phase);
    view_draw_scaled(&game, fonts, view, width, height);
    Vec2 lamp = view_board_to_screen(game.phase.layout->targets[0].lamp);
    Vec2 beam = board_point(200, 330);
    int lamp_x = (int)floorf(transform.offset_x + transform.scale * (float)lamp.x);
    int lamp_y = (int)floorf(transform.offset_y + transform.scale * (float)lamp.y);
    int beam_x = (int)floorf(transform.offset_x + transform.scale * (float)beam.x);
    int beam_y = (int)floorf(transform.offset_y + transform.scale * (float)beam.y);

    check(pixel_has_color_near(lamp_x, lamp_y, 255, 222, 130),
          "lampada desenhada no local correto apos redimensionar");
    check(pixel_has_color(beam_x, beam_y, 255, 96, 91),
          "feixe do laser desenhado no local correto apos redimensionar");
    al_destroy_bitmap(frame);
}

static void test_drag_interruption(void)
{
    Game game;
    Vec2 placed = board_point(290, 330);
    Vec2 invalid = board_point(700, 200);
    ALLEGRO_EVENT down = {.mouse = {.type = ALLEGRO_EVENT_MOUSE_BUTTON_DOWN,
                                   .button = 1, .x = (int)placed.x, .y = (int)placed.y}};
    ALLEGRO_EVENT move = {.mouse = {.type = ALLEGRO_EVENT_MOUSE_AXES,
                                    .x = (int)invalid.x, .y = (int)invalid.y}};
    ALLEGRO_EVENT up = {.mouse = {.type = ALLEGRO_EVENT_MOUSE_BUTTON_UP,
                                 .button = 1, .x = (int)invalid.x, .y = (int)invalid.y}};
    ALLEGRO_EVENT rotate = {.keyboard = {.type = ALLEGRO_EVENT_KEY_DOWN, .keycode = ALLEGRO_KEY_Q}};
    ALLEGRO_EVENT focus_out = {.type = ALLEGRO_EVENT_DISPLAY_SWITCH_OUT};

    game_init(&game, 0);
    game_start(&game);
    check(click(&game, INVENTORY_BAR_LEFT + 40, INVENTORY_BAR_TOP + 12) == INPUT_IGNORE &&
          game.phase.selected_piece == -1, "titulo do inventario nao seleciona peca");
    check(click(&game, INVENTORY_BAR_LEFT + 12, INVENTORY_BAR_TOP + 32) == INPUT_REDRAW &&
          game.phase.selected_piece == 0, "borda visivel da carta seleciona a peca");
    click_point(&game, inventory_center(&game.phase, 0));
    click_board(&game, 290, 330);
    input_handle(&game, &down);
    input_handle(&game, &move);
    input_handle(&game, &rotate);
    input_handle(&game, &up);
    check(!game.phase.dragging && game.phase.pieces[0].socket == 1 &&
          game.phase.pieces[0].rotation_steps == -1 && !phase_goal_met(&game.phase) &&
          game.phase.ray_beams[0].reflection_count == 1 &&
          fabs(game.phase.ray_beams[0].segments[0].end.x - 290) < 1e-7,
          "soltura invalida restaura o encaixe e recalcula o feixe com a rotacao feita no arraste");

    input_handle(&game, &down);
    input_handle(&game, &move);
    check(!phase_goal_met(&game.phase), "feixe acompanha a posicao temporaria do espelho colocado");
    check(input_handle(&game, &focus_out) == INPUT_REDRAW && !game.phase.dragging &&
          game.phase.pieces[0].socket == 1 && !phase_goal_met(&game.phase),
          "perder o foco restaura a geometria e a lampada da campanha");
    Vec2 destination = board_point(210, 330);
    move.mouse.x = up.mouse.x = (int)destination.x;
    move.mouse.y = up.mouse.y = (int)destination.y;
    check(input_handle(&game, &move) == INPUT_IGNORE && input_handle(&game, &up) == INPUT_IGNORE &&
          game.phase.pieces[0].socket == 1 && !phase_goal_met(&game.phase),
          "movimento e soltura atrasados nao retomam o arraste cancelado");

    input_handle(&game, &down);
    input_handle(&game, &move);
    input_handle(&game, &up);
    check(!game.phase.dragging && game.phase.pieces[0].socket == 0 &&
          game.phase.pieces[0].rotation_steps == -1 && !phase_goal_met(&game.phase) &&
          game.phase.ray_beams[0].reflection_count == 1 &&
          fabs(game.phase.ray_beams[0].segments[0].end.x - 210) < 1e-7,
          "soltura valida recalcula o feixe no novo encaixe");
}

static void test_button_bounds(void)
{
    const struct { GameScreen screen; ViewAction action; } cases[] = {
        {SCREEN_MENU, ACTION_PLAY}, {SCREEN_MENU, ACTION_INSTRUCTIONS},
        {SCREEN_MENU, ACTION_EXIT}, {SCREEN_INSTRUCTIONS, ACTION_MENU},
        {SCREEN_PLAYING, ACTION_TEST}, {SCREEN_PHASE_COMPLETE, ACTION_NEXT},
        {SCREEN_GAME_OVER, ACTION_PLAY}, {SCREEN_GAME_OVER, ACTION_MENU},
        {SCREEN_GAME_COMPLETE, ACTION_PLAY}, {SCREEN_GAME_COMPLETE, ACTION_MENU}
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        GameScreen screen = cases[i].screen;
        ViewAction action = cases[i].action;
        Rect bounds = view_action_bounds(screen, action);
        check(view_action_at(screen, (Vec2){bounds.left, bounds.top}) == action &&
              view_action_at(screen, (Vec2){bounds.right, bounds.bottom}) == action &&
              view_action_at(screen, (Vec2){bounds.left - 1, bounds.top}) == ACTION_NONE &&
              view_action_at(screen, (Vec2){bounds.right + 1, bounds.bottom}) == ACTION_NONE,
              "limites desenhados delimitam a area clicavel do botao");
    }
}

static void test_drag_target(void)
{
    Phase phase;
    phase_init(&phase, 1);
    const PhaseLayout *layout = phase.layout;
    phase_click(&phase, phase_inventory_center(&phase, 0));
    phase_click(&phase, layout->sockets[0]);
    phase_drag_begin(&phase, phase_inventory_center(&phase, 1));
    unsigned char before[sizeof phase];
    memcpy(before, &phase, sizeof before);
    Vec2 edge = layout->sockets[1];
    edge.x += layout->socket_radius;

    check(!phase_socket_accepts_drag(&phase, 0) && phase_socket_accepts_drag(&phase, 1),
          "realce diferencia encaixe ocupado por outra peca e encaixe disponivel");
    check(phase_drag_target(&phase, edge) == 1 &&
          phase_drag_target(&phase, (Vec2){edge.x + 0.01, edge.y}) == -1 &&
          phase_drag_target(&phase, layout->sockets[0]) == -1,
          "realce do alvo usa o raio fisico e rejeita encaixe ocupado");
    check(memcmp(before, &phase, sizeof before) == 0,
          "consulta de encaixes nao modifica a montagem ou os feixes");
    check(phase_drag_end(&phase, edge) && phase.pieces[1].socket == 1,
          "encaixe real coincide com o alvo visual no limite do raio");
}

static void test_audio_feedback(void)
{
    Game game;
    InputFeedback feedback;
    ALLEGRO_EVENT mouse = {.mouse = {.type = ALLEGRO_EVENT_MOUSE_BUTTON_DOWN,
                                    .button = 1}};
    ALLEGRO_EVENT key = {.keyboard = {.type = ALLEGRO_EVENT_KEY_DOWN, .keycode = ALLEGRO_KEY_Q}};
    ALLEGRO_EVENT redraw = {.type = ALLEGRO_EVENT_DISPLAY_EXPOSE};
    game_init(&game, 0);
    game_start(&game);
    Vec2 inventory = inventory_center(&game.phase, 0);
    mouse.mouse.x = (int)inventory.x;
    mouse.mouse.y = (int)inventory.y;

    input_handle_with_feedback(&game, &mouse, &feedback);
    Vec2 destination = board_point(290, 330);
    mouse.mouse.type = ALLEGRO_EVENT_MOUSE_AXES;
    mouse.mouse.x = (int)destination.x;
    mouse.mouse.y = (int)destination.y;
    input_handle_with_feedback(&game, &mouse, &feedback);
    check(!feedback.piece_placed && !feedback.sensor_activated,
          "previsualizacao do inventario nao toca encaixe");
    mouse.mouse.type = ALLEGRO_EVENT_MOUSE_BUTTON_UP;
    input_handle_with_feedback(&game, &mouse, &feedback);
    check(feedback.piece_placed && feedback.placed_socket == 1 && !feedback.sensor_activated,
          "encaixe confirmado toca somente o efeito de peca");

    input_handle_with_feedback(&game, &key, &feedback);
    check(!feedback.piece_placed && !feedback.sensor_activated && !phase_goal_met(&game.phase),
          "montagem nao toca efeito ao girar peca");
    Vec2 test_button = button_center(SCREEN_PLAYING, ACTION_TEST);
    ALLEGRO_EVENT test = {.mouse = {.type = ALLEGRO_EVENT_MOUSE_BUTTON_DOWN,
                                    .button = 1, .x = (int)test_button.x, .y = (int)test_button.y}};
    input_handle_with_feedback(&game, &test, &feedback);
    check(feedback.sensor_activated && phase_goal_met(&game.phase) &&
          game.phase.received[0] == 1.0 && !feedback.piece_placed,
          "testar experimento aciona a ativacao do sensor uma vez");
    input_handle_with_feedback(&game, &redraw, &feedback);
    check(phase_goal_met(&game.phase) && !feedback.sensor_activated && !feedback.piece_placed,
          "redesenho da apresentacao nao repete efeitos");

    mouse.mouse.type = ALLEGRO_EVENT_MOUSE_BUTTON_DOWN;
    input_handle_with_feedback(&game, &mouse, &feedback);
    Vec2 invalid = board_point(700, 200);
    mouse.mouse.type = ALLEGRO_EVENT_MOUSE_BUTTON_UP;
    mouse.mouse.x = (int)invalid.x;
    mouse.mouse.y = (int)invalid.y;
    input_handle_with_feedback(&game, &mouse, &feedback);
    check(!feedback.piece_placed && game.phase.pieces[0].socket == 1,
          "soltura invalida nao toca encaixe");

    game_start(&game);
    phase_init(&game.phase, 3);
    check(phase_click(&game.phase, phase_inventory_center(&game.phase, 0)) &&
          phase_click(&game.phase, game.phase.layout->sockets[0]),
          "monta a lente com abertura excessiva para o teste de audio");
    input_handle_with_feedback(&game, &test, &feedback);
    check(game.phase.received[1] > 0.0 &&
          game.phase.received[1] < game.phase.layout->targets[1].minimum_power &&
          !phase_sensor_lit(&game.phase, 1) && !feedback.sensor_activated &&
          !phase_goal_met(&game.phase),
          "potencia abaixo do limiar nao ativa visual ou sonoramente o receptor");

    game_start(&game);
    phase_init(&game.phase, 3);
    input_handle_with_feedback(&game, &test, &feedback);
    check(feedback.sensor_activated && phase_sensor_lit(&game.phase, 1) &&
          !phase_sensor_lit(&game.phase, 0) && !phase_sensor_lit(&game.phase, 2) &&
          !phase_goal_met(&game.phase),
          "feedback toca com um receptor acima do limiar mesmo sem completar a meta");
}

static void check_portrait(Game *game, SceneView *view, ScientistState expected)
{
    const int left = PANEL_LEFT + PANEL_PADDING + 2;
    const int top = 116;
    const int portrait_size = 84;
    check(view_scientist_state(game) == expected,
          "estado do cientista corresponde ao momento da campanha");
    for (int frame = 0; frame < SCIENTIST_FRAMES; ++frame) {
        int matching_samples = 0;
        int opaque_samples = 0;
        view->frame = frame;
        view_draw_portrait_scaled(game, view, LOGICAL_WIDTH, LOGICAL_HEIGHT);
        for (int y = 4; y < SCIENTIST_SIZE; y += 8) {
            for (int x = 4; x < SCIENTIST_SIZE; x += 8) {
                int screen_x = (int)floor((x + 0.5) * portrait_size / SCIENTIST_SIZE);
                int screen_y = (int)floor((y + 0.5) * portrait_size / SCIENTIST_SIZE);
                unsigned char r, g, b, a, actual_r, actual_g, actual_b;
                al_unmap_rgba(al_get_pixel(view->scientist_sheet, frame * SCIENTIST_SIZE + x,
                                           expected * SCIENTIST_SIZE + y), &r, &g, &b, &a);
                if (a < 250) continue;
                ++opaque_samples;
                al_unmap_rgb(al_get_pixel(al_get_target_bitmap(), left + screen_x, top + screen_y),
                             &actual_r, &actual_g, &actual_b);
                if (abs((int)r - actual_r) <= 48 && abs((int)g - actual_g) <= 48 &&
                    abs((int)b - actual_b) <= 48) ++matching_samples;
            }
        }
        check(opaque_samples > 0 && matching_samples * 4 >= opaque_samples * 3,
              "retrato integrado corresponde ao estado e quadro esperados");
    }
}

static void test_rendering(void)
{
    Game game;
    check(al_init() && al_init_primitives_addon() && al_init_font_addon() && al_init_image_addon(),
          "Allegro inicializa para desenhar em memoria");
    al_set_new_bitmap_flags(ALLEGRO_MEMORY_BITMAP);
    ALLEGRO_BITMAP *frame = al_create_bitmap(LOGICAL_WIDTH, LOGICAL_HEIGHT);
    ALLEGRO_FONT *font = al_create_builtin_font();
    UiFonts fonts = {font, font, font, font};
    SceneView view = {.guides = true};
    view.scientist_sheet = al_load_bitmap("assets/cientista.png");
    view.art_sheet = al_load_bitmap("assets/bancada-arte.png");
    check(frame && font, "bitmap e fonte prontos para teste grafico sem janela");
    check(view.scientist_sheet &&
          al_get_bitmap_width(view.scientist_sheet) == SCIENTIST_SIZE * SCIENTIST_FRAMES &&
          al_get_bitmap_height(view.scientist_sheet) == SCIENTIST_SIZE * SCIENTIST_STATES,
          "folha do cientista possui os quatro estados e seus quadros");
    check(view.art_sheet && al_get_bitmap_width(view.art_sheet) == ART_SHEET_WIDTH &&
          al_get_bitmap_height(view.art_sheet) == ART_SHEET_HEIGHT,
          "atlas dos recortes CC0 tem o tamanho esperado");
    al_set_target_bitmap(frame);

    game_init(&game, 0);
    view_draw(&game, &fonts, &view);
    click_action(&game, SCREEN_MENU, ACTION_INSTRUCTIONS);
    view_draw(&game, &fonts, &view);
    game_start(&game);
    view_draw(&game, &fonts, &view);
    check_portrait(&game, &view, SCIENTIST_IDLE);
    game_confirm(&game);
    for (int i = 0; i < 8; ++i) game_tick(&game);
    check_portrait(&game, &view, SCIENTIST_FRUSTRATED);
    game_start(&game);
    check(lamp_has_color(&game, 45, 59, 76), "renderiza lampada apagada ao iniciar a fase");
    click_point(&game, inventory_center(&game.phase, 0));
    click_board(&game, 290, 330);
    phase_rotate(&game.phase, -1);
    {
        Segment mirror = phase_piece_segment(&game.phase, 0);
        double dx = mirror.end.x - mirror.start.x;
        double dy = mirror.end.y - mirror.start.y;
        double length = hypot(dx, dy);
        Vec2 center = {(mirror.start.x + mirror.end.x) / 2.0,
                       (mirror.start.y + mirror.end.y) / 2.0};
        Vec2 sample = view_board_to_screen((Vec2){center.x - dy / length * 24.0,
                                                   center.y + dx / length * 24.0});
        view_draw(&game, &fonts, &view);
        check(pixel_has_color_near((int)sample.x, (int)sample.y, 134, 220, 255),
              "guia da fase 1 identifica visualmente a normal do espelho");
        view.guides = false;
        view_draw(&game, &fonts, &view);
        check(!pixel_has_color_near((int)sample.x, (int)sample.y, 134, 220, 255),
              "tecla G oculta a normal junto com os demais guias ópticos");
        view.guides = true;
    }
    phase_start_experiment(&game.phase);
    view_draw(&game, &fonts, &view);
    check_portrait(&game, &view, SCIENTIST_CELEBRATING);
    check(lamp_has_color(&game, 255, 222, 130), "renderiza lampada acesa na solucao");
    phase_end_experiment(&game.phase);
    phase_rotate(&game.phase, 1);
    view_draw(&game, &fonts, &view);
    check_portrait(&game, &view, SCIENTIST_THINKING);
    check(lamp_has_color(&game, 45, 59, 76), "apos perder o sinal volta a regiao apagada");
    phase_rotate(&game.phase, -1);
    game_confirm(&game);
    view_draw(&game, &fonts, &view);
    game_next_phase(&game);
    click_point(&game, inventory_center(&game.phase, 0));
    click_board(&game, 255, 330);
    phase_rotate(&game.phase, -1);
    click_point(&game, inventory_center(&game.phase, 1));
    click_board(&game, 390, 195);
    phase_start_experiment(&game.phase);
    view_draw(&game, &fonts, &view);
    check(lamp_has_color(&game, 255, 222, 130), "renderiza a segunda fase com duas reflexoes");
    game_confirm(&game);
    view_draw(&game, &fonts, &view);
    game_start(&game);
    for (int i = 0; i < ATTEMPTS_PER_PHASE; ++i) game_confirm(&game);
    view_draw(&game, &fonts, &view);

    phase_init(&game.phase, 2);
    game.phase_index = 2;
    game.screen = SCREEN_PLAYING;
    Vec2 wick = view_board_to_screen((Vec2){540, 270});
    Vec2 candle_body = view_board_to_screen((Vec2){540, 294});
    view_draw(&game, &fonts, &view);
    check(pixel_has_color((int)candle_body.x, (int)candle_body.y, 232, 218, 183) &&
          !pixel_has_color((int)wick.x, (int)wick.y, 255, 222, 130),
          "vela reconhecível permanece apagada antes e durante a montagem");
    check(phase_click(&game.phase, phase_inventory_center(&game.phase, 0)) &&
          phase_click(&game.phase, game.phase.layout->sockets[1]),
          "configura a lente para validar a chama em memória");
    view_draw(&game, &fonts, &view);
    check(!phase_sensor_lit(&game.phase, 0) &&
          !pixel_has_color((int)wick.x, (int)wick.y, 255, 222, 130),
          "previsao tracejada mantem a vela apagada");
    phase_start_experiment(&game.phase);
    view_draw(&game, &fonts, &view);
    check(phase_sensor_lit(&game.phase, 0) &&
          pixel_has_color((int)wick.x, (int)wick.y, 255, 222, 130),
          "somente o experimento suficiente acende a chama da vela");
    phase_end_experiment(&game.phase);

    phase_init(&game.phase, 3);
    game.phase_index = 3;
    game.screen = SCREEN_PLAYING;
    view_draw(&game, &fonts, &view);
    check(game.phase.layout->target_count == 3 &&
          game.phase.layout->targets[0].sensor.start.x == 600 &&
          game.phase.layout->targets[0].sensor.start.y == 147 &&
          game.phase.layout->targets[0].sensor.end.y == 172 &&
          game.phase.layout->targets[0].lamp.x == 680 &&
          game.phase.layout->targets[0].lamp.y == 159.5 &&
          game.phase.layout->targets[1].sensor.start.x == 600 &&
          game.phase.layout->targets[1].sensor.start.y == 260 &&
          game.phase.layout->targets[1].sensor.end.y == 300 &&
          game.phase.layout->targets[1].lamp.x == 680 &&
          game.phase.layout->targets[1].lamp.y == 280 &&
          game.phase.layout->targets[2].sensor.start.x == 600 &&
          game.phase.layout->targets[2].sensor.start.y == 388 &&
          game.phase.layout->targets[2].sensor.end.y == 413 &&
          game.phase.layout->targets[2].lamp.x == 680 &&
          game.phase.layout->targets[2].lamp.y == 400.5,
          "na fase 4 os três sensores ficam alinhados com suas lâmpadas longe das bordas");

    test_physical_size(960, 540, &fonts, &view);
    test_physical_size(1280, 720, &fonts, &view);
    test_physical_size(1280, 960, &fonts, &view);
    test_physical_size(1600, 900, &fonts, &view);
    test_physical_size(1904, 993, &fonts, &view);
    al_set_target_bitmap(frame);
    al_destroy_bitmap(view.scientist_sheet);
    al_destroy_bitmap(view.art_sheet);
    al_destroy_font(font);
    al_destroy_bitmap(frame);
    al_shutdown_image_addon();
    al_uninstall_system();
}

int main(void)
{
    Game game;
    ALLEGRO_EVENT key = {.keyboard = {.type = ALLEGRO_EVENT_KEY_DOWN, .keycode = ALLEGRO_KEY_ESCAPE}};
    const GameScreen screens[] = {
        SCREEN_MENU, SCREEN_INSTRUCTIONS, SCREEN_PLAYING, SCREEN_PHASE_COMPLETE,
        SCREEN_GAME_OVER, SCREEN_GAME_COMPLETE
    };

    game_init(&game, 0);
    bool escape_all = true;
    for (size_t i = 0; i < sizeof screens / sizeof screens[0]; ++i) {
        game.screen = screens[i];
        escape_all = escape_all && input_handle(&game, &key) == INPUT_QUIT;
    }
    check(escape_all, "ALLEGRO_EVENT_KEY_DOWN com Esc solicita saida nas seis telas");
    ALLEGRO_EVENT close = {.type = ALLEGRO_EVENT_DISPLAY_CLOSE};
    check(input_handle(&game, &close) == INPUT_QUIT, "fechar a janela solicita saida");

    {
        Game phase_two;
        game_init(&phase_two, 0);
        phase_init(&phase_two.phase, 1);
        phase_two.phase_index = 1;
        phase_two.attempts = ATTEMPTS_PER_PHASE;
        phase_two.screen = SCREEN_PLAYING;
        check(strstr(view_scientist_message(&phase_two), "caminho em duas etapas") != NULL &&
              phase_click(&phase_two.phase, phase_inventory_center(&phase_two.phase, 0)) &&
              phase_click(&phase_two.phase, phase_two.phase.layout->sockets[0]) &&
              phase_rotate(&phase_two.phase, -1) &&
              phase_two.phase.ray_beams[0].reflection_count == 1 &&
              strstr(view_scientist_message(&phase_two), "1 de 2") != NULL,
              "orientacao da fase 2 atualiza a contagem durante a montagem");
        check(game_confirm(&phase_two) && phase_two.last_test_failed && phase_two.attempts == 2,
              "trajeto incompleto falha somente ao confirmar o teste");
        for (int i = 0; i < EXPERIMENT_RESULT_TICKS; ++i) game_tick(&phase_two);
        check(view_scientist_state(&phase_two) == SCIENTIST_FRUSTRATED &&
              strstr(view_scientist_message(&phase_two), "A luz chegou a um espelho") != NULL &&
              strstr(view_scientist_message(&phase_two), "1 de 2") != NULL,
              "fala de falha da fase 2 usa o estado incompleto sem revelar a solução");
    }
    game_init(&game, 0);
    game_start(&game);
    check(view_scientist_state(&game) == SCIENTIST_IDLE &&
          strstr(view_scientist_message(&game), "Use o espelho") != NULL,
          "montagem da fase 1 orienta a experimentar o espelho");
    check(game_confirm(&game) &&
          view_scientist_state(&game) == SCIENTIST_THINKING &&
          strstr(view_scientist_message(&game), "Testando") != NULL,
          "inicio do teste ativa mensagem e animacao de experimentacao");
    check(input_handle(&game, &key) == INPUT_QUIT,
          "Esc solicita saida durante a experimentacao");
    for (int i = 1; i < EXPERIMENT_RESULT_TICKS; ++i) game_tick(&game);
    check(game_tick(&game) && view_scientist_state(&game) == SCIENTIST_FRUSTRATED &&
          strstr(view_scientist_message(&game), "sensor") != NULL,
          "resultado solicita redesenho da fala de erro junto com a animacao");
    for (int i = 0; i < 8; ++i) game_tick(&game);
    {
        InputFeedback feedback;
        Vec2 slot = inventory_center(&game.phase, 0);
        ALLEGRO_EVENT select_piece = {.mouse = {.type = ALLEGRO_EVENT_MOUSE_BUTTON_DOWN,
            .button = 1, .x = (int)slot.x, .y = (int)slot.y}};
        check(input_handle_with_feedback(&game, &select_piece, &feedback) == INPUT_REDRAW &&
              !game.last_test_failed && view_scientist_state(&game) == SCIENTIST_THINKING,
              "cientista volta a orientar quando o jogador retoma a montagem após uma falha");
    }
    game_init(&game, 0);
    check(click_action(&game, SCREEN_MENU, ACTION_INSTRUCTIONS) == INPUT_REDRAW &&
          game.screen == SCREEN_INSTRUCTIONS &&
          click_action(&game, SCREEN_INSTRUCTIONS, ACTION_MENU) == INPUT_REDRAW &&
          game.screen == SCREEN_MENU,
          "botoes de instrucoes e volta ao menu respondem ao mouse");
    check(click_action(&game, SCREEN_MENU, ACTION_EXIT) == INPUT_QUIT &&
          click_action(&game, SCREEN_MENU, ACTION_PLAY) == INPUT_REDRAW &&
          game.screen == SCREEN_PLAYING,
          "atalhos jogar e sair do menu acionam a regra correta");
    key.keyboard.keycode = ALLEGRO_KEY_Q;
    check(click_point(&game, inventory_center(&game.phase, 0)) == INPUT_REDRAW &&
          click_board(&game, 290, 330) == INPUT_REDRAW &&
          input_handle(&game, &key) == INPUT_REDRAW && !phase_goal_met(&game.phase) &&
          click_action(&game, SCREEN_PLAYING, ACTION_TEST) == INPUT_REDRAW &&
          game.result_presenting && !click_action(&game, SCREEN_PLAYING, ACTION_TEST) &&
          view_scientist_state(&game) == SCIENTIST_THINKING &&
          strstr(view_scientist_message(&game), "Testando") != NULL &&
          phase_goal_met(&game.phase),
          "montagem resolve somente ao testar e bloqueia confirmacoes repetidas");
    for (int i = 0; i < 8; ++i) game_tick(&game);
    check(view_scientist_state(&game) == SCIENTIST_CELEBRATING &&
          strstr(view_scientist_message(&game), "A lâmpada acendeu") != NULL,
          "resultado bem-sucedido explica o principio fisico demonstrado");
    for (int i = 0; i < 8; ++i) game_tick(&game);
    check(game.score == 175 && game.screen == SCREEN_PHASE_COMPLETE &&
          click_action(&game, SCREEN_PHASE_COMPLETE, ACTION_NEXT) == INPUT_REDRAW &&
          game.phase_index == 1 && strstr(view_scientist_message(&game), "caminho em duas etapas") != NULL,
          "fase 2 inicia com orientação para planejar em etapas");
    check(click_point(&game, inventory_center(&game.phase, 0)) == INPUT_REDRAW &&
          click_board(&game, 255, 330) == INPUT_REDRAW &&
          input_handle(&game, &key) == INPUT_REDRAW &&
          game.phase.ray_beams[0].reflection_count == 1 &&
          strstr(view_scientist_message(&game), "1 de 2") != NULL,
          "fase 2 mostra um trajeto com uma reflexão durante a montagem");
    check(click_point(&game, inventory_center(&game.phase, 1)) == INPUT_REDRAW &&
          click_board(&game, 390, 195) == INPUT_REDRAW &&
          game.phase.ray_beams[0].reflection_count == 2 && !phase_goal_met(&game.phase) &&
          strstr(view_scientist_message(&game), "Duas reflexões") != NULL &&
          click_action(&game, SCREEN_PLAYING, ACTION_TEST) == INPUT_REDRAW &&
          game.result_presenting && phase_goal_met(&game.phase),
          "duas reflexões só se confirmam após testar a montagem");
    for (int i = 0; i < 8; ++i) game_tick(&game);
    check(view_scientist_state(&game) == SCIENTIST_CELEBRATING &&
          strstr(view_scientist_message(&game), "A lâmpada acendeu") != NULL,
          "resultado da fase 2 explica as reflexoes sucessivas");
    for (int i = 0; i < 8; ++i) game_tick(&game);
    check(game.score == 350 && game.screen == SCREEN_PHASE_COMPLETE &&
          click_action(&game, SCREEN_PHASE_COMPLETE, ACTION_NEXT) == INPUT_REDRAW &&
          game.phase_index == 2,
          "fase 2 conclui e avanca para a fase de lentes");
    check(click_point(&game, inventory_center(&game.phase, 0)) == INPUT_REDRAW &&
          click_board(&game, 380, 280) == INPUT_REDRAW && !phase_sensor_lit(&game.phase, 0) &&
          !phase_goal_met(&game.phase) && game.phase.received[0] == 0.0,
          "fase 3 mantem o pavio apagado durante a montagem do foco");
    check(click_action(&game, SCREEN_PLAYING, ACTION_TEST) == INPUT_REDRAW &&
          phase_sensor_lit(&game.phase, 0) && phase_goal_met(&game.phase),
          "fase 3 acende o pavio apenas no experimento com potencia suficiente");
    for (int i = 0; i < 8; ++i) game_tick(&game);
    check(view_scientist_state(&game) == SCIENTIST_CELEBRATING,
          "cientista comemora somente depois de atingir todos os alvos");
    for (int i = 0; i < 8; ++i) game_tick(&game);
    check(game.screen == SCREEN_PHASE_COMPLETE &&
          click_action(&game, SCREEN_PHASE_COMPLETE, ACTION_NEXT) == INPUT_REDRAW &&
          game.phase_index == 3 && game.phase.layout->piece_count == 1 &&
          game.phase.layout->pieces[0].lens_geometry.curvature_radius < 0.0,
          "fase 3 avanca para a fase da lente divergente");
    check(click_point(&game, inventory_center(&game.phase, 0)) == INPUT_REDRAW &&
          click_board(&game, 355, 280) == INPUT_REDRAW &&
          click_action(&game, SCREEN_PLAYING, ACTION_TEST) == INPUT_REDRAW &&
          phase_goal_met(&game.phase) && phase_sensor_lit(&game.phase, 0) &&
          phase_sensor_lit(&game.phase, 1) && phase_sensor_lit(&game.phase, 2),
          "fase 4 testa a divergencia e ativa os tres receptores");
    for (int i = 0; i < 16; ++i) game_tick(&game);
    check(game.score == 700 && game.screen == SCREEN_GAME_COMPLETE,
          "apresentacao da fase 4 conclui a campanha e aplica os pontos");
    test_drag_interruption();
    test_button_bounds();
    test_drag_target();
    test_audio_feedback();
    test_rendering();
    return EXIT_SUCCESS;
}
