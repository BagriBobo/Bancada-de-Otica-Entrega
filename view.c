#include "view.h"

#include <allegro5/allegro_primitives.h>
#include "debug_lab.h"
#include <float.h>
#include <math.h>
#include <stdio.h>

static void draw_segment(Segment segment, ALLEGRO_COLOR color, float thickness)
{
    al_draw_line((float)segment.start.x, (float)segment.start.y,
                 (float)segment.end.x, (float)segment.end.y, color, thickness);
}

static void fill_rect(Rect rect, ALLEGRO_COLOR color)
{
    al_draw_filled_rectangle((float)rect.left, (float)rect.top, (float)rect.right,
                             (float)rect.bottom, color);
}

static void border_rect(Rect rect, ALLEGRO_COLOR color)
{
    al_draw_rectangle((float)rect.left, (float)rect.top, (float)rect.right,
                      (float)rect.bottom, color, 1.0f);
}

/* Pixel art uses nearest-neighbor sampling and whole-pixel scale in board space. */
static void draw_texture(ALLEGRO_BITMAP *bitmap, Rect bounds, int sx, int sy,
                         int tile_size, int scale, ALLEGRO_COLOR tint)
{
    if (!bitmap) return;
    int step = tile_size * scale;
    for (double y = bounds.top; y < bounds.bottom; y += step) {
        float height = (float)fmin(step, bounds.bottom - y);
        for (double x = bounds.left; x < bounds.right; x += step) {
            float width = (float)fmin(step, bounds.right - x);
            al_draw_tinted_scaled_bitmap(bitmap, tint, sx, sy, width / scale, height / scale,
                                        (float)x, (float)y, width, height, 0);
        }
    }
}

void view_draw_workbench(Rect bounds)
{
    ALLEGRO_COLOR seam = al_map_rgb(30, 46, 62);
    fill_rect(bounds, al_map_rgb(25, 40, 56));
    for (double x = bounds.left + 64; x < bounds.right; x += 64)
        draw_segment((Segment){{x, bounds.top}, {x, bounds.bottom}}, seam, 1);
    for (double y = bounds.top + 64; y < bounds.bottom; y += 64)
        draw_segment((Segment){{bounds.left, y}, {bounds.right, y}}, seam, 1);
    border_rect(bounds, al_map_rgb(60, 85, 109));
}

void view_draw_barrier(const SceneView *view, Rect bounds, ALLEGRO_COLOR edge)
{
    fill_rect(bounds, al_map_rgb(42, 55, 70));
    Rect inside = {bounds.left + 2, bounds.top + 2, bounds.right - 2, bounds.bottom - 2};
    draw_texture(view->art_sheet, inside, 16, 0, 16, 2, al_map_rgb(106, 136, 157));
    border_rect(bounds, edge);
}

void view_draw_emitter(const SceneView *view, Vec2 origin, Vec2 direction, double width,
                       ALLEGRO_COLOR edge, ALLEGRO_COLOR beam_color)
{
    ALLEGRO_TRANSFORM previous = *al_get_current_transform();
    ALLEGRO_TRANSFORM local;
    double aperture = width > 0 ? width / 2 : 4;
    double half_height = fmax(14, aperture + 5);
    Rect casing = {-36, -half_height, -6, half_height};
    al_build_transform(&local, (float)origin.x, (float)origin.y, 1, 1,
                       (float)atan2(direction.y, direction.x));
    al_compose_transform(&local, &previous);
    al_use_transform(&local);

    fill_rect(casing, al_map_rgb(31, 64, 82));
    Rect vents = {-34, fmax(-half_height + 4, -16), -17, fmin(half_height - 4, 16)};
    draw_texture(view->art_sheet, vents, 0, 0, 16, 2, al_map_rgb(117, 156, 174));
    border_rect(casing, edge);
    fill_rect((Rect){-13, -half_height + 2, -6, half_height - 2}, al_map_rgb(14, 29, 41));
    fill_rect((Rect){-11, -aperture - 2, -5, aperture + 2}, al_map_rgb(101, 66, 57));
    fill_rect((Rect){-5, -aperture - 2, 0, aperture + 2}, al_map_rgb(37, 28, 35));
    fill_rect((Rect){-3, -aperture, 0, aperture}, beam_color);
    fill_rect((Rect){-3, -aperture, -2, aperture}, al_map_rgb(255, 172, 143));
    fill_rect((Rect){-31, -half_height + 3, -23, -half_height + 6}, al_map_rgb(254, 192, 109));
    fill_rect((Rect){-20, -half_height + 3, -17, -half_height + 6}, al_map_rgb(115, 212, 227));
    fill_rect((Rect){-30, half_height - 5, -24, half_height - 3}, al_map_rgb(75, 111, 131));
    al_use_transform(&previous);
}

void view_draw_sensor_display(const SceneView *view, Vec2 position, bool lit)
{
    if (!view->art_sheet) return;
    ALLEGRO_COLOR tint = lit ? al_map_rgb(245, 255, 239) : al_map_rgb(149, 157, 171);
    al_draw_tinted_scaled_bitmap(view->art_sheet, tint, lit ? 0 : 48, 16, 16, 16,
                                 (float)position.x - 16, (float)position.y - 16, 32, 32, 0);
}

void view_draw_mirror(Segment segment, ALLEGRO_COLOR edge)
{
    draw_segment(segment, edge, 5.0f);
    draw_segment(segment, al_map_rgb(66, 116, 145), 2.5f);
    draw_segment(segment, al_map_rgb(202, 239, 250), 1.0f);
}

static void draw_dashed_segment(Segment segment, ALLEGRO_COLOR color, float thickness, double offset)
{
    double dx = segment.end.x - segment.start.x;
    double dy = segment.end.y - segment.start.y;
    double length = hypot(dx, dy);
    if (length <= 0.0) return;
    dx /= length;
    dy /= length;
    for (double distance = -offset; distance < length; distance += 12.0) {
        double end_distance = fmin(distance + 5.0, length);
        if (end_distance <= 0) continue;
        double start_distance = fmax(0, distance);
        Vec2 start = {segment.start.x + dx * start_distance, segment.start.y + dy * start_distance};
        Vec2 end = {segment.start.x + dx * end_distance, segment.start.y + dy * end_distance};
        draw_segment((Segment){start, end}, color, thickness);
    }
}

/* Duas cordas por angulo, uma linha para a normal. */
static void draw_angle(Vec2 point, Vec2 normal, Vec2 ray, double radius, ALLEGRO_COLOR color)
{
    double start = atan2(normal.y, normal.x);
    double delta = atan2(normal.x * ray.y - normal.y * ray.x,
                         normal.x * ray.x + normal.y * ray.y);
    Vec2 from = {point.x + radius * normal.x, point.y + radius * normal.y};
    for (int i = 1; i <= 2; ++i) {
        double angle = start + i * delta / 2;
        Vec2 to = {point.x + radius * cos(angle), point.y + radius * sin(angle)};
        draw_segment((Segment){from, to}, color, 0);
        from = to;
    }
}

void view_draw_beam_guides(const Beam *beam)
{
    int reflection_count = beam->reflection_count;
    if (reflection_count > MAX_REFLECTIONS) reflection_count = MAX_REFLECTIONS;
    for (int i = 0; i < reflection_count; ++i) {
        int segment_index = beam->reflections[i].segment_index;
        if (segment_index < 0 || segment_index >= MAX_INTERACTIONS ||
            segment_index >= beam->segment_count || segment_index + 1 >= beam->segment_count)
            continue;
        Vec2 point = beam->segments[segment_index].end;
        Vec2 normal = beam->reflections[i].normal;
        Vec2 source = beam->segments[segment_index].start;
        Vec2 end = beam->segments[segment_index + 1].end;
        draw_segment((Segment){{point.x - 15 * normal.x, point.y - 15 * normal.y},
                               {point.x + 50 * normal.x, point.y + 50 * normal.y}},
                     al_map_rgb(193, 219, 238), 1.5f);
        draw_angle(point, normal, (Vec2){source.x - point.x, source.y - point.y},
                   21, al_map_rgb(255, 212, 135));
        draw_angle(point, normal, (Vec2){end.x - point.x, end.y - point.y},
                   32, al_map_rgb(134, 229, 189));
    }
}

static void draw_mirror_normal(const Phase *phase, int piece, const ALLEGRO_FONT *font)
{
    Segment mirror = phase_piece_segment(phase, piece);
    Vec2 center = {(mirror.start.x + mirror.end.x) / 2.0,
                   (mirror.start.y + mirror.end.y) / 2.0};
    double dx = mirror.end.x - mirror.start.x;
    double dy = mirror.end.y - mirror.start.y;
    double length = hypot(dx, dy);
    if (length <= 0.0) return;
    Vec2 tangent = {dx / length, dy / length};
    Vec2 normal = {-tangent.y, tangent.x};
    Vec2 first = {center.x - 28.0 * normal.x, center.y - 28.0 * normal.y};
    Vec2 last = {center.x + 28.0 * normal.x, center.y + 28.0 * normal.y};
    ALLEGRO_COLOR color = al_map_rgb(134, 220, 255);
    draw_segment((Segment){first, last}, color, 2.0f);
    al_draw_filled_triangle((float)first.x, (float)first.y,
                            (float)(first.x + 6.0 * normal.x + 3.0 * tangent.x),
                            (float)(first.y + 6.0 * normal.y + 3.0 * tangent.y),
                            (float)(first.x + 6.0 * normal.x - 3.0 * tangent.x),
                            (float)(first.y + 6.0 * normal.y - 3.0 * tangent.y), color);
    al_draw_filled_triangle((float)last.x, (float)last.y,
                            (float)(last.x - 6.0 * normal.x + 3.0 * tangent.x),
                            (float)(last.y - 6.0 * normal.y + 3.0 * tangent.y),
                            (float)(last.x - 6.0 * normal.x - 3.0 * tangent.x),
                            (float)(last.y - 6.0 * normal.y - 3.0 * tangent.y), color);
    Vec2 upper = first.y < last.y ? first : last;
    al_draw_text(font, color, (float)upper.x,
                 (float)upper.y - al_get_font_line_height(font) - 3,
                 ALLEGRO_ALIGN_CENTRE, "NORMAL");
}

