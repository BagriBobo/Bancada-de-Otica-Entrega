#include "../debug_lab.h"
#include "../view.h"

#include <allegro5/allegro_image.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_ttf.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static UiFonts fonts;
static SceneView view;
static const char *capture_directory = "experimentos/refinamento";

static bool save_capture(const char *filename, ALLEGRO_BITMAP *frame)
{
    char path[1024];
    const char *name = strstr(filename, "experimentos/refinamento/");
    if (!name) return al_save_bitmap(filename, frame);
    name += sizeof "experimentos/refinamento/" - 1;
    int length = snprintf(path, sizeof path, "%s/%s", capture_directory, name);
    return length > 0 && length < (int)sizeof path && al_save_bitmap(path, frame);
}

static void save_game(const char *filename, Game *game)
{
    ALLEGRO_BITMAP *frame = al_create_bitmap(LOGICAL_WIDTH, LOGICAL_HEIGHT);
    if (!frame) {
        fprintf(stderr, "Falha ao criar o quadro para %s.\n", filename);
        exit(EXIT_FAILURE);
    }
    al_set_target_bitmap(frame);
    view_draw(game, &fonts, &view);
    if (!save_capture(filename, frame)) {
        fprintf(stderr, "Falha ao salvar %s.\n", filename);
        exit(EXIT_FAILURE);
    }
    al_destroy_bitmap(frame);
}

static void validate_button_label(const char *label, Rect bounds, bool multiline)
{
    ALLEGRO_BITMAP *frame = al_create_bitmap(LOGICAL_WIDTH, LOGICAL_HEIGHT);
    int min_x = LOGICAL_WIDTH;
    int min_y = LOGICAL_HEIGHT;
    int max_x = -1;
    int max_y = -1;
    if (!frame) {
        fprintf(stderr, "Falha ao criar quadro para verificar %s.\n", label);
        exit(EXIT_FAILURE);
    }
    al_set_target_bitmap(frame);
    al_clear_to_color(al_map_rgb(15, 24, 36));
    view_draw_button(fonts.body, bounds, label, (Vec2){0, 0}, false, false,
                     true, BUTTON_SECONDARY, false);
    for (int y = (int)bounds.top + 2; y < (int)bounds.bottom - 1; ++y) {
        for (int x = 0; x < LOGICAL_WIDTH; ++x) {
            unsigned char red, green, blue;
            if (abs(x - (int)bounds.left) <= 1 || abs(x - (int)bounds.right) <= 1)
                continue;
            al_unmap_rgb(al_get_pixel(frame, x, y), &red, &green, &blue);
            if (red > 120 || green > 120 || blue > 120) {
                if (x < bounds.left || x > bounds.right) {
                    fprintf(stderr, "Texto fora do botão: %s\n", label);
                    exit(EXIT_FAILURE);
                }
                if (x < min_x) min_x = x;
                if (x > max_x) max_x = x;
                if (y < min_y) min_y = y;
                if (y > max_y) max_y = y;
            }
        }
    }
    int horizontal_error = min_x <= max_x
        ? abs(min_x + max_x - (int)(bounds.left + bounds.right)) : LOGICAL_WIDTH;
    int vertical_error = min_y <= max_y
        ? abs(min_y + max_y - (int)(bounds.top + bounds.bottom)) : LOGICAL_HEIGHT;
    if (horizontal_error > 4 || vertical_error > 4) {
        fprintf(stderr, "Centralização fora de 2 px em %s (%s): erro %d,%d.\n",
                label, multiline ? "multilinha" : "linha única",
                horizontal_error / 2, vertical_error / 2);
        exit(EXIT_FAILURE);
    }
    printf("OK: rótulo centralizado com TTF real: %s\n", label);
    al_destroy_bitmap(frame);
}

