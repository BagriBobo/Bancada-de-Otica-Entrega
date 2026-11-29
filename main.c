#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_image.h>
#include <allegro5/monitor.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_ttf.h>
#include <allegro5/allegro_windows.h>

#include "audio.h"
#include "debug_lab.h"
#include "input.h"
#include "record.h"
#include "view.h"

static ALLEGRO_BITMAP *load_sheet(const char *name, int width, int height)
{
    ALLEGRO_PATH *path = al_get_standard_path(ALLEGRO_RESOURCES_PATH);
    if (!path) {
        fprintf(stderr, "Falha ao localizar o diretorio dos recursos.\n");
        return NULL;
    }
    al_append_path_component(path, "assets");
    al_set_path_filename(path, name);
    const char *filename = al_path_cstr(path, ALLEGRO_NATIVE_PATH_SEP);
    ALLEGRO_BITMAP *sheet = al_load_bitmap(filename);
    if (!sheet) {
        fprintf(stderr, "Falha ao carregar a spritesheet: %s\n", filename);
    } else if (al_get_bitmap_width(sheet) != width ||
               al_get_bitmap_height(sheet) != height) {
        fprintf(stderr, "Spritesheet %s deve medir %d x %d pixels.\n",
                filename, width, height);
        al_destroy_bitmap(sheet);
        sheet = NULL;
    }
    al_destroy_path(path);
    return sheet;
}

static ALLEGRO_FONT *load_font(const char *name, int size)
{
    ALLEGRO_PATH *path = al_get_standard_path(ALLEGRO_RESOURCES_PATH);
    if (!path) {
        fprintf(stderr, "Falha ao localizar os recursos de fontes.\n");
        return NULL;
    }
    al_append_path_component(path, "assets");
    al_append_path_component(path, "fonts");
    al_set_path_filename(path, name);
    const char *filename = al_path_cstr(path, ALLEGRO_NATIVE_PATH_SEP);
    ALLEGRO_FONT *font = al_load_ttf_font(filename, size, 0);
    if (!font) fprintf(stderr, "Falha ao carregar fonte TTF: %s\n", filename);
    al_destroy_path(path);
    return font;
}

static bool render_scene(ALLEGRO_DISPLAY *display, ALLEGRO_BITMAP *scene, const Game *game, const DebugLab *lab,
                         const UiFonts *fonts, const SceneView *view, bool debug_mode, bool refresh)
{
    int width = al_get_display_width(display);
    int height = al_get_display_height(display);
    al_set_target_bitmap(scene);
    if (!refresh) view_draw_portrait_scaled(game, view, width, height);
    else if (debug_mode) view_draw_lab_scaled(lab, fonts, view, width, height);
    else view_draw_scaled(game, fonts, view, width, height);
    al_set_target_backbuffer(display);

    /* Apresenta o bitmap de memoria diretamente na janela Windows. */
    ALLEGRO_LOCKED_REGION *pixels = al_lock_bitmap(scene, ALLEGRO_PIXEL_FORMAT_XRGB_8888,
                                                 ALLEGRO_LOCK_READONLY);
    if (!pixels) return false;
    BITMAPINFO info = {.bmiHeader = {
        .biSize = sizeof(BITMAPINFOHEADER), .biWidth = pixels->pitch / 4, .biHeight = -height,
        .biPlanes = 1, .biBitCount = 32, .biCompression = BI_RGB
    }};
    HWND window = al_get_win_window_handle(display);
    HDC dc = GetDC(window);
    bool presented = false;
    if (dc) {
        RECT clip;
        presented = GetClipBox(dc, &clip) == NULLREGION ||
                    SetDIBitsToDevice(dc, 0, 0, width, height, 0, 0, 0, height,
                                      pixels->data, &info, DIB_RGB_COLORS) != 0;
        ReleaseDC(window, dc);
    }
    al_unlock_bitmap(scene);
    return presented || IsIconic(window);
}

static bool initial_work_area_size(int *width, int *height, RECT *work_area)
{
    POINT origin = {0, 0};
    MONITORINFO monitor = {.cbSize = sizeof monitor};
    if (!GetMonitorInfoW(MonitorFromPoint(origin, MONITOR_DEFAULTTOPRIMARY), &monitor)) return false;

    *work_area = monitor.rcWork;
    int work_width = work_area->right - work_area->left;
    int work_height = work_area->bottom - work_area->top;
    RECT frame = {0, 0, work_width, work_height};
    if (!AdjustWindowRectEx(&frame, WS_OVERLAPPEDWINDOW, FALSE, 0)) return false;
    *width = work_width - ((frame.right - frame.left) - work_width);
    *height = work_height - ((frame.bottom - frame.top) - work_height);
    return *width >= LOGICAL_WIDTH && *height >= LOGICAL_HEIGHT;
}