void view_draw_lens_focus_guide(const OpticalLens *lens, Vec2 propagation,
                                  Rect board, const ALLEGRO_FONT *font)
{
    Vec2 axis = lens->axis;
    double focal_length = optics_lens_focal_length(lens->curvature_radius);
    double direction = propagation.x * axis.x + propagation.y * axis.y;
    if (direction < 0.0) axis = (Vec2){-axis.x, -axis.y};
    Vec2 focus = {lens->center.x + axis.x * focal_length,
                  lens->center.y + axis.y * focal_length};
    Vec2 marker = focus;
    double fraction = 1.0;
    bool clipped = false;
    if (focus.x < board.left) fraction = fmin(fraction,
        (board.left - lens->center.x) / (focus.x - lens->center.x));
    if (focus.x > board.right) fraction = fmin(fraction,
        (board.right - lens->center.x) / (focus.x - lens->center.x));
    if (focus.y < board.top) fraction = fmin(fraction,
        (board.top - lens->center.y) / (focus.y - lens->center.y));
    if (focus.y > board.bottom) fraction = fmin(fraction,
        (board.bottom - lens->center.y) / (focus.y - lens->center.y));
    if (fraction < 1.0) {
        marker = (Vec2){lens->center.x + (focus.x - lens->center.x) * fraction,
                        lens->center.y + (focus.y - lens->center.y) * fraction};
        clipped = true;
    }
    ALLEGRO_COLOR color = al_map_rgb(134, 220, 255);
    draw_dashed_segment((Segment){lens->center, marker}, color, 0, 0);
    if (clipped) {
        double dx = copysign(1.0, focal_length) * axis.x;
        double dy = copysign(1.0, focal_length) * axis.y;
        al_draw_filled_triangle(marker.x, marker.y,
            marker.x - 11 * dx + 5 * dy, marker.y - 11 * dy - 5 * dx,
            marker.x - 11 * dx - 5 * dy, marker.y - 11 * dy + 5 * dx, color);
    } else {
        al_draw_circle(marker.x, marker.y, 6, color, 1.5f);
    }
    if (!font) return;
    /* A faixa acima da bancada fica livre mesmo quando o foco coincide com a vela. */
    const char *label = focal_length < 0 ? "FOCO VIRTUAL" : "FOCO REAL";
    char caption[80];
    snprintf(caption, sizeof caption, "%s  ·  %s", label,
             clipped ? "além da borda indicada" : "círculo no eixo");
    double width = al_get_text_width(font, caption) + 18;
    double left = fmax(board.left, fmin(marker.x - width / 2, board.right - width));
    Rect tag = {left, board.top - al_get_font_line_height(font) - 12,
                left + width, board.top - 5};
    fill_rect(tag, al_map_rgb(25, 40, 56));
    view_draw_centered_text(font, color, caption, left + width / 2, (tag.top + tag.bottom) / 2);
}

static double lens_sagitta(double radius, double height)
{
    double ratio = height / radius;
    return (height * height / radius) / (1.0 + sqrt(fmax(0.0, 1.0 - ratio * ratio)));
}

static Vec2 optical_lens_point(const OpticalLens *lens, Vec2 transverse, double side,
                               double height, double edge_sagitta)
{
    double radius = fabs(lens->curvature_radius);
    double local_sagitta = lens_sagitta(radius, fabs(height));
    double half_thickness = lens->curvature_radius > 0.0
        ? 1.0 + edge_sagitta - local_sagitta : 1.0 + local_sagitta;
    return (Vec2){lens->center.x + height * transverse.x + side * half_thickness * lens->axis.x,
                  lens->center.y + height * transverse.y + side * half_thickness * lens->axis.y};
}

void view_draw_optical_lens(const OpticalLens *lens, ALLEGRO_COLOR color)
{
    Segment aperture;
    Vec2 transverse;
    double radius;
    double edge_sagitta;
    Vec2 previous_left;
    Vec2 previous_right;

    if (!optics_lens_aperture(lens, &aperture)) return;
    radius = fabs(lens->curvature_radius);
    edge_sagitta = lens_sagitta(radius, lens->half_aperture);
    transverse = (Vec2){-lens->axis.y, lens->axis.x};
    previous_left = optical_lens_point(lens, transverse, -1.0, -lens->half_aperture,
                                       edge_sagitta);
    previous_right = optical_lens_point(lens, transverse, 1.0, -lens->half_aperture,
                                        edge_sagitta);
    ALLEGRO_COLOR glass = al_premul_rgba(74, 171, 209, 55);
    for (int i = 1; i <= 16; ++i) {
        double height = -lens->half_aperture + 2.0 * lens->half_aperture * i / 16.0;
        Vec2 current_left = optical_lens_point(lens, transverse, -1.0, height, edge_sagitta);
        Vec2 current_right = optical_lens_point(lens, transverse, 1.0, height, edge_sagitta);
        al_draw_filled_triangle(previous_left.x, previous_left.y, previous_right.x,
                                previous_right.y, current_left.x, current_left.y, glass);
        al_draw_filled_triangle(current_left.x, current_left.y, previous_right.x,
                                previous_right.y, current_right.x, current_right.y, glass);
        draw_segment((Segment){previous_left, current_left}, color, 2.0f);
        draw_segment((Segment){previous_right, current_right}, color, 2.0f);
        previous_left = current_left;
        previous_right = current_right;
    }
    draw_segment((Segment){
        optical_lens_point(lens, transverse, -1.0, -lens->half_aperture, edge_sagitta),
        optical_lens_point(lens, transverse, 1.0, -lens->half_aperture, edge_sagitta)}, color, 2.0f);
    draw_segment((Segment){
        optical_lens_point(lens, transverse, -1.0, lens->half_aperture, edge_sagitta),
        optical_lens_point(lens, transverse, 1.0, lens->half_aperture, edge_sagitta)}, color, 2.0f);
}

typedef struct {
    GameScreen screen;
    ViewAction action;
    Rect bounds;
    const char *label;
    ButtonRole role;
} Button;

static const Button buttons[] = {
    {SCREEN_MENU, ACTION_PLAY, {500, 290, 780, 340}, "JOGAR", BUTTON_PRIMARY},
    {SCREEN_MENU, ACTION_INSTRUCTIONS, {500, 356, 780, 406}, "INSTRUÇÕES", BUTTON_SECONDARY},
    {SCREEN_MENU, ACTION_EXIT, {500, 422, 780, 472}, "SAIR", BUTTON_NAVIGATION},
    {SCREEN_INSTRUCTIONS, ACTION_MENU, {500, 584, 780, 634}, "VOLTAR AO MENU", BUTTON_PRIMARY},
    {SCREEN_PLAYING, ACTION_TEST,
     {PANEL_LEFT + PANEL_PADDING, TEST_BUTTON_TOP, PANEL_RIGHT - PANEL_PADDING,
      TEST_BUTTON_BOTTOM}, "TESTAR EXPERIMENTO", BUTTON_PRIMARY},
    {SCREEN_PHASE_COMPLETE, ACTION_NEXT, {500, 420, 780, 470}, "PRÓXIMA FASE", BUTTON_PRIMARY},
    {SCREEN_GAME_OVER, ACTION_PLAY, {500, 390, 780, 440}, "REINICIAR CAMPANHA", BUTTON_PRIMARY},
    {SCREEN_GAME_OVER, ACTION_MENU, {500, 456, 780, 506}, "VOLTAR AO MENU", BUTTON_NAVIGATION},
    {SCREEN_GAME_COMPLETE, ACTION_PLAY, {500, 420, 780, 470}, "JOGAR DE NOVO", BUTTON_PRIMARY},
    {SCREEN_GAME_COMPLETE, ACTION_MENU, {500, 486, 780, 536}, "VOLTAR AO MENU", BUTTON_NAVIGATION}
};

ViewAction view_action_at(GameScreen screen, Vec2 point)
{
    for (size_t i = 0; i < sizeof buttons / sizeof buttons[0]; ++i) {
        Rect rect = buttons[i].bounds;
        if (buttons[i].screen == screen && point.x >= rect.left && point.x <= rect.right &&
            point.y >= rect.top && point.y <= rect.bottom) return buttons[i].action;
    }
    return ACTION_NONE;
}

Rect view_action_bounds(GameScreen screen, ViewAction action)
{
    for (size_t i = 0; i < sizeof buttons / sizeof buttons[0]; ++i) {
        if (buttons[i].screen == screen && buttons[i].action == action) return buttons[i].bounds;
    }
    return (Rect){0, 0, 0, 0};
}

typedef struct {
    const ALLEGRO_FONT *font;
    ALLEGRO_COLOR color;
    float center_x;
    float center_y;
    float line_height;
    float min_y;
    float max_y;
    int line_count;
} CenteredTextBlock;