static void validate_button_alignment(void)
{
    Rect test = view_action_bounds(SCREEN_PLAYING, ACTION_TEST);
    Rect next = view_action_bounds(SCREEN_PHASE_COMPLETE, ACTION_NEXT);
    Rect back = view_action_bounds(SCREEN_INSTRUCTIONS, ACTION_MENU);
    Rect tools[2];
    int tool_width = (LAB_BUTTON_RIGHT - LAB_BUTTON_LEFT - 5 * LAB_BUTTON_GAP) / 6;
    tools[0] = (Rect){LAB_BUTTON_LEFT + 3 * (tool_width + LAB_BUTTON_GAP),
                      LAB_LENS_BUTTON_TOP,
                      LAB_BUTTON_LEFT + 3 * (tool_width + LAB_BUTTON_GAP) + tool_width,
                      LAB_LENS_BUTTON_BOTTOM};
    tools[1] = (Rect){LAB_BUTTON_LEFT + 4 * (tool_width + LAB_BUTTON_GAP),
                      LAB_LENS_BUTTON_TOP,
                      LAB_BUTTON_LEFT + 4 * (tool_width + LAB_BUTTON_GAP) + tool_width,
                      LAB_LENS_BUTTON_BOTTOM};
    validate_button_label("JOGAR", view_action_bounds(SCREEN_MENU, ACTION_PLAY), false);
    validate_button_label("INSTRUÇÕES", view_action_bounds(SCREEN_MENU, ACTION_INSTRUCTIONS), false);
    validate_button_label("SAIR", view_action_bounds(SCREEN_MENU, ACTION_EXIT), false);
    validate_button_label("REINICIAR CAMPANHA", view_action_bounds(SCREEN_GAME_OVER, ACTION_PLAY), false);
    validate_button_label("VOLTAR AO MENU", view_action_bounds(SCREEN_GAME_OVER, ACTION_MENU), false);
    validate_button_label("JOGAR DE NOVO", view_action_bounds(SCREEN_GAME_COMPLETE, ACTION_PLAY), false);
    validate_button_label("VOLTAR AO MENU", view_action_bounds(SCREEN_GAME_COMPLETE, ACTION_MENU), false);
    validate_button_label("TESTAR EXPERIMENTO", test, false);
    validate_button_label("VOLTAR AO MENU", back, false);
    validate_button_label("PRÓXIMA FASE", next, false);
    validate_button_label("RESTAURAR", (Rect){LAB_BUTTON_LEFT + 5 * (tool_width + LAB_BUTTON_GAP),
                        LAB_BUTTON_FIRST_TOP,
                        LAB_BUTTON_LEFT + 5 * (tool_width + LAB_BUTTON_GAP) + tool_width,
                        LAB_BUTTON_FIRST_TOP + LAB_BUTTON_HEIGHT}, false);
    for (int i = 0; i < 4; ++i) {
        Rect bounds = {PANEL_LEFT + PANEL_PADDING + i * 70, 164,
                       PANEL_LEFT + PANEL_PADDING + i * 70 + 62, 194};
        char label[4];
        (void)snprintf(label, sizeof label, "%d", (int[]){1, 5, 9, 15}[i]);
        validate_button_label(label, bounds, false);
    }
    validate_button_label("NOVA LENTE\nCONVERGENTE", tools[0], true);
    validate_button_label("NOVA LENTE\nDIVERGENTE", tools[1], true);
    validate_button_label("−", (Rect){PANEL_LEFT + PANEL_PADDING, 234,
                        PANEL_LEFT + PANEL_PADDING + 48, 262}, false);
    validate_button_label("+", (Rect){PANEL_RIGHT - PANEL_PADDING - 48, 234,
                        PANEL_RIGHT - PANEL_PADDING, 262}, false);
}