/* The optional fixed-size arguments remain useful for repeatable memory runs. */
int main(int argc, char **argv)
{
    ALLEGRO_DISPLAY *display = NULL;
    ALLEGRO_EVENT_QUEUE *events = NULL;
    UiFonts fonts = {0};
    ALLEGRO_BITMAP *scene = NULL;
    SceneView view = {.guides = true};
    ALLEGRO_TIMER *timer = NULL;
    GameAudio audio = {0};
    Game game;
    DebugLab lab;
    wchar_t record_path[MAX_PATH];
    bool has_record_path;
    bool record_writer_ready = false;
    int saved_record;
    int window_width;
    int window_height;
    bool f9_down = false;
    bool debug_mode = false;
    ViewAction pressed_action = ACTION_NONE;
    int result = 1;
    bool fixed_window = argc == 4;
    bool borderless = fixed_window && strcmp(argv[1], "borderless") == 0;
    if (argc != 1 && (!fixed_window || (!borderless && strcmp(argv[1], "framed") != 0))) {
        fprintf(stderr, "Usage: BancadaDeOtica [framed|borderless WIDTH HEIGHT]\n");
        return 1;
    }

    if (!al_init()) {
        fprintf(stderr, "Falha em al_init.\n");
        return result;
    }
    if (!al_install_keyboard() || !al_install_mouse()) {
        fprintf(stderr, "Falha ao iniciar teclado ou mouse.\n");
        goto cleanup;
    }
    if (!al_init_primitives_addon() || !al_init_font_addon() || !al_init_ttf_addon()) {
        fprintf(stderr, "Falha ao iniciar os addons de formas, texto ou TTF.\n");
        goto cleanup;
    }
    if (!al_init_image_addon()) {
        fprintf(stderr, "Falha ao iniciar o addon de imagens.\n");
        goto cleanup;
    }
    RECT work_area = {0};
    if (fixed_window) {
        window_width = atoi(argv[2]);
        window_height = atoi(argv[3]);
        if (window_width <= 0 || window_height <= 0) goto cleanup;
    } else if (!initial_work_area_size(&window_width, &window_height, &work_area)) {
        fprintf(stderr, "A area util do monitor nao comporta a interface 1280 x 720.\n");
        goto cleanup;
    }
    al_set_new_display_flags((borderless ? ALLEGRO_FRAMELESS : ALLEGRO_WINDOWED) | ALLEGRO_GENERATE_EXPOSE_EVENTS);
    /* Prefere um backbuffer menor para a interface 2D quando o driver oferece esse formato. */
    al_set_new_display_option(ALLEGRO_COLOR_SIZE, 16, ALLEGRO_SUGGEST);
    display = al_create_display(window_width, window_height);
    if (!display) {
        fprintf(stderr, "Falha ao criar a janela do jogo.\n");
        goto cleanup;
    }
    {
        HWND window = al_get_win_window_handle(display);
        MONITORINFO monitor = {.cbSize = sizeof monitor};
        RECT frame;
        if (!GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &monitor) ||
            !GetWindowRect(window, &frame)) goto cleanup;
        RECT work = fixed_window ? monitor.rcWork : work_area;
        int x = fixed_window
            ? work.left + (work.right - work.left - (frame.right - frame.left)) / 2
            : work.left;
        int y = fixed_window
            ? work.top + (work.bottom - work.top - (frame.bottom - frame.top)) / 2
            : work.top;
        if (!SetWindowPos(window, NULL, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE))
            goto cleanup;
        fprintf(stderr, "display=%dx%d format=%d backend=%s apresentacao=GDI work=%ld,%ld,%ld,%ld\n",
                al_get_display_width(display), al_get_display_height(display),
                al_get_bitmap_format(al_get_backbuffer(display)),
                (al_get_display_flags(display) & ALLEGRO_OPENGL) ? "OpenGL" : "Direct3D",
                work.left, work.top, work.right, work.bottom);
    }
    al_set_window_title(display, "Bancada de Ótica");
    events = al_create_event_queue();
    al_set_new_bitmap_flags(ALLEGRO_MEMORY_BITMAP);
    fonts.body = load_font("Inter.ttf", UI_FONT_BODY_SIZE);
    fonts.auxiliary = load_font("Inter.ttf", UI_FONT_AUXILIARY_SIZE);
    fonts.title = load_font("Rajdhani-SemiBold.ttf", UI_FONT_TITLE_SIZE);
    fonts.button = fonts.body;
    if (!events || !fonts.body || !fonts.auxiliary || !fonts.title) {
        fprintf(stderr, "Falha ao criar fila de eventos ou fontes da interface.\n");
        goto cleanup;
    }
    view.scientist_sheet = load_sheet("cientista.png", SCIENTIST_FRAMES * SCIENTIST_SIZE,
                                     SCIENTIST_STATES * SCIENTIST_SIZE);
    view.art_sheet = load_sheet("bancada-arte.png", ART_SHEET_WIDTH, ART_SHEET_HEIGHT);
    al_set_new_bitmap_format(ALLEGRO_PIXEL_FORMAT_XRGB_8888);
    scene = al_create_bitmap(window_width, window_height);
    timer = al_create_timer(1.0 / 8.0);
    if (!view.scientist_sheet || !view.art_sheet || !timer || !scene) {
        fprintf(stderr, "Falha ao preparar o quadro ou a animacao.\n");
        goto cleanup;
    }
    al_register_event_source(events, al_get_timer_event_source(timer));
    al_register_event_source(events, al_get_display_event_source(display));
    al_register_event_source(events, al_get_keyboard_event_source());
    al_register_event_source(events, al_get_mouse_event_source());
    has_record_path = record_default_path(record_path);
    saved_record = has_record_path ? record_load(record_path) : 0;
    fprintf(stderr, "record_loaded=%d\n", saved_record);
    record_writer_ready = has_record_path && record_writer_start(record_path);
    if (has_record_path && !record_writer_ready)
        fprintf(stderr, "Falha ao iniciar o gravador de recorde.\n");
    game_init(&game, saved_record);
    debug_lab_init(&lab);
    game_audio_init(&audio);
    if (!render_scene(display, scene, &game, &lab, &fonts, &view, debug_mode, true)) goto cleanup;

    for (;;) {
        ALLEGRO_EVENT event;
        al_wait_for_event(events, &event);
        bool redraw = false;
        bool animated = false;
        int processed = 0;
        do {
            if (event.type == ALLEGRO_EVENT_TIMER) {
                if (!debug_mode && game.screen == SCREEN_PLAYING) {
                    view.frame = (view.frame + 1) % SCIENTIST_FRAMES;
                    animated = true;
                    if (view.placement_ticks > 0) {
                        --view.placement_ticks;
                        redraw = true;
                    }
                    if (game.phase.experiment_active) redraw = true;
                    if (game_tick(&game)) {
                        redraw = true;
                        if (game.screen != SCREEN_PLAYING) pressed_action = ACTION_NONE;
                        if (game.record > saved_record) {
                            if (has_record_path &&
                                (record_writer_ready || (record_writer_ready = record_writer_start(record_path))) &&
                                record_writer_submit(game.record)) {
                                saved_record = game.record;
                            } else {
                                fprintf(stderr, "Falha ao enfileirar o recorde.\n");
                            }
                        }
                    }
                }
                continue;
            }
            if (event.type == ALLEGRO_EVENT_KEY_DOWN && event.keyboard.keycode == ALLEGRO_KEY_G &&
                !event.keyboard.repeat && (debug_mode || game.screen == SCREEN_PLAYING)) {
                view.guides = !view.guides;
                redraw = true;
                continue;
            }
            if (event.type == ALLEGRO_EVENT_DISPLAY_EXPOSE || event.type == ALLEGRO_EVENT_DISPLAY_SWITCH_IN) {
                redraw = true;
                continue;
            }
            if (event.type == ALLEGRO_EVENT_DISPLAY_CLOSE) goto finished;
            if (event.type == ALLEGRO_EVENT_KEY_DOWN && event.keyboard.keycode == ALLEGRO_KEY_M) {
                game_audio_toggle_mute(&audio);
                continue;
            }
            if (event.type == ALLEGRO_EVENT_DISPLAY_SWITCH_OUT) {
                f9_down = false;
                view.pointer_down = false;
                pressed_action = ACTION_NONE;
            }
            if (event.type == ALLEGRO_EVENT_KEY_UP && event.keyboard.keycode == ALLEGRO_KEY_F9) {
                f9_down = false;
                continue;
            }
            if (event.type == ALLEGRO_EVENT_KEY_DOWN && event.keyboard.keycode == ALLEGRO_KEY_F9) {
                if (!f9_down && !event.keyboard.repeat) {
                    f9_down = true;
                    if (debug_mode)
                        fprintf(stderr, "sandbox_exit emitter=%.0f,%.0f\n", lab.emitter.position.x, lab.emitter.position.y);
                    debug_mode = !debug_mode;
                    pressed_action = ACTION_NONE;
                    view.pointer_down = false;
                    view.placement_ticks = 0;
                    phase_drag_cancel(&game.phase);
                    lab.dragging = false;
                    redraw = true;
                }
                continue;
            }
            if (event.type == ALLEGRO_EVENT_MOUSE_LEAVE_DISPLAY) {
                view.pointer_valid = false;
                view.pointer_down = false;
                pressed_action = ACTION_NONE;
                redraw = true;
                continue;
            }
            if (event.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN ||
                event.type == ALLEGRO_EVENT_MOUSE_BUTTON_UP ||
                event.type == ALLEGRO_EVENT_MOUSE_AXES) {
                ViewTransform transform = view_transform_for_size(al_get_display_width(display),
                                                                   al_get_display_height(display));
                Vec2 logical = view_to_logical(transform, (Vec2){event.mouse.x, event.mouse.y});
                event.mouse.x = (int)floor(logical.x);
                event.mouse.y = (int)floor(logical.y);
                view.pointer_position = logical;
                view.pointer_valid = true;
                if (event.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN && event.mouse.button == 1) {
                    view.pointer_down = true;
                    view.pointer_press = (Vec2){event.mouse.x, event.mouse.y};
                }
                if (event.type == ALLEGRO_EVENT_MOUSE_BUTTON_UP && event.mouse.button == 1)
                    view.pointer_down = false;
                redraw = true;
            }
            if (debug_mode) {
                if (event.type == ALLEGRO_EVENT_KEY_DOWN && event.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
                    goto finished;
                }
                bool was_lit = debug_lab_has_active_sensor(&lab);
                if (debug_lab_handle(&lab, &event)) {
                    game_audio_play(&audio, false, !was_lit && debug_lab_has_active_sensor(&lab));
                    redraw = true;
                }
                continue;
            }
            /* Keep campaign buttons held until release. Assembly still starts on mouse-down. */
            if (event.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN && event.mouse.button == 1 &&
                !game.phase.dragging) {
                ViewAction action = view_action_at(game.screen, view.pointer_press);
                if (action != ACTION_NONE) {
                    view.pointer_down = !game.result_presenting;
                    pressed_action = view.pointer_down ? action : ACTION_NONE;
                    continue;
                }
            }
            if (event.type == ALLEGRO_EVENT_MOUSE_BUTTON_UP && event.mouse.button == 1 &&
                pressed_action != ACTION_NONE) {
                ViewAction action = pressed_action;
                pressed_action = ACTION_NONE;
                if (view_action_at(game.screen, (Vec2){event.mouse.x, event.mouse.y}) != action)
                    continue;
                event.mouse.type = ALLEGRO_EVENT_MOUSE_BUTTON_DOWN;
            }

            InputFeedback feedback;
            GameScreen previous_screen = game.screen;
            InputResult input = input_handle_with_feedback(&game, &event, &feedback);
            if (game.screen != previous_screen) {
                view.placement_ticks = 0;
                view.pointer_down = false;
            } else if (feedback.piece_placed) {
                view.placed_socket = feedback.placed_socket;
                view.placement_ticks = 3;
            }
            game_audio_play(&audio, feedback.piece_placed, feedback.sensor_activated);
            if (input == INPUT_QUIT) goto finished;
            if (input == INPUT_REDRAW) redraw = true;
        } while (++processed < 32 && al_get_next_event(events, &event));
        bool portrait_visible = !debug_mode && game.screen == SCREEN_PLAYING &&
                                !IsIconic(al_get_win_window_handle(display));
        if (portrait_visible != al_get_timer_started(timer)) {
            if (portrait_visible) al_start_timer(timer);
            else al_stop_timer(timer);
        }
        if ((redraw || (animated && portrait_visible)) &&
            !render_scene(display, scene, &game, &lab, &fonts, &view, debug_mode, redraw)) {
            fprintf(stderr, "Falha ao apresentar o quadro.\n");
            goto cleanup;
        }
    }
finished:
    result = 0;

cleanup:
    if (record_writer_ready && !record_writer_stop(2000))
        fprintf(stderr, "O recorde pode nao ter sido persistido antes do encerramento.\n");
    game_audio_shutdown(&audio);
    if (events) al_destroy_event_queue(events);
    if (timer) al_destroy_timer(timer);
    if (scene) al_destroy_bitmap(scene);
    if (view.art_sheet) al_destroy_bitmap(view.art_sheet);
    if (view.scientist_sheet) al_destroy_bitmap(view.scientist_sheet);
    if (fonts.body) al_destroy_font(fonts.body);
    if (fonts.auxiliary) al_destroy_font(fonts.auxiliary);
    if (fonts.title) al_destroy_font(fonts.title);
    if (display) al_destroy_display(display);
    if (al_is_ttf_addon_initialized()) al_shutdown_ttf_addon();
    if (al_is_image_addon_initialized()) al_shutdown_image_addon();
    al_uninstall_system();
    return result;
}