static bool measure_text_line(int line_num, const char *line, int size, void *extra)
{
    CenteredTextBlock *block = extra;
    int bbx, bby, bbw, bbh;
    float top;
    ALLEGRO_USTR_INFO info;
    const ALLEGRO_USTR *span = al_ref_buffer(&info, line, size);
    al_get_ustr_dimensions(block->font, span, &bbx, &bby, &bbw, &bbh);
    top = line_num * block->line_height + bby;
    if (bbh > 0) {
        if (top < block->min_y) block->min_y = top;
        if (top + bbh > block->max_y) block->max_y = top + bbh;
    }
    if (line_num + 1 > block->line_count) block->line_count = line_num + 1;
    return true;
}

static bool draw_centered_text_line(int line_num, const char *line, int size, void *extra)
{
    CenteredTextBlock *block = extra;
    int bbx, bby, bbw, bbh;
    ALLEGRO_USTR_INFO info;
    const ALLEGRO_USTR *span = al_ref_buffer(&info, line, size);
    int advance = al_get_ustr_width(block->font, span);
    float x;
    float y;
    al_get_ustr_dimensions(block->font, span, &bbx, &bby, &bbw, &bbh);
    x = bbw > 0 ? block->center_x - (bbx + bbw / 2.0f)
                : block->center_x - advance / 2.0f;
    y = block->center_y - (block->min_y + block->max_y) / 2.0f +
        line_num * block->line_height;
    al_draw_ustr(block->font, block->color, x, y, 0, span);
    return true;
}

void view_draw_centered_text(const ALLEGRO_FONT *font, ALLEGRO_COLOR color,
                             const char *text, float center_x, float center_y)
{
    int bbx, bby, bbw, bbh;
    int advance = al_get_text_width(font, text);
    float x;
    float y;
    al_get_text_dimensions(font, text, &bbx, &bby, &bbw, &bbh);
    x = bbw > 0 ? center_x - (bbx + bbw / 2.0f) : center_x - advance / 2.0f;
    y = bbh > 0 ? center_y - (bby + bbh / 2.0f)
                : center_y + al_get_font_line_height(font) / 2.0f;
    al_draw_text(font, color, x, y, 0, text);
}

void view_draw_centered_multiline_text(const ALLEGRO_FONT *font, ALLEGRO_COLOR color,
                                       Rect bounds, float line_height, const char *text)
{
    CenteredTextBlock block = {
        .font = font,
        .color = color,
        .center_x = (float)((bounds.left + bounds.right) / 2.0),
        .center_y = (float)((bounds.top + bounds.bottom) / 2.0),
        .line_height = line_height > 0.0f ? line_height : (float)al_get_font_line_height(font),
        .min_y = FLT_MAX,
        .max_y = -FLT_MAX
    };
    al_do_multiline_text(font, (float)(bounds.right - bounds.left - 16), text,
                         measure_text_line, &block);
    if (block.line_count == 0 || block.min_y == FLT_MAX) return;
    al_do_multiline_text(font, (float)(bounds.right - bounds.left - 16), text,
                         draw_centered_text_line, &block);
}

static bool point_in_rect(Vec2 point, Rect rect)
{
    return point.x >= rect.left && point.x <= rect.right &&
           point.y >= rect.top && point.y <= rect.bottom;
}

bool view_button_held(const SceneView *view, Rect bounds)
{
    return view->pointer_down && point_in_rect(view->pointer_press, bounds);
}

void view_draw_button(const ALLEGRO_FONT *font, Rect bounds, const char *label,
                      Vec2 pointer, bool pointer_valid, bool pointer_down,
                      bool enabled, ButtonRole role, bool selected)
{
    Vec2 input_point = {floor(pointer.x), floor(pointer.y)};
    bool hovered = enabled && pointer_valid && point_in_rect(input_point, bounds);
    bool pressed = hovered && pointer_down;
    bool primary = role == BUTTON_PRIMARY;
    ALLEGRO_COLOR fill = primary ? al_map_rgb(27, 69, 90) : al_map_rgb(28, 44, 61);
    ALLEGRO_COLOR rim = primary ? al_map_rgb(114, 208, 244) : al_map_rgb(73, 101, 123);
    ALLEGRO_COLOR text = al_map_rgb(233, 242, 250);
    if (role == BUTTON_NAVIGATION) {
        fill = al_map_rgb(20, 31, 45);
        rim = al_map_rgb(58, 79, 99);
        text = al_map_rgb(179, 201, 219);
    }
    if (!enabled) {
        fill = al_map_rgb(20, 28, 38);
        rim = al_map_rgb(53, 68, 82);
        text = al_map_rgb(115, 134, 151);
    } else if (pressed) {
        fill = al_map_rgb(14, 34, 50);
        rim = al_map_rgb(224, 244, 255);
    } else if (selected) {
        fill = hovered ? al_map_rgb(49, 62, 65) : al_map_rgb(42, 51, 57);
        rim = al_map_rgb(255, 222, 130);
        text = rim;
    } else if (hovered) {
        fill = primary ? al_map_rgb(38, 87, 112) : al_map_rgb(37, 59, 79);
        rim = al_map_rgb(167, 230, 255);
    }
    fill_rect(bounds, fill);
    border_rect(bounds, rim);
    if (primary || selected || pressed) {
        float y = (float)(pressed ? bounds.bottom - 2 : bounds.top);
        fill_rect((Rect){bounds.left + 1, y, bounds.left + 8, y + 2}, rim);
        fill_rect((Rect){bounds.right - 8, y, bounds.right - 1, y + 2}, rim);
    }
    view_draw_centered_multiline_text(font, text, bounds,
                                      (float)al_get_font_line_height(font), label);
}

static void draw_buttons(const Game *game, const UiFonts *fonts, const SceneView *view)
{
    for (size_t i = 0; i < sizeof buttons / sizeof buttons[0]; ++i) {
        const Button *button = &buttons[i];
        if (button->screen != game->screen) continue;
        bool enabled = button->action != ACTION_TEST || !game->result_presenting;
        view_draw_button(fonts->button, button->bounds, button->label,
                         view->pointer_position, view->pointer_valid,
                         view_button_held(view, button->bounds), enabled, button->role, false);
    }
}

static void draw_piece_icon(const PieceLayout *piece, float x, float y, ALLEGRO_COLOR color)
{
    if (piece->type == PIECE_LENS) {
        OpticalLens icon = {{x, y}, {1, 0}, 19, copysign(27, piece->lens_geometry.curvature_radius)};
        view_draw_optical_lens(&icon, color);
    } else {
        view_draw_mirror((Segment){{x - 24, y + 10}, {x + 24, y - 10}}, color);
    }
}

static Rect inventory_card(const Phase *phase, int index)
{
    Rect slot = phase_inventory_slot(phase, index);
    Vec2 a = view_inventory_to_screen(phase->layout, (Vec2){slot.left, slot.top});
    Vec2 b = view_inventory_to_screen(phase->layout, (Vec2){slot.right, slot.bottom});
    return (Rect){a.x + 12, a.y + 32, b.x - 12, b.y - 8};
}

static void draw_instrument_panel(const SceneView *view, Rect bounds, ALLEGRO_COLOR fill,
                                  ALLEGRO_COLOR border)
{
    fill_rect(bounds, fill);
    border_rect(bounds, border);
    if (!view->art_sheet) return;
    ALLEGRO_COLOR tint = al_map_rgb(120, 159, 188);
    for (int row = 0; row < 2; ++row) {
        for (int column = 0; column < 2; ++column) {
            float x = (float)(column ? bounds.right - 8 : bounds.left);
            float y = (float)(row ? bounds.bottom - 8 : bounds.top);
            al_draw_tinted_bitmap_region(view->art_sheet, tint, 32 + column * 8, row * 8,
                                         8, 8, x, y, 0);
        }
    }
}