static void validate_button_states(void)
{
    ALLEGRO_BITMAP *frame = al_create_bitmap(160, 60);
    Rect bounds = {2, 2, 158, 58};
    Vec2 center = {80, 30};
    unsigned int fills[5];
    const struct { bool hovered, held, enabled, selected; } states[] = {
        {false, false, true, false}, {true, false, true, false},
        {true, true, true, false}, {true, true, false, false},
        {false, false, true, true}
    };
    if (!frame) exit(EXIT_FAILURE);
    al_set_target_bitmap(frame);
    for (size_t i = 0; i < sizeof states / sizeof states[0]; ++i) {
        view_draw_button(fonts.button, bounds, "TESTAR", center, states[i].hovered,
                         states[i].held, states[i].enabled, BUTTON_PRIMARY, states[i].selected);
        unsigned char r, g, b;
        al_unmap_rgb(al_get_pixel(frame, 14, 10), &r, &g, &b);
        fills[i] = ((unsigned int)r << 16) | ((unsigned int)g << 8) | b;
        for (size_t j = 0; j < i; ++j)
            if (fills[i] == fills[j]) {
                fputs("Estados de botão indistinguíveis.\n", stderr);
                exit(EXIT_FAILURE);
            }
    }
    puts("OK: cinco estados de botão com preenchimentos distintos");
    al_destroy_bitmap(frame);
}

static Vec2 inventory_center(const Phase *phase, int mirror)
{
    Rect slot = phase_inventory_slot(phase, mirror);
    return (Vec2){(slot.left + slot.right) / 2.0, slot.top + 50};
}

static void capture_lens_layouts(const char *directory)
{
    char filename[1024];

    snprintf(filename, sizeof filename, "%s/enumeracao.csv", directory);
    FILE *csv = fopen(filename, "w");
    if (!csv) {
        perror(filename);
        exit(EXIT_FAILURE);
    }
    fputs("fase,encaixe,x,y,angulo,raios_s1,raios_s2,raios_s3,"
          "potencia_s1_pct,potencia_s2_pct,potencia_s3_pct,sensores_ativos,solucao\n", csv);

    for (int index = 2; index < PHASE_COUNT; ++index) {
        Game game;
        game_init(&game, 0);
        phase_init(&game.phase, index);
        const PhaseLayout *layout = game.phase.layout;
        int rotations = (int)(180.0 / layout->rotation_step_deg);

        for (int socket = -1; socket < layout->socket_count; ++socket) {
            for (int rotation = 0; rotation < (socket < 0 ? 1 : rotations); ++rotation) {
                phase_init(&game.phase, index);
                game.phase_index = index;
                game.screen = SCREEN_PLAYING;
                game.attempts = ATTEMPTS_PER_PHASE;
                if (socket >= 0) {
                    Vec2 position = layout->sockets[socket];
                    if (!phase_click(&game.phase, inventory_center(&game.phase, 0)) ||
                        !phase_click(&game.phase, position)) exit(EXIT_FAILURE);
                    for (int step = 0; step < rotation; ++step)
                        if (!phase_rotate(&game.phase, 1)) exit(EXIT_FAILURE);
                }
                if (rotation == 0) {
                    snprintf(filename, sizeof filename, "%s/fase-%d-encaixe-%d.png",
                             directory, index + 1, socket + 1);
                    save_game(filename, &game);
                }
                int lit = phase_predicted_sensor_count(&game.phase);
                phase_start_experiment(&game.phase);
                fprintf(csv, "%d,%d,", index + 1, socket + 1);
                if (socket >= 0)
                    fprintf(csv, "%.0f,%.0f", layout->sockets[socket].x,
                            layout->sockets[socket].y);
                else
                    fputc(',', csv);
                fprintf(csv, ",%.1f,%d,%d,%d,%.6f,%.6f,%.6f,%d,%d\n",
                        phase_piece_angle(&game.phase, 0), game.phase.received_ray_hits[0],
                        game.phase.received_ray_hits[1], game.phase.received_ray_hits[2],
                        100 * game.phase.received[0], 100 * game.phase.received[1],
                        100 * game.phase.received[2], lit, phase_goal_met(&game.phase));
            }
        }
    }
    if (fclose(csv) != 0) exit(EXIT_FAILURE);
}

static void prepare_phase_one(Game *game)
{
    phase_click(&game->phase, inventory_center(&game->phase, 0));
    phase_click(&game->phase, game->phase.layout->sockets[1]);
    phase_rotate(&game->phase, 1);
}

