#ifndef VIEW_H
#define VIEW_H

#include <allegro5/allegro_font.h>
#include <stddef.h>

#include "game.h"

struct DebugLab;

enum { SCIENTIST_SIZE = 96, SCIENTIST_FRAMES = 4 };
typedef enum {
    SCIENTIST_IDLE, SCIENTIST_THINKING, SCIENTIST_CELEBRATING, SCIENTIST_FRUSTRATED,
    SCIENTIST_STATES
} ScientistState;

typedef struct {
    ALLEGRO_BITMAP *scientist_sheet;
    ALLEGRO_BITMAP *art_sheet;
    int frame;
    bool guides;
    Vec2 pointer_position;
    bool pointer_valid;
    bool pointer_down;
    Vec2 pointer_press;
    int placed_socket;
    int placement_ticks;
} SceneView;

typedef struct UiFonts {
    ALLEGRO_FONT *body;
    ALLEGRO_FONT *auxiliary;
    ALLEGRO_FONT *title;
    ALLEGRO_FONT *button;
} UiFonts;

enum {
    UI_FONT_BODY_SIZE = 16,
    UI_FONT_AUXILIARY_SIZE = 13,
    UI_FONT_TITLE_SIZE = 24,
    LOGICAL_WIDTH = 1280,
    LOGICAL_HEIGHT = 720,
    HEADER_HEIGHT = 66,
    PANEL_LEFT = 930,
    PANEL_RIGHT = 1264,
    PANEL_PADDING = 14,
    BOARD_VIEW_LEFT = 32,
    BOARD_VIEW_TOP = 110,
    BOARD_VIEW_RIGHT = 910,
    BOARD_VIEW_BOTTOM = 572,
    INVENTORY_BAR_LEFT = 32,
    INVENTORY_BAR_TOP = 612,
    INVENTORY_BAR_RIGHT = 910,
    INVENTORY_BAR_BOTTOM = 708,
    TEST_BUTTON_TOP = 648,
    TEST_BUTTON_BOTTOM = 692,
    LAB_BUTTON_LEFT = 32,
    LAB_BUTTON_RIGHT = 910,
    LAB_LENS_BUTTON_TOP = 604,
    LAB_LENS_BUTTON_BOTTOM = 658,
    LAB_BUTTON_FIRST_TOP = 604,
    LAB_BUTTON_HEIGHT = 54,
    LAB_BUTTON_GAP = 8,
    ART_SHEET_WIDTH = 64,
    ART_SHEET_HEIGHT = 32
};

typedef struct {
    float scale;
    float offset_x;
    float offset_y;
} ViewTransform;

typedef enum {
    ACTION_NONE, ACTION_PLAY, ACTION_INSTRUCTIONS, ACTION_MENU,
    ACTION_TEST, ACTION_NEXT, ACTION_EXIT
} ViewAction;

ViewAction view_action_at(GameScreen screen, Vec2 point);
Rect view_action_bounds(GameScreen screen, ViewAction action);
void view_draw_centered_text(const ALLEGRO_FONT *font, ALLEGRO_COLOR color,
                             const char *text, float center_x, float center_y);
void view_draw_centered_multiline_text(const ALLEGRO_FONT *font, ALLEGRO_COLOR color,
                                       Rect bounds, float line_height, const char *text);
typedef enum { BUTTON_SECONDARY, BUTTON_PRIMARY, BUTTON_NAVIGATION } ButtonRole;

bool view_button_held(const SceneView *view, Rect bounds);
void view_draw_button(const ALLEGRO_FONT *font, Rect bounds, const char *label,
                      Vec2 pointer, bool pointer_valid, bool pointer_down,
                      bool enabled, ButtonRole role, bool selected);
ViewTransform view_transform_for_size(int width, int height);
Vec2 view_to_logical(ViewTransform transform, Vec2 point);
ViewTransform view_board_transform(void);
Vec2 view_board_to_screen(Vec2 point);
Vec2 view_screen_to_board(Vec2 point);
bool view_screen_to_board_area(Vec2 point, Vec2 *board_point);
Vec2 view_inventory_to_screen(const PhaseLayout *layout, Vec2 point);
bool view_screen_to_phase(const Phase *phase, Vec2 point, Vec2 *phase_point);
void view_draw_beam_guides(const Beam *beam);
void view_draw_lens_focus_guide(const OpticalLens *lens, Vec2 propagation, Rect board,
                                const ALLEGRO_FONT *font);
void view_draw_workbench(Rect bounds);
void view_draw_barrier(const SceneView *view, Rect bounds, ALLEGRO_COLOR edge);
void view_draw_emitter(const SceneView *view, Vec2 origin, Vec2 direction, double width,
                       ALLEGRO_COLOR edge, ALLEGRO_COLOR beam_color);
void view_draw_sensor_display(const SceneView *view, Vec2 position, bool lit);
void view_draw_mirror(Segment segment, ALLEGRO_COLOR edge);
void view_format_decimal(char *buffer, size_t size, double value, int decimals);
void view_draw_optical_lens(const OpticalLens *lens, ALLEGRO_COLOR color);
ScientistState view_scientist_state(const Game *game);
const char *view_scientist_message(const Game *game);
void view_draw_portrait_scaled(const Game *game, const SceneView *view, int width, int height);
void view_draw(const Game *game, const UiFonts *fonts, const SceneView *view);
void view_draw_scaled(const Game *game, const UiFonts *fonts, const SceneView *view,
                      int width, int height);
void view_draw_lab_scaled(const struct DebugLab *lab, const UiFonts *fonts,
                          const SceneView *view, int width, int height);

#endif