static void draw_inventory(const Game *game, const UiFonts *fonts, const SceneView *view,
                           ALLEGRO_COLOR muted, ALLEGRO_COLOR text,
                           ALLEGRO_COLOR cyan, ALLEGRO_COLOR border)
{
    const Phase *phase = &game->phase;
    const ALLEGRO_FONT *small = fonts->auxiliary;
    bool locked = game->result_presenting;
    int selected_piece = phase->selected_piece;
    bool placed_selection = selected_piece >= 0 && phase->pieces[selected_piece].socket >= 0;
    const char *tip = "Arraste uma peça até um encaixe.";
    if (locked) tip = "Aguarde o resultado para voltar a ajustar as peças.";
    else if (phase->dragging)
        tip = placed_selection ? "Solte em um encaixe livre ou devolva ao inventário."
                               : "Solte sobre um encaixe livre.";
    else if (placed_selection) tip = "Q / E para girar  ·  Arraste a peça ao inventário para remover.";
    else if (selected_piece >= 0) tip = "Clique em um encaixe livre ou arraste a peça até ele.";
    else if (game->phase_index == 0) tip = "Arraste o espelho até um encaixe e use Q / E para girar.";
    Rect bar = {INVENTORY_BAR_LEFT, INVENTORY_BAR_TOP, INVENTORY_BAR_RIGHT,
                INVENTORY_BAR_BOTTOM};
    draw_instrument_panel(view, bar, al_map_rgb(20, 32, 46), border);
    al_draw_text(small, cyan, bar.left + 16, bar.top + 8, 0, "INVENTÁRIO");
    al_draw_text(small, !locked && game->phase_index == 0 ? cyan : muted,
                 bar.left + 118, bar.top + 8, 0, tip);

    for (int i = 0; i < phase->layout->piece_count; ++i) {
        int socket = phase->pieces[i].socket;
        bool active = !locked && selected_piece == i;
        bool dragging = phase->dragging && phase->drag_piece == i;
        Rect slot = inventory_card(phase, i);
        const PieceLayout *piece = &phase->layout->pieces[i];
        Vec2 pointer = {floor(view->pointer_position.x), floor(view->pointer_position.y)};
        bool hover = !locked && !phase->dragging && view->pointer_valid && point_in_rect(pointer, slot);
        ALLEGRO_COLOR rim = active || dragging || hover ? cyan : border;
        ALLEGRO_COLOR fill = active || hover ? al_map_rgb(26, 59, 77) : al_map_rgb(25, 40, 56);
        if (dragging) fill = al_map_rgb(19, 44, 59);
        if (locked) fill = al_map_rgb(20, 29, 41);
        fill_rect(slot, fill);
        border_rect(slot, rim);
        if (active || dragging)
            fill_rect((Rect){slot.left, slot.top + 6, slot.left + 3, slot.bottom - 6}, cyan);
        const char *name = piece->type == PIECE_MIRROR ? "ESPELHO" :
            piece->lens_geometry.curvature_radius > 0 ? "LENTE CONVERGENTE" : "LENTE DIVERGENTE";
        al_draw_textf(fonts->body, locked ? muted : text, slot.left + 16, slot.top + 3, 0,
                      "%s %d", name, i + 1);
        char state[72];
        const char *selection = active ? "  ·  Selecionada" : "";
        if (dragging) snprintf(state, sizeof state, "Em arraste");
        else if (socket >= 0)
            snprintf(state, sizeof state, "Encaixe %d%s", socket + 1, locked ? "  ·  Bloqueada" : selection);
        else
            snprintf(state, sizeof state, "%s%s", locked ? "Bloqueada" : "Disponível", selection);
        al_draw_text(small, active ? cyan : muted, slot.left + 16, slot.top + 25, 0, state);
        if (!dragging)
            draw_piece_icon(piece, slot.right - 55, (slot.top + slot.bottom) / 2.0f, locked ? muted : text);
        if (!locked && socket < 0 && !dragging) {
            for (int dot = 0; dot < 3; ++dot) {
                double y = slot.top + 14 + dot * 6;
                fill_rect((Rect){slot.right - 17, y, slot.right - 14, y + 2}, muted);
            }
        }
    }
}

static void draw_header(const Game *game, const UiFonts *fonts)
{
    ALLEGRO_COLOR text = al_map_rgb(233, 242, 250);
    ALLEGRO_COLOR muted = al_map_rgb(163, 185, 204);
    ALLEGRO_COLOR cyan = al_map_rgb(134, 220, 255);
    fill_rect((Rect){0, 0, LOGICAL_WIDTH, HEADER_HEIGHT}, al_map_rgb(20, 32, 46));
    al_draw_text(fonts->title, cyan, 30, 12, 0, "BANCADA DE ÓTICA");
    al_draw_text(fonts->body, text, 275, 5, 0, game->phase.layout->title);
    al_draw_text(fonts->body, text, 275, 10 + al_get_font_line_height(fonts->body),
                 0, game->phase.layout->objective);
    al_draw_textf(fonts->auxiliary, muted, LOGICAL_WIDTH - 30, 6, ALLEGRO_ALIGN_RIGHT,
                  "PONTOS %d   ·   RECORDE %d", game->score, game->record);
    fill_rect((Rect){0, HEADER_HEIGHT, LOGICAL_WIDTH, HEADER_HEIGHT + 1},
              al_map_rgb(60, 85, 109));
}

ScientistState view_scientist_state(const Game *game)
{
    if (game->result_presenting && game->result_ticks_remaining > EXPERIMENT_RESULT_TICKS)
        return SCIENTIST_THINKING;
    if (game->phase.experiment_active) {
        if (phase_goal_met(&game->phase)) return SCIENTIST_CELEBRATING;
        if (game->last_test_failed) return SCIENTIST_FRUSTRATED;
        return SCIENTIST_THINKING;
    }
    if (game->last_test_failed) return SCIENTIST_FRUSTRATED;
    if (game->phase.dragging || game->phase.selected_piece >= 0)
        return SCIENTIST_THINKING;
    return SCIENTIST_IDLE;
}

const char *view_scientist_message(const Game *game)
{
    const EducationalGuide *guide = &game->phase.layout->guide;
    int reflections = game->phase.ray_beams[0].reflection_count;
    if (game->result_presenting && game->result_ticks_remaining > EXPERIMENT_RESULT_TICKS)
        return guide->testing;
    if (game->last_test_failed) {
        if (game->phase_index == 1 && reflections == 1)
            return "A luz chegou a um espelho: 1 de 2 reflexões. Para onde o raio segue depois dele?";
        if (game->phase_index == 1 && reflections >= 2)
            return "A luz passou pelos dois espelhos. Observe o último trecho: ele chega ao sensor?";
        return guide->error;
    }
    if (game->result_presenting) return guide->success;
    if (game->phase_index == 1 && reflections >= 2)
        return "Duas reflexões! Agora acompanhe o raio que sai do segundo espelho. Onde ele termina?";
    if (game->phase_index == 1 && reflections == 1)
        return "Já temos 1 de 2 reflexões. Observe o raio que sai do primeiro espelho. Ele encontra o segundo?";
    return guide->assembly;
}

static void draw_phase_markers(const ALLEGRO_FONT *font, Rect bounds, int completed, int current)
{
    float width = (float)(bounds.right - bounds.left - (PHASE_COUNT - 1) * 6) / PHASE_COUNT;
    float y = (float)(bounds.top + bounds.bottom) / 2;
    for (int i = 0; i < PHASE_COUNT; ++i) {
        float x = (float)bounds.left + i * (width + 6);
        Rect item = {x, bounds.top, x + width, bounds.bottom};
        bool done = i < completed;
        bool now = i == current;
        ALLEGRO_COLOR ink = done ? al_map_rgb(152, 232, 200) : now ? al_map_rgb(16, 35, 51)
                                                                  : al_map_rgb(166, 190, 208);
        fill_rect(item, done ? al_map_rgb(29, 65, 62) : now ? al_map_rgb(134, 220, 255)
                                                          : al_map_rgb(23, 36, 49));
        border_rect(item, done || now ? al_map_rgb(110, 182, 190) : al_map_rgb(62, 86, 109));
        char label[12];
        snprintf(label, sizeof label, "%d", i + 1);
        view_draw_centered_text(font, ink, label, x + width / 2 - (done ? 8 : 0), y);
        if (done) {
            float check_x = x + width / 2 + 2;
            al_draw_line(check_x, y, check_x + 3, y + 3, ink, 1.5f);
            al_draw_line(check_x + 3, y + 3, check_x + 9, y - 4, ink, 1.5f);
        }
    }
}

static void draw_attempts(const Game *game, const ALLEGRO_FONT *font, float x, float y, float right)
{
    ALLEGRO_COLOR text = al_map_rgb(187, 207, 222);
    for (int i = 0; i < ATTEMPTS_PER_PHASE; ++i) {
        float left = x + i * 19;
        bool ready = i < game->attempts;
        ALLEGRO_COLOR rim = ready ? al_map_rgb(146, 229, 248) : al_map_rgb(97, 118, 137);
        border_rect((Rect){left + 3, y, left + 9, y + 3}, rim);
        border_rect((Rect){left, y + 3, left + 12, y + 12}, rim);
        if (ready)
            fill_rect((Rect){left + 2, y + 7, left + 10, y + 10}, rim);
        else
            al_draw_line(left + 2, y + 10, left + 10, y + 5, rim, 1.0f);
    }
    al_draw_textf(font, text, right, y - 2, ALLEGRO_ALIGN_RIGHT, "%d %s",
                  game->attempts, game->attempts == 1 ? "tentativa restante" : "tentativas restantes");
}

static void draw_progress(const Game *game, const UiFonts *fonts, ALLEGRO_COLOR cyan)
{
    float left = PANEL_LEFT + PANEL_PADDING;
    float right = PANEL_RIGHT - PANEL_PADDING;
    al_draw_textf(fonts->auxiliary, cyan, left, 323, 0, "FASE %d DE %d",
                  game->phase_index + 1, PHASE_COUNT);
    draw_phase_markers(fonts->auxiliary, (Rect){left, 341, right, 362},
                       game->phase_index, game->phase_index);
    draw_attempts(game, fonts->auxiliary, left, 368, right);
}

void view_format_decimal(char *buffer, size_t size, double value, int decimals)
{
    (void)snprintf(buffer, size, "%.*f", decimals, value);
    for (char *digit = buffer; *digit; ++digit) {
        if (*digit == '.') {
            *digit = ',';
            break;
        }
    }
}

static void draw_power_bar(float x, float y, float width, double power, double minimum,
                           ALLEGRO_COLOR color, ALLEGRO_COLOR border)
{
    float fill_width = (float)(fmin(1.0, fmax(0.0, power)) * width);
    float threshold_x = x + (float)(fmin(1.0, fmax(0.0, minimum)) * width);
    fill_rect((Rect){x, y, x + width, y + 4}, al_map_rgb(14, 23, 34));
    border_rect((Rect){x, y, x + width, y + 4}, border);
    if (fill_width > 0.0f)
        fill_rect((Rect){x, y, x + fill_width, y + 4}, color);
    fill_rect((Rect){threshold_x - 1.0f, y - 2.0f, threshold_x + 1.0f, y + 6.0f},
              al_map_rgb(255, 225, 135));
    if (power > 1.0)
        al_draw_filled_triangle(x + width - 7.0f, y - 2.0f, x + width, y + 2.0f,
                                x + width - 7.0f, y + 6.0f, color);
}