static void solve_phase_two(Game *game)
{
    phase_click(&game->phase, inventory_center(&game->phase, 0));
    phase_click(&game->phase, game->phase.layout->sockets[0]);
    phase_rotate(&game->phase, -1);
    phase_click(&game->phase, inventory_center(&game->phase, 1));
    phase_click(&game->phase, game->phase.layout->sockets[1]);
}

static void capture_failed_phase(int phase_index, const char *filename)
{
    Game game;
    game_init(&game, 42);
    phase_init(&game.phase, phase_index);
    game.phase_index = phase_index;
    game.attempts = ATTEMPTS_PER_PHASE;
    game.screen = SCREEN_PLAYING;
    if (phase_index == 1 &&
        (!phase_click(&game.phase, inventory_center(&game.phase, 0)) ||
         !phase_click(&game.phase, game.phase.layout->sockets[0]) ||
         !phase_rotate(&game.phase, -1))) {
        fprintf(stderr, "Falha ao montar o caso incompleto da fase 2.\n");
        exit(EXIT_FAILURE);
    }
    if (phase_index == 1)
        save_game("experimentos/refinamento/fase-2-uma-reflexao.png", &game);
    if (!game_confirm(&game)) {
        fprintf(stderr, "Falha ao confirmar o caso insuficiente da fase %d.\n", phase_index + 1);
        exit(EXIT_FAILURE);
    }
    for (int i = 0; i < EXPERIMENT_RESULT_TICKS; ++i) game_tick(&game);
    save_game(filename, &game);
}

static void complete_phase(Game *game)
{
    if (!game_confirm(game)) {
        fprintf(stderr, "Falha ao testar a fase %d.\n", game->phase_index + 1);
        exit(EXIT_FAILURE);
    }
    if (game->phase_index == 0)
        save_game("experimentos/refinamento/fase-1-resultado-confirmado.png", game);
    if (game->phase_index == 1)
        save_game("experimentos/refinamento/fase-2-resultado-confirmado.png", game);
    if (game->phase_index == 2)
        save_game("experimentos/refinamento/fase-3-resultado-confirmado.png", game);
    if (game->phase_index == 3)
        save_game("experimentos/refinamento/fase-4-resultado-confirmado.png", game);
    for (int i = 0; i < 2 * EXPERIMENT_RESULT_TICKS; ++i) game_tick(game);
}

static void click_lab(DebugLab *lab, int x, int y)
{
    ALLEGRO_EVENT event = {.mouse = {.type = ALLEGRO_EVENT_MOUSE_BUTTON_DOWN,
                                     .button = 1, .x = x, .y = y}};
    debug_lab_handle(lab, &event);
    event.mouse.type = ALLEGRO_EVENT_MOUSE_BUTTON_UP;
    debug_lab_handle(lab, &event);
}

static void save_lab(const char *filename, const DebugLab *lab)
{
    ALLEGRO_BITMAP *frame = al_create_bitmap(LOGICAL_WIDTH, LOGICAL_HEIGHT);
    if (!frame) {
        fprintf(stderr, "Falha ao criar o quadro para %s.\n", filename);
        exit(EXIT_FAILURE);
    }
    al_set_target_bitmap(frame);
    view_draw_lab_scaled(lab, &fonts, &view, LOGICAL_WIDTH, LOGICAL_HEIGHT);
    if (!save_capture(filename, frame)) {
        fprintf(stderr, "Falha ao salvar %s.\n", filename);
        exit(EXIT_FAILURE);
    }
    al_destroy_bitmap(frame);
}