static void draw_sensor_reading(const Phase *phase, int index, float x, float y,
                                float width, const ALLEGRO_FONT *font, double scale,
                                ALLEGRO_COLOR text, ALLEGRO_COLOR selected, ALLEGRO_COLOR border)
{
    bool confirmed = phase->experiment_active;
    double power = confirmed ? phase->received[index] : phase->predicted_received[index];
    int rays = confirmed ? phase->received_ray_hits[index] : phase->predicted_ray_hits[index];
    double minimum = phase->layout->targets[index].minimum_power;
    char percent[24], threshold[24], name[24];
    double reference = phase->layout->emitter.power;
    view_format_decimal(percent, sizeof percent, 100 * power / reference, 1);
    view_format_decimal(threshold, sizeof threshold, 100 * minimum / reference, 0);
    if (phase->layout->simulated_wick) snprintf(name, sizeof name, "Vela");
    else snprintf(name, sizeof name, "Sensor %d", index + 1);
    al_draw_textf(font, text, x, y, 0, "%s: %s%%  ·  mínimo %s%%", name, percent, threshold);
    al_draw_textf(font, text, x + width, y, ALLEGRO_ALIGN_RIGHT, "%d %s",
                  rays, rays == 1 ? "raio" : "raios");
    ALLEGRO_COLOR color = selected;
    if (confirmed) {
        bool lit = phase_sensor_lit(phase, index);
        color = lit ? al_map_rgb(145, 222, 169) : al_map_rgb(255, 160, 145);
        al_draw_text(font, color, x, y + al_get_font_line_height(font), 0,
                     lit ? "SUFICIENTE" : "INSUFICIENTE");
    }
    draw_power_bar(x, y + (confirmed ? 2 : 1) * al_get_font_line_height(font) + 3,
                   width, power / scale, minimum / scale, color, border);
}

static void draw_scientist_portrait(const Game *game, const SceneView *view)
{
    al_draw_scaled_bitmap(view->scientist_sheet,
                          (float)(view->frame * SCIENTIST_SIZE),
                          (float)(view_scientist_state(game) * SCIENTIST_SIZE),
                          SCIENTIST_SIZE, SCIENTIST_SIZE,
                          PANEL_LEFT + PANEL_PADDING + 2, 116, 84, 84, 0);
}

static void draw_playing_sidebar(const Game *game, const SceneView *view, const UiFonts *fonts,
                                 ALLEGRO_COLOR text, ALLEGRO_COLOR muted,
                                 ALLEGRO_COLOR selected, ALLEGRO_COLOR border)
{
    const Phase *phase = &game->phase;
    const ALLEGRO_FONT *body = fonts->body;
    const ALLEGRO_FONT *small = fonts->auxiliary;
    const ALLEGRO_FONT *instrument = fonts->auxiliary;
    Rect panel = {PANEL_LEFT, HEADER_HEIGHT + 8, PANEL_RIGHT, INVENTORY_BAR_BOTTOM};
    Rect dialogue = {PANEL_LEFT + PANEL_PADDING, 80, PANEL_RIGHT - PANEL_PADDING, 319};
    float dialogue_text_x = (float)dialogue.left + 94;

    fill_rect(panel, al_map_rgb(20, 32, 46));
    border_rect(panel, border);
    fill_rect(dialogue, al_map_rgb(25, 40, 56));
    border_rect(dialogue, border);
    draw_scientist_portrait(game, view);
    al_draw_text(fonts->title, selected, dialogue_text_x, dialogue.top + 12, 0,
                 "CIENTISTA");
    al_draw_multiline_text(body, text, dialogue_text_x, dialogue.top + 14 + al_get_font_line_height(fonts->title),
                           dialogue.right - dialogue_text_x - 10, al_get_font_line_height(body) + 1, 0,
                           view_scientist_message(game));

    draw_progress(game, fonts, selected);

    Rect optics = {PANEL_LEFT + PANEL_PADDING, 383, PANEL_RIGHT - PANEL_PADDING, TEST_BUTTON_TOP - 10};
    float left = optics.left + 10;
    float content_width = optics.right - optics.left - 20;
    const Beam *first_reflection_beam = NULL;
    draw_instrument_panel(view, optics, al_map_rgb(25, 40, 56), border);
    float top = optics.top + 8;
    al_draw_text(fonts->title, selected, left, top, 0, "POTÊNCIA DA LUZ");
    top += al_get_font_line_height(fonts->title) + 4;
    if (phase->experiment_active && phase->layout->target_count > 1) {
        int lit = 0;
        for (int i = 0; i < phase->layout->target_count; ++i)
            if (phase_sensor_lit(phase, i)) ++lit;
        al_draw_textf(small, selected, left, top, 0, "RESULTADO DO TESTE  ·  %d/%d sensores",
                      lit, phase->layout->target_count);
    } else {
        al_draw_text(small, selected, left, top, 0,
                     phase->experiment_active ? "RESULTADO DO TESTE" : "PREVISÃO DA MONTAGEM");
    }
    int line_height = al_get_font_line_height(small);
    top += line_height + 4;
    al_draw_textf(small, text, left, top, 0, "Laser: 100%% da potência  ·  %d %s",
                  phase->ray_count, phase->ray_count == 1 ? "raio" : "raios");
    /* Mesma escala absoluta para todos os sensores, inclusive na comparação entre montagens. */
    double reference = phase->layout->emitter.power;
    double scale = phase->layout->target_count > 1 ? reference * 0.20 : reference;
    top += line_height + 2;
    al_draw_textf(small, muted, left, top, 0, "Escala: 0 a %.0f%% da emissão  ·  traço = mínimo",
                  100 * scale / reference);
    top += line_height + 8;
    for (int i = 0; i < phase->layout->target_count; ++i) {
        draw_sensor_reading(phase, i, left, top, content_width, instrument, scale,
                            text, selected, border);
        top += (phase->experiment_active ? 2 : 1) * line_height + 14;
    }
    for (int ray = 0; ray < phase->ray_count; ++ray) {
        if (phase->ray_beams[ray].reflection_count > 0) {
            first_reflection_beam = &phase->ray_beams[ray];
            break;
        }
    }

    if (phase->layout->target_count == 1) {
        if (game->phase_index == 0) {
            if (first_reflection_beam) {
                const Reflection *reflection = &first_reflection_beam->reflections[0];
                char incidence[24];
                char reflection_angle[24];
                char line[96];
                view_format_decimal(incidence, sizeof incidence, reflection->incidence_deg, 1);
                view_format_decimal(reflection_angle, sizeof reflection_angle,
                               reflection->reflection_deg, 1);
                (void)snprintf(line, sizeof line, "Incidência %s° · reflexão %s°",
                               incidence, reflection_angle);
                al_draw_text(small, text, left, top + 2, 0, line);
                al_draw_text(small, muted, left, top + line_height + 6, 0,
                             "A normal forma 90° com o espelho.");
            } else {
                al_draw_text(small, muted, left, top + 2, 0,
                             "A normal é perpendicular ao espelho.");
            }
        } else if (game->phase_index == 1) {
            int reflections = first_reflection_beam ? first_reflection_beam->reflection_count : 0;
            char line[96];
            (void)snprintf(line, sizeof line, "REFLEXÕES REALIZADAS: %d", reflections);
            al_draw_text(small, text, left, top + 2, 0, line);
            if (first_reflection_beam) {
                int shown = first_reflection_beam->reflection_count < 2
                    ? first_reflection_beam->reflection_count : 2;
                for (int i = 0; i < shown; ++i) {
                    const Reflection *reflection = &first_reflection_beam->reflections[i];
                    char incidence[24];
                    char reflected[24];
                    char detail[96];
                    view_format_decimal(incidence, sizeof incidence, reflection->incidence_deg, 1);
                    view_format_decimal(reflected, sizeof reflected, reflection->reflection_deg, 1);
                    (void)snprintf(detail, sizeof detail, "%dª reflexão: incidência %s° · reflexão %s°",
                                   i + 1, incidence, reflected);
                    al_draw_text(small, muted, left, top + (i + 1) * (line_height + 3) + 2, 0, detail);
                }
            }
        }
    }
}

static void draw_board_label(const ALLEGRO_FONT *font, ALLEGRO_COLOR color,
                             double center_x, double top, const char *label)
{
    int x, y, width, height;
    al_get_text_dimensions(font, label, &x, &y, &width, &height);
    double left = center_x - width / 2.0;
    fill_rect((Rect){left - 2, top - 1, left + width + 2, top + height + 1},
              al_map_rgb(25, 40, 56));
    al_draw_text(font, color, left - x, top - y, 0, label);
}

static void draw_lamp(Vec2 position, bool lit, int frame)
{
    float x = (float)position.x;
    float y = (float)position.y;
    ALLEGRO_COLOR glass = lit ? al_map_rgb(255, 222, 130) : al_map_rgb(45, 59, 76);
    ALLEGRO_COLOR rim = lit ? al_map_rgb(244, 179, 95) : al_map_rgb(132, 160, 181);
    if (lit) {
        float pulse = (float[]){0, 1, 2, 1}[frame];
        al_draw_filled_circle(x, y - 4, 17 + pulse, al_premul_rgba(232, 167, 88, 78));
    }
    al_draw_filled_circle(x, y - 4, 13, glass);
    al_draw_circle(x, y - 4, 13, rim, 1.5f);
    fill_rect((Rect){x - 6, y + 4, x + 6, y + 11}, glass);
    al_draw_arc(x, y - 4, 9, -2.8f, 0.9f,
                lit ? al_map_rgb(255, 244, 205) : al_map_rgb(109, 138, 162), 1.5f);
    al_draw_line(x - 4, y - 3, x + 4, y - 3,
                 lit ? al_map_rgb(255, 247, 215) : al_map_rgb(103, 127, 150), 1.0f);
    Rect socket = {x - 9, y + 9, x + 9, y + 19};
    fill_rect(socket, al_map_rgb(36, 50, 66));
    border_rect(socket, al_map_rgb(114, 143, 167));
    for (int row = 0; row < 2; ++row)
        fill_rect((Rect){x - 7, y + 11 + row * 4, x + 7, y + 13 + row * 4},
                  al_map_rgb(75, 102, 126));
    fill_rect((Rect){x - 5, y + 20, x + 5, y + 22}, al_map_rgb(62, 83, 104));
}

static void draw_board(const Game *game, const UiFonts *fonts, const SceneView *view)
{
    const Phase *phase = &game->phase;
    const PhaseLayout *layout = phase->layout;
    Vec2 emitter = layout->emitter.origin;
    ALLEGRO_COLOR text = al_map_rgb(233, 242, 250);
    ALLEGRO_COLOR muted = al_map_rgb(163, 185, 204);
    ALLEGRO_COLOR border = al_map_rgb(60, 85, 109);
    ALLEGRO_COLOR selected = al_map_rgb(134, 220, 255);
    ALLEGRO_COLOR laser = al_map_rgb(255, 96, 91);
    ViewTransform board_transform = view_board_transform();
    ALLEGRO_TRANSFORM previous = *al_get_current_transform();
    ALLEGRO_TRANSFORM board;

    Vec2 board_point = {0};
    Vec2 pointer = {floor(view->pointer_position.x), floor(view->pointer_position.y)};
    bool drag_on_board = phase->dragging && view->pointer_valid &&
        view_screen_to_board_area(pointer, &board_point);
    int drag_target = drag_on_board ? phase_drag_target(phase, board_point) : -1;
    bool drag_icon = phase->dragging &&
        (phase->pieces[phase->drag_piece].socket < 0 || !drag_on_board);
    draw_header(game, fonts);
    al_build_transform(&board, board_transform.offset_x, board_transform.offset_y,
                       board_transform.scale, board_transform.scale, 0);
    al_compose_transform(&board, &previous);
    al_use_transform(&board);

    view_draw_workbench(layout->board);
    view_draw_barrier(view, layout->barrier, muted);
    al_draw_text(fonts->auxiliary, muted, (float)layout->barrier.left,
                 (float)layout->barrier.bottom + 9, ALLEGRO_ALIGN_CENTRE, "DIVISÓRIA");

    for (int ray = 0; ray < phase->ray_count; ++ray) {
        const Beam *beam = &phase->ray_beams[ray];
        for (int i = 0; i < beam->segment_count; ++i) {
            if (phase->experiment_active)
                draw_segment(beam->segments[i], phase->ray_count > 1 ? al_map_rgb(204, 115, 110) : laser,
                             phase->ray_count > 1 ? 0 : 1.5f);
            else
                draw_dashed_segment(beam->segments[i], phase->ray_count > 1
                    ? al_map_rgb(210, 133, 130) : al_map_rgb(255, 117, 108),
                    phase->ray_count > 1 ? 0.85f : 1.25f, (ray * 7) % 12);
        }
        if (view->guides) view_draw_beam_guides(beam);
    }
    if (view->guides && (game->phase_index == 2 || game->phase_index == 3) &&
        phase->pieces[0].socket >= 0 && !drag_icon) {
        OpticalLens lens = phase_piece_lens(phase, 0);
        view_draw_lens_focus_guide(&lens, (Vec2){layout->emitter.direction.x,
                                            layout->emitter.direction.y},
                              layout->board, fonts->auxiliary);
    }

    double socket_radius = layout->socket_radius - (layout->simulated_wick ? 2.0 : 0.0);
    double label_offset = socket_radius + 9;
    if (layout->pieces[0].type == PIECE_LENS)
        label_offset = layout->pieces[0].lens_geometry.half_aperture + 9;
    for (int i = 0; i < layout->socket_count; ++i) {
        Vec2 socket = layout->sockets[i];
        bool occupied = false;
        for (int piece = 0; piece < layout->piece_count; ++piece) {
            if (phase->pieces[piece].socket == i &&
                !(phase->dragging && phase->drag_piece == piece)) occupied = true;
        }
        bool available = phase_socket_accepts_drag(phase, i);
        bool targeted = drag_target == i;
        bool flash = !phase->dragging && !game->result_presenting &&
            view->placement_ticks > 0 && view->placed_socket == i;
        float x = (float)socket.x;
        float y = (float)socket.y;
        float radius = (float)socket_radius;
        ALLEGRO_COLOR socket_color = occupied ? al_map_rgb(84, 121, 145) : selected;
        if (available) {
            float outer = targeted ? radius + 5 : radius;
            socket_color = targeted ? al_map_rgb(192, 245, 255) : selected;
            al_draw_filled_circle(x, y, outer, targeted ? al_premul_rgba(86, 204, 247, 92)
                                                       : al_premul_rgba(62, 161, 203, 45));
            if (targeted) al_draw_circle(x, y, outer, socket_color, 1.5f);
        }
        if (flash) {
            int age = 3 - view->placement_ticks;
            al_draw_circle(x, y, radius + 4 + age * 3,
                           al_premul_rgba(144, 231, 255, 210 - age * 58), 2.0f);
        }
        al_draw_circle(x, y, radius, socket_color, targeted ? 3.0f : occupied ? 1.5f : 2.0f);
        if (!occupied)
            al_draw_circle(x, y, radius - 4, targeted ? socket_color : al_map_rgb(65, 103, 128), 1.0f);
        else if (phase->dragging)
            al_draw_line(x - 6, y + 6, x + 6, y - 6, socket_color, 1.5f);
        char number[12];
        snprintf(number, sizeof number, "%d", i + 1);
        draw_board_label(fonts->auxiliary, muted, socket.x, socket.y + label_offset, number);
    }

    view_draw_emitter(view, emitter, layout->emitter.direction, layout->ray_width, muted, laser);
    if (layout->simulated_wick) {
        draw_board_label(fonts->auxiliary, text, emitter.x - 18,
                         emitter.y - layout->ray_width / 2 - 24, "FEIXE LARGO");
    } else {
        draw_board_label(fonts->auxiliary, text, emitter.x - 20,
                         emitter.y - fmax(14, layout->ray_width / 2 + 5) - 14, "LASER");
    }
    for (int i = 0; i < layout->target_count; ++i) {
        const PhaseTarget *target = &layout->targets[i];
        Vec2 sensor_center = {(target->sensor.start.x + target->sensor.end.x) / 2.0,
                              (target->sensor.start.y + target->sensor.end.y) / 2.0};
        Vec2 lamp = target->lamp;
        bool sensor_lit = phase_sensor_lit(phase, i);
        ALLEGRO_COLOR signal = sensor_lit ? al_map_rgb(255, 222, 130) : muted;
        if (layout->simulated_wick) {
            ALLEGRO_COLOR wax = al_map_rgb(232, 218, 183);
            ALLEGRO_COLOR wick = al_map_rgb(118, 83, 54);
            double half_gap = 9.0;
            draw_segment((Segment){target->sensor.start,
                                   {sensor_center.x - half_gap, sensor_center.y}}, signal, 4.0f);
            draw_segment((Segment){{sensor_center.x + half_gap, sensor_center.y},
                                   target->sensor.end}, signal, 4.0f);
            fill_rect((Rect){sensor_center.x - 7, sensor_center.y + 6,
                             sensor_center.x + 7, sensor_center.y + 29}, wax);
            al_draw_filled_ellipse((float)sensor_center.x, (float)sensor_center.y + 6,
                                   7.0f, 3.0f, al_map_rgb(250, 239, 213));
            al_draw_line((float)(sensor_center.x - 7), (float)sensor_center.y + 10,
                         (float)(sensor_center.x - 7), (float)sensor_center.y + 27,
                         al_map_rgb(185, 163, 126), 1.0f);
            al_draw_line((float)(sensor_center.x + 7), (float)sensor_center.y + 10,
                         (float)(sensor_center.x + 7), (float)sensor_center.y + 27,
                         al_map_rgb(185, 163, 126), 1.0f);
            draw_segment((Segment){{sensor_center.x, sensor_center.y + 4},
                                   {sensor_center.x, sensor_center.y}}, wick, 2.0f);
            draw_segment((Segment){{sensor_center.x - 10, sensor_center.y + 29},
                                   {sensor_center.x + 10, sensor_center.y + 29}}, wick, 2.0f);
            if (sensor_lit) {
                float pulse = (float[]){0, 2, 3, 1}[view->frame];
                al_draw_filled_ellipse(sensor_center.x, sensor_center.y - 14, 11 + pulse,
                                       16 + pulse, al_map_rgb(122, 73, 48));
                al_draw_filled_ellipse((float)sensor_center.x, (float)sensor_center.y - 10,
                                       5.0f, 8.0f, al_map_rgb(255, 104, 35));
                al_draw_filled_triangle((float)sensor_center.x, (float)sensor_center.y - 26 - pulse,
                                        (float)sensor_center.x - 5, (float)sensor_center.y - 7,
                                        (float)sensor_center.x + 5, (float)sensor_center.y - 7,
                                        al_map_rgb(255, 104, 35));
                al_draw_filled_ellipse((float)sensor_center.x, (float)sensor_center.y - 10,
                                       3.0f, 6.0f, al_map_rgb(255, 222, 130));
            }
            draw_board_label(fonts->auxiliary, signal, sensor_center.x, sensor_center.y + 39, "VELA");
        } else {
            bool multiple = layout->target_count > 1;
            draw_segment((Segment){{sensor_center.x + 6, sensor_center.y},
                                   {lamp.x - 9, lamp.y + 14}}, border, 2.0f);
            view_draw_sensor_display(view, (Vec2){sensor_center.x + 18, sensor_center.y}, sensor_lit);
            if (multiple) {
                draw_segment(target->sensor, signal, 6.0f);
                char name[12];
                snprintf(name, sizeof name, "S%d", i + 1);
                draw_board_label(fonts->auxiliary, text, sensor_center.x - 20, sensor_center.y - 13, name);
            } else {
                draw_segment(target->sensor, signal, 8.0f);
                al_draw_textf(fonts->auxiliary, text, (float)sensor_center.x,
                              (float)sensor_center.y + 10, ALLEGRO_ALIGN_CENTRE, "S%d", i + 1);
            }
            draw_lamp(lamp, sensor_lit, view->frame);
            if (multiple) {
                char name[12];
                snprintf(name, sizeof name, "L%d", i + 1);
                draw_board_label(fonts->auxiliary, signal, lamp.x + 33, lamp.y - 5, name);
            } else
                al_draw_textf(fonts->auxiliary, signal, (float)lamp.x, (float)lamp.y + 28,
                              ALLEGRO_ALIGN_CENTRE, "LÂMPADA %d", i + 1);
        }
    }

    for (int i = 0; i < layout->piece_count; ++i) {
        if (phase->pieces[i].socket < 0 ||
            (drag_icon && phase->drag_piece == i)) continue;
        PieceType type = layout->pieces[i].type;
        ALLEGRO_COLOR piece_color = phase->selected_piece == i ? selected : text;
        if (type == PIECE_LENS) {
            OpticalLens lens = phase_piece_lens(phase, i);
            view_draw_optical_lens(&lens, piece_color);
        } else {
            view_draw_mirror(phase_piece_segment(phase, i), piece_color);
        }
    }
    if (view->guides && game->phase_index == 0 && phase->pieces[0].socket >= 0 && !drag_icon)
        draw_mirror_normal(phase, 0, fonts->auxiliary);
    al_use_transform(&previous);
    static const char *const guide_tips[] = {
        "G mostra ou oculta a normal, a linha que forma 90° com o espelho.",
        "G mostra ou oculta as normais. Compare os ângulos em cada espelho.",
        "G mostra ou oculta o foco, onde os raios paralelos se encontram.",
        "G mostra ou oculta o foco virtual, de onde os raios parecem vir."
    };
    al_draw_text(fonts->body, muted, BOARD_VIEW_LEFT, 575, 0, guide_tips[game->phase_index]);
    if (layout->pieces[0].type == PIECE_LENS) {
        double focal = optics_lens_focal_length(layout->pieces[0].lens_geometry.curvature_radius);
        al_draw_textf(fonts->body, text, BOARD_VIEW_LEFT, 550, 0,
            "Distância da lente ao foco %s: %.0f unidades da simulação.",
            focal < 0 ? "virtual" : "real", fabs(focal));
    }
    draw_playing_sidebar(game, view, fonts, text, muted, selected, border);
    draw_inventory(game, fonts, view, muted, text, selected, border);
    if (drag_icon && view->pointer_valid)
        draw_piece_icon(&layout->pieces[phase->drag_piece], view->pointer_position.x,
                        view->pointer_position.y, selected);
}