static void capture_campaign_and_lab(void)
{
    Game game;
    game_init(&game, 42);
    save_game("experimentos/refinamento/menu.png", &game);
    view.pointer_position = (Vec2){640, 315};
    view.pointer_valid = true;
    save_game("experimentos/refinamento/menu-botao-hover.png", &game);
    view.pointer_press = view.pointer_position;
    view.pointer_down = true;
    save_game("experimentos/refinamento/menu-botao-pressionado.png", &game);
    view.pointer_down = false;
    view.pointer_valid = false;
    game.screen = SCREEN_INSTRUCTIONS;
    save_game("experimentos/refinamento/instrucoes.png", &game);
    Rect back = view_action_bounds(SCREEN_INSTRUCTIONS, ACTION_MENU);
    view.pointer_position = (Vec2){(back.left + back.right) / 2,
                                   (back.top + back.bottom) / 2};
    view.pointer_valid = true;
    save_game("experimentos/refinamento/instrucoes-voltar-hover.png", &game);
    view.pointer_valid = false;

    game_init(&game, 42);
    game_start(&game);
    save_game("experimentos/refinamento/fase-1-orientacao.png", &game);
    prepare_phase_one(&game);
    save_game("experimentos/refinamento/fase-1.png", &game);
    phase_rotate(&game.phase, -1);
    phase_rotate(&game.phase, -1);
    complete_phase(&game);
    save_game("experimentos/refinamento/fase-concluida.png", &game);
    Rect next = view_action_bounds(SCREEN_PHASE_COMPLETE, ACTION_NEXT);
    view.pointer_position = (Vec2){(next.left + next.right) / 2,
                                   (next.top + next.bottom) / 2};
    view.pointer_valid = true;
    save_game("experimentos/refinamento/fase-concluida-proxima-hover.png", &game);
    view.pointer_valid = false;

    game_next_phase(&game);
    save_game("experimentos/refinamento/fase-2.png", &game);
    phase_click(&game.phase, inventory_center(&game.phase, 0));
    phase_click(&game.phase, game.phase.layout->sockets[0]);
    phase_drag_begin(&game.phase, inventory_center(&game.phase, 1));
    phase_drag_move(&game.phase, game.phase.layout->sockets[1]);
    view.pointer_position = view_board_to_screen(game.phase.layout->sockets[1]);
    view.pointer_valid = true;
    save_game("experimentos/refinamento/encaixes-arraste.png", &game);
    phase_drag_end(&game.phase, game.phase.layout->sockets[1]);
    view.placed_socket = 1;
    view.placement_ticks = 3;
    save_game("experimentos/refinamento/encaixe-confirmado.png", &game);
    view.placement_ticks = 0;
    phase_init(&game.phase, 1);
    view.pointer_valid = false;
    solve_phase_two(&game);
    complete_phase(&game);
    game_next_phase(&game);
    phase_click(&game.phase, inventory_center(&game.phase, 0));
    phase_click(&game.phase, game.phase.layout->sockets[0]);
    save_game("experimentos/refinamento/fase-3-previsao-insuficiente.png", &game);
    phase_click(&game.phase, inventory_center(&game.phase, 0));
    save_game("experimentos/refinamento/fase-3.png", &game);
    phase_drag_begin(&game.phase, inventory_center(&game.phase, 0));
    Vec2 moving = {350, 432};
    phase_drag_move(&game.phase, moving);
    view.pointer_position = view_board_to_screen(moving);
    view.pointer_valid = true;
    save_game("experimentos/refinamento/inventario-arraste.png", &game);
    phase_drag_cancel(&game.phase);
    Rect test = view_action_bounds(SCREEN_PLAYING, ACTION_TEST);
    view.pointer_position = (Vec2){(test.left + test.right) / 2, (test.top + test.bottom) / 2};
    save_game("experimentos/refinamento/fase-3-testar-hover.png", &game);
    view.pointer_valid = false;
    phase_click(&game.phase, inventory_center(&game.phase, 0));
    phase_click(&game.phase, game.phase.layout->sockets[1]);
    save_game("experimentos/refinamento/fase-3-previsao-suficiente.png", &game);
    complete_phase(&game);
    game_next_phase(&game);
    phase_click(&game.phase, inventory_center(&game.phase, 0));
    phase_click(&game.phase, game.phase.layout->sockets[2]);
    save_game("experimentos/refinamento/fase-4-previsao-parcial.png", &game);
    phase_click(&game.phase, inventory_center(&game.phase, 0));
    save_game("experimentos/refinamento/fase-4.png", &game);
    phase_click(&game.phase, inventory_center(&game.phase, 0));
    phase_click(&game.phase, game.phase.layout->sockets[1]);
    save_game("experimentos/refinamento/fase-4-previsao-suficiente.png", &game);
    complete_phase(&game);
    if (game.score != 700) {
        fprintf(stderr, "A campanha de captura deveria concluir com 700 pontos; obteve %d.\n",
                game.score);
        exit(EXIT_FAILURE);
    }
    save_game("experimentos/refinamento/campanha-concluida.png", &game);
    capture_failed_phase(1, "experimentos/refinamento/fase-2-falha-uma-reflexao.png");
    capture_failed_phase(2, "experimentos/refinamento/fase-3-falha-potencia-insuficiente.png");
    capture_failed_phase(3, "experimentos/refinamento/fase-4-resultado-parcial.png");

    game_init(&game, 42);
    game_start(&game);
    for (int i = 0; i < ATTEMPTS_PER_PHASE; ++i) {
        game_confirm(&game);
        for (int tick = 0; tick < 2 * EXPERIMENT_RESULT_TICKS; ++tick) game_tick(&game);
    }
    save_game("experimentos/refinamento/game-over.png", &game);

    DebugLab lab;
    debug_lab_init(&lab);
    click_lab(&lab, PANEL_LEFT + PANEL_PADDING + 241, 179);
    click_lab(&lab, LAB_BUTTON_LEFT + 510, LAB_LENS_BUTTON_TOP + 27);
    click_lab(&lab, PANEL_RIGHT - PANEL_PADDING - 24, 416);
    save_lab("experimentos/refinamento/sandbox.png", &lab);
    view.pointer_position = (Vec2){LAB_BUTTON_LEFT + 510, LAB_LENS_BUTTON_TOP + 27};
    view.pointer_valid = true;
    save_lab("experimentos/refinamento/sandbox-botao-hover.png", &lab);
    view.pointer_press = view.pointer_position;
    view.pointer_down = true;
    save_lab("experimentos/refinamento/sandbox-botao-pressionado.png", &lab);
    view.pointer_down = false;
    view.pointer_valid = false;
    click_lab(&lab, PANEL_RIGHT - PANEL_PADDING - 24, 248);
    Vec2 sensor = view_board_to_screen(lab.sensors[0].position);
    click_lab(&lab, (int)sensor.x, (int)sensor.y);
    save_lab("experimentos/refinamento/sandbox-sensor.png", &lab);
}