/* Miniaturas do mesmo espelho, do encaixe e dos dois estados do feixe. */
static void draw_step_picture(int step, float x, float y, const UiFonts *fonts, const SceneView *view,
                              ALLEGRO_COLOR cyan, ALLEGRO_COLOR light)
{
    ALLEGRO_COLOR ray = al_map_rgb(253, 133, 121);
    if (step == 0) {
        border_rect((Rect){x - 57, y + 2, x - 18, y + 32}, cyan);
        al_draw_line(x - 49, y + 23, x - 26, y + 11, light, 3);
        al_draw_circle(x + 35, y - 13, 17, cyan, 2);
        al_draw_line(x - 15, y + 9, x + 11, y - 5, light, 2);
        al_draw_filled_triangle(x + 15, y - 8, x + 6, y - 7, x + 10, y, light);
        if (view->art_sheet)
            al_draw_scaled_bitmap(view->art_sheet, 16, 16, 16, 16, x - 54, y - 33, 32, 32, 0);
    } else if (step == 1) {
        al_draw_circle(x, y - 7, 20, cyan, 1);
        al_draw_line(x - 19, y + 8, x + 19, y - 22, light, 3);
        al_draw_arc(x, y - 7, 29, -2.8f, 1.9f, cyan, 2);
        al_draw_filled_triangle(x + 22, y - 26, x + 12, y - 29, x + 20, y - 36, cyan);
        view_draw_centered_text(fonts->body, light, "Q   /   E", x, y + 31);
    } else {
        Segment incoming = {{x - 55, y + 18}, {x - 4, y + 18}};
        Segment outgoing = {incoming.end, {x + 34, y - 20}};
        if (step == 2) {
            draw_dashed_segment(incoming, ray, 2, 0);
            draw_dashed_segment(outgoing, ray, 2, 0);
        } else {
            draw_segment(incoming, ray, 2);
            draw_segment(outgoing, ray, 2);
        }
        al_draw_line(x - 18, y + 24, x + 10, y + 12, light, 3);
        if (step == 3) {
            al_draw_filled_circle(x + 39, y - 25, 9, al_map_rgb(255, 217, 129));
            al_draw_circle(x + 39, y - 25, 14, light, 1);
        }
    }
}

static void draw_instructions(const UiFonts *fonts, const SceneView *view, ALLEGRO_COLOR cyan,
                              ALLEGRO_COLOR text, ALLEGRO_COLOR muted)
{
    static const char *const titles[] = {"1. Posicione as peças", "2. Ajuste a direção",
        "3. Observe a previsão", "4. Teste o experimento"};
    static const char *const steps[] = {
        "Arraste uma peça do inventário até um dos encaixes da bancada.",
        "Selecione uma peça e use Q ou E para girá-la.",
        "As linhas tracejadas mostram o caminho previsto da luz. Ajuste as peças livremente.",
        "Quando encontrar uma possível solução, confirme o experimento e observe o resultado."
    };
    int line = al_get_font_line_height(fonts->body) + 3;
    view_draw_centered_text(fonts->title, cyan, "Como trabalhar na bancada", 640, 49);
    view_draw_centered_text(fonts->body, text,
        "Você é meu assistente de laboratório. Vamos descobrir juntos como guiar a luz?", 640, 87);
    for (int i = 0; i < 4; ++i) {
        float left = 86 + (i % 2) * 562;
        float top = 121 + (i / 2) * 145;
        Rect card = {left, top, left + 546, top + 130};
        fill_rect(card, al_map_rgb(25, 40, 56));
        draw_step_picture(i, left + 74, top + 63, fonts, view, cyan, text);
        al_draw_text(fonts->title, cyan, left + 148, top + 13, 0, titles[i]);
        al_draw_multiline_text(fonts->body, text, left + 148,
            top + 20 + al_get_font_line_height(fonts->title), 378, line, 0, steps[i]);
    }
    al_draw_text(fonts->title, cyan, 100, 417, 0, "Três tentativas por fase");
    al_draw_text(fonts->body, text, 100, 424 + al_get_font_line_height(fonts->title), 0,
        "Você pode ajustar as peças quantas vezes quiser. Só perde uma tentativa quando testa uma montagem e ela não funciona.");
    al_draw_text(fonts->auxiliary, muted, 100, 478, 0,
        "Ao concluir a fase, você ganha 100 pontos e mais 25 por tentativa restante.");
    al_draw_text(fonts->body, muted, 100, 502, 0, "Outros controles");
    al_draw_text(fonts->body, text, 100, 502 + line, 0,
        "G mostra ou oculta os guias na bancada.     M liga ou desliga o som.     F9 abre ou fecha o laboratório livre.     Esc sai do jogo.");
    al_draw_text(fonts->auxiliary, muted, 100, 508 + 2 * line, 0,
        "Para posicionar sem arrastar, clique na peça e depois no encaixe.");
}

static void draw_screen(const Game *game, const UiFonts *fonts, const SceneView *view)
{
    ALLEGRO_COLOR cyan = al_map_rgb(134, 220, 255);
    ALLEGRO_COLOR text = al_map_rgb(233, 242, 250);
    ALLEGRO_COLOR muted = al_map_rgb(163, 185, 204);
    ALLEGRO_COLOR border = al_map_rgb(60, 85, 109);
    const Rect panel = {280, 100, 1000, 650};
    char label[96];
    float line = (float)al_get_font_line_height(fonts->body) + 6;

    if (game->screen == SCREEN_INSTRUCTIONS) {
        draw_instructions(fonts, view, cyan, text, muted);
        return;
    }
    draw_instrument_panel(view, panel, al_map_rgb(19, 30, 44), border);
    fill_rect((Rect){560, 100, 720, 102}, cyan);
    switch (game->screen) {
    case SCREEN_MENU:
        view_draw_centered_text(fonts->title, cyan, "BANCADA DE ÓTICA", 640, 153);
        view_draw_centered_multiline_text(fonts->body, text, (Rect){340, 195, 940, 278}, line,
            "Descubra como controlar a luz! Utilize espelhos e lentes para resolver experimentos, superar obstáculos e aprender os princípios da óptica na prática.");
        snprintf(label, sizeof label, "RECORDE %d", game->record);
        view_draw_centered_text(fonts->title, text, label, 640, 523);
        view_draw_centered_text(fonts->auxiliary, muted,
                                 "F9  Laboratório livre     ·     M  Som", 640, 610);
        break;
    case SCREEN_PHASE_COMPLETE:
        view_draw_centered_text(fonts->title, cyan, "EXPERIMENTO CONCLUÍDO", 640, 153);
        snprintf(label, sizeof label, "+%d pontos", game->phase_points);
        draw_instrument_panel(view, (Rect){522, 178, 758, 228}, al_map_rgb(27, 65, 82), border);
        view_draw_centered_text(fonts->title, text, label, 640, 203);
        view_draw_centered_text(fonts->auxiliary, cyan, "O QUE APRENDEMOS", 640, 249);
        view_draw_centered_multiline_text(fonts->body, text, (Rect){340, 263, 940, 327}, line,
                                          game->phase.layout->explanation);
        snprintf(label, sizeof label, "%d de %d experimentos  ·  %d pontos na campanha",
                 game->phase_index + 1, PHASE_COUNT, game->score);
        view_draw_centered_text(fonts->auxiliary, muted, label, 640, 349);
        draw_phase_markers(fonts->auxiliary, (Rect){480, 366, 800, 391}, game->phase_index + 1, -1);
        break;
    case SCREEN_GAME_OVER:
        view_draw_centered_text(fonts->title, al_map_rgb(255, 181, 156), "FIM DE JOGO", 640, 153);
        view_draw_centered_multiline_text(fonts->body, text, (Rect){340, 195, 940, 258}, line,
            "Você usou as três tentativas desta fase. Volte à bancada para experimentar outro caminho.");
        draw_attempts(game, fonts->auxiliary, 515, 278, 765);
        snprintf(label, sizeof label, "FASE %d  ·  %d PONTOS  ·  RECORDE %d",
                 game->phase_index + 1, game->score, game->record);
        view_draw_centered_text(fonts->body, muted, label, 640, 334);
        break;
    case SCREEN_GAME_COMPLETE:
        view_draw_centered_text(fonts->title, cyan, "CAMPANHA CONCLUÍDA", 640, 140);
        draw_instrument_panel(view, (Rect){382, 167, 626, 236}, al_map_rgb(27, 65, 82), border);
        draw_instrument_panel(view, (Rect){654, 167, 898, 236}, al_map_rgb(25, 40, 56), border);
        view_draw_centered_text(fonts->auxiliary, cyan, "PONTUAÇÃO FINAL", 504, 182);
        snprintf(label, sizeof label, "%d", game->score);
        view_draw_centered_text(fonts->title, text, label, 504, 209);
        view_draw_centered_text(fonts->auxiliary, muted, "RECORDE", 776, 182);
        snprintf(label, sizeof label, "%d", game->record);
        view_draw_centered_text(fonts->title, text, label, 776, 209);
        snprintf(label, sizeof label, "%d/%d EXPERIMENTOS CONCLUÍDOS  ·  +%d PONTOS NO ÚLTIMO",
                 game->phase_index + 1, PHASE_COUNT, game->phase_points);
        view_draw_centered_text(fonts->auxiliary, cyan, label, 640, 254);
        draw_phase_markers(fonts->auxiliary, (Rect){480, 267, 800, 290}, game->phase_index + 1, -1);
        view_draw_centered_text(fonts->auxiliary, cyan, "CONCEITOS APRENDIDOS", 640, 311);
        view_draw_centered_text(fonts->body, text,
            "Reflexão  ·  Reflexões sucessivas  ·  Convergência  ·  Divergência", 640, 334);
        view_draw_centered_multiline_text(fonts->auxiliary, muted, (Rect){340, 351, 940, 407},
            (float)al_get_font_line_height(fonts->auxiliary) + 3, game->phase.layout->explanation);
        break;
    case SCREEN_INSTRUCTIONS:
    case SCREEN_PLAYING:
        return;
    }
    view_draw_centered_text(fonts->auxiliary, muted, "Esc sai", 640, 680);
}

ViewTransform view_transform_for_size(int width, int height)
{
    ViewTransform transform;

    if (width <= 0 || height <= 0) return (ViewTransform){1.0f, 0.0f, 0.0f};
    transform.scale = fminf((float)width / LOGICAL_WIDTH, (float)height / LOGICAL_HEIGHT);
    transform.offset_x = ((float)width - LOGICAL_WIDTH * transform.scale) / 2.0f;
    transform.offset_y = ((float)height - LOGICAL_HEIGHT * transform.scale) / 2.0f;
    return transform;
}

Vec2 view_to_logical(ViewTransform transform, Vec2 point)
{
    return (Vec2){(point.x - transform.offset_x) / transform.scale,
                  (point.y - transform.offset_y) / transform.scale};
}

ViewTransform view_board_transform(void)
{
    const Rect world = {40, 106, 760, 458};
    ViewTransform transform;
    transform.scale = fminf((float)(BOARD_VIEW_RIGHT - BOARD_VIEW_LEFT) /
                                (float)(world.right - world.left),
                            (float)(BOARD_VIEW_BOTTOM - BOARD_VIEW_TOP) /
                                (float)(world.bottom - world.top));
    transform.offset_x = BOARD_VIEW_LEFT - world.left * transform.scale;
    transform.offset_y = BOARD_VIEW_TOP - world.top * transform.scale;
    return transform;
}

Vec2 view_board_to_screen(Vec2 point)
{
    ViewTransform transform = view_board_transform();
    return (Vec2){transform.offset_x + transform.scale * point.x,
                  transform.offset_y + transform.scale * point.y};
}

Vec2 view_screen_to_board(Vec2 point)
{
    return view_to_logical(view_board_transform(), point);
}

bool view_screen_to_board_area(Vec2 point, Vec2 *board_point)
{
    if (point.x < BOARD_VIEW_LEFT || point.x > BOARD_VIEW_RIGHT ||
        point.y < BOARD_VIEW_TOP || point.y > BOARD_VIEW_BOTTOM) return false;
    *board_point = view_screen_to_board(point);
    return true;
}

static double inventory_width(const PhaseLayout *layout)
{
    double available = INVENTORY_BAR_RIGHT - INVENTORY_BAR_LEFT;
    return layout->piece_count == 1 ? available / 2 : available;
}

Vec2 view_inventory_to_screen(const PhaseLayout *layout, Vec2 point)
{
    float width = (float)(layout->inventory.right - layout->inventory.left);
    float height = (float)(layout->inventory.bottom - layout->inventory.top);
    return (Vec2){INVENTORY_BAR_LEFT +
                      (point.x - layout->inventory.left) *
                          inventory_width(layout) / width,
                  INVENTORY_BAR_TOP +
                      (point.y - layout->inventory.top) *
                          (INVENTORY_BAR_BOTTOM - INVENTORY_BAR_TOP) / height};
}

bool view_screen_to_phase(const Phase *phase, Vec2 point, Vec2 *phase_point)
{
    const PhaseLayout *layout = phase->layout;
    if (point.x >= INVENTORY_BAR_LEFT && point.x <= INVENTORY_BAR_RIGHT &&
        point.y >= INVENTORY_BAR_TOP && point.y <= INVENTORY_BAR_BOTTOM) {
        double width = inventory_width(layout);
        float height = (float)(INVENTORY_BAR_BOTTOM - INVENTORY_BAR_TOP);
        phase_point->x = layout->inventory.left +
            (point.x - INVENTORY_BAR_LEFT) *
                (layout->inventory.right - layout->inventory.left) / width;
        phase_point->y = layout->inventory.top +
            (point.y - INVENTORY_BAR_TOP) *
                (layout->inventory.bottom - layout->inventory.top) / height;
        for (int i = 0; i < layout->piece_count; ++i)
            if (point_in_rect(point, inventory_card(phase, i))) return true;
        return false;
    }
    return view_screen_to_board_area(point, phase_point);
}

static void apply_view_scale(int width, int height)
{
    ViewTransform t = view_transform_for_size(width, height);
    ALLEGRO_TRANSFORM scaled;
    al_build_transform(&scaled, t.offset_x, t.offset_y, t.scale, t.scale, 0);
    al_use_transform(&scaled);
}

void view_draw_portrait_scaled(const Game *game, const SceneView *view, int width, int height)
{
    ALLEGRO_TRANSFORM previous = *al_get_current_transform();
    apply_view_scale(width, height);
    draw_scientist_portrait(game, view);
    al_use_transform(&previous);
}

void view_draw(const Game *game, const UiFonts *fonts, const SceneView *view)
{
    al_clear_to_color(al_map_rgb(15, 24, 36));
    if (game->screen == SCREEN_PLAYING) {
        draw_board(game, fonts, view);
    } else {
        draw_screen(game, fonts, view);
    }
    draw_buttons(game, fonts, view);
}

void view_draw_scaled(const Game *game, const UiFonts *fonts, const SceneView *view,
                      int width, int height)
{
    ALLEGRO_TRANSFORM previous = *al_get_current_transform();
    apply_view_scale(width, height);
    view_draw(game, fonts, view);
    al_use_transform(&previous);
}

void view_draw_lab_scaled(const struct DebugLab *lab, const UiFonts *fonts,
                          const SceneView *view, int width, int height)
{
    ALLEGRO_TRANSFORM previous = *al_get_current_transform();
    apply_view_scale(width, height);
    debug_lab_draw(lab, fonts, view);
    al_use_transform(&previous);
}