int main(int argc, char **argv)
{
    if (!al_init() || !al_init_primitives_addon() || !al_init_font_addon() ||
        !al_init_ttf_addon() || !al_init_image_addon()) return EXIT_FAILURE;
    al_set_new_bitmap_flags(ALLEGRO_MEMORY_BITMAP);
    fonts.body = al_load_ttf_font("assets/fonts/Inter.ttf", UI_FONT_BODY_SIZE, 0);
    fonts.auxiliary = al_load_ttf_font("assets/fonts/Inter.ttf", UI_FONT_AUXILIARY_SIZE, 0);
    fonts.title = al_load_ttf_font("assets/fonts/Rajdhani-SemiBold.ttf", UI_FONT_TITLE_SIZE, 0);
    fonts.button = fonts.body;
    view.scientist_sheet = al_load_bitmap("assets/cientista.png");
    view.art_sheet = al_load_bitmap("assets/bancada-arte.png");
    if (!fonts.body || !fonts.auxiliary || !fonts.title ||
        !view.scientist_sheet || !view.art_sheet) return EXIT_FAILURE;
    view.guides = true;
    validate_button_alignment();
    validate_button_states();
    if (argc == 3 && strcmp(argv[1], "--fases-finais") == 0)
        capture_lens_layouts(argv[2]);
    else {
        if (argc == 3 && strcmp(argv[1], "--destino") == 0) capture_directory = argv[2];
        capture_campaign_and_lab();
    }
    al_destroy_bitmap(view.scientist_sheet);
    al_destroy_bitmap(view.art_sheet);
    al_destroy_font(fonts.body);
    al_destroy_font(fonts.auxiliary);
    al_destroy_font(fonts.title);
    al_shutdown_ttf_addon();
    al_shutdown_image_addon();
    al_uninstall_system();
    return EXIT_SUCCESS;
}
