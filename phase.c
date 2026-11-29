#include "phase.h"

#include <math.h>

#define MIRROR_GEOMETRY {{-23, 0}, {23, 0}}
#define PHASE_BOARD {40, 106, 760, 458}
#define PHASE_INVENTORY {848, 424, 1248, 534}
#define PHASE_SOCKETS {{210, 330}, {290, 330}, {290, 214}, {517, 225}}
#define MIRROR_PIECE {PIECE_MIRROR, MIRROR_GEOMETRY, {{0, 0}, {1, 0}, 0, 0}}

static const PhaseLayout phase_layouts[PHASE_COUNT] = {{
    .board = PHASE_BOARD,
    .emitter = {{108, 330}, {1, 0}, 1.0}, .ray_count = 1, .ray_width = 0.0,
    .barrier = {384, 265, 410, 424},
    .targets = {{{{480, 128}, {480, 152}}, {630, 140}, 1.0}}, .target_count = 1,
    .inventory = PHASE_INVENTORY, .sockets = PHASE_SOCKETS, .socket_count = 3,
    .pieces = {MIRROR_PIECE}, .piece_count = 1,
    .socket_radius = 17, .rotation_step_deg = 22.5,
    .title = "FASE 1 / REFLEXÃO DA LUZ",
    .objective = "Direcione a luz do laser até o sensor para acender a lâmpada.",
    .explanation = "Quando a luz atinge um espelho plano, ela é refletida. O ângulo de incidência é igual ao ângulo de reflexão, ambos medidos em relação à normal do espelho.",
    .guide = {
        .assembly = "Temos um obstáculo no caminho! Use o espelho para mudar a direção da luz. Experimente girá-lo e observe o que acontece.",
        .testing = "Testando o espelho! Acompanhe o raio desde o laser até o ponto onde ele chega.",
        .success = "A lâmpada acendeu! Veja como a luz chega e sai do espelho formando ângulos iguais com a normal.",
        .error = "O raio passou longe do sensor? Siga o traçado e gire o espelho. Use G para ver a normal e comparar os ângulos."
    }
}, {
    .board = PHASE_BOARD,
    .emitter = {{108, 330}, {1, 0}, 1.0}, .ray_count = 1, .ray_width = 0.0,
    .barrier = {440, 282, 463, 424},
    .targets = {{{{560, 353}, {560, 377}}, {690, 365}, 1.0}}, .target_count = 1,
    .inventory = PHASE_INVENTORY, .sockets = {{255, 330}, {390, 195}, {320, 330}, {517, 225}},
    .socket_count = 4, .pieces = {MIRROR_PIECE, MIRROR_PIECE}, .piece_count = 2,
    .socket_radius = 17, .rotation_step_deg = 22.5,
    .title = "FASE 2 / REFLEXÕES SUCESSIVAS",
    .objective = "Utilize dois espelhos para levar a luz até o sensor, contornando o obstáculo.",
    .explanation = "A luz pode sofrer várias reflexões consecutivas. Esse princípio é utilizado em instrumentos como o periscópio.",
    .guide = {
        .assembly = "Desta vez, um espelho não será suficiente. Pense no caminho em duas etapas: primeiro direcione a luz até o segundo espelho e depois até o sensor.",
        .testing = "Vamos acompanhar o teste. Siga a luz de um espelho ao outro e veja onde termina o último trecho.",
        .success = "A lâmpada acendeu! Cada espelho mudou a direção da luz uma vez. Juntos, eles guiaram o raio ao redor do obstáculo.",
        .error = "A lâmpada continua apagada. Qual trecho precisa mudar? Siga a luz desde o primeiro espelho."
    }
}, {
    .board = PHASE_BOARD,
    .emitter = {{108, 280}, {1, 0}, 1.0}, .ray_count = 15, .ray_width = 72.0,
    .barrier = {730, 190, 740, 458},
    .targets = {{{{540, 276}, {540, 284}}, {540, 300}, 0.95}}, .target_count = 1,
    .simulated_wick = true,
    .inventory = PHASE_INVENTORY, .sockets = {{320, 280}, {380, 280}, {420, 280}},
    .socket_count = 3,
    .pieces = {{PIECE_LENS, {{0, 0}, {0, 0}}, {{0, 0}, {1, 0}, 36, 160}}},
    .piece_count = 1, .socket_radius = 17, .rotation_step_deg = 22.5,
    .title = "FASE 3 / CONCENTRANDO A LUZ",
    .objective = "Utilize a lente convergente para concentrar luz suficiente no pavio e acender a vela.",
    .explanation = "Uma lente convergente reúne raios paralelos próximos ao seu eixo em uma região chamada foco. Ela não cria energia, mas concentra a luz em uma área menor.",
    .guide = {
        .assembly = "A luz está muito espalhada. A lente convergente pode reunir os raios em uma região menor. Experimente posicioná-la em diferentes distâncias da vela e compare a potência recebida.",
        .testing = "Vamos ver quanta luz chega ao pavio. Compare a potência medida com o mínimo necessário para acender a vela.",
        .success = "A vela acendeu! A lente reuniu a luz no pavio sem criar energia.",
        .error = "A vela ainda está apagada. Use G para localizar o foco. Os raios se cruzam antes do pavio ou ainda estão se aproximando quando chegam a ele?"
    }
}, {
    .board = PHASE_BOARD,
    .emitter = {{108, 280}, {1, 0}, 1.0}, .ray_count = 15, .ray_width = 160.0,
    .barrier = {730, 190, 740, 458},
    .targets = {
        {{{600, 147}, {600, 172}}, {680, 159.5}, 0.10},
        {{{600, 260}, {600, 300}}, {680, 280}, 0.10},
        {{{600, 388}, {600, 413}}, {680, 400.5}, 0.10}
    }, .target_count = 3,
    .inventory = PHASE_INVENTORY, .sockets = {{200, 280}, {355, 280}, {505, 280}},
    .socket_count = 3,
    .pieces = {{PIECE_LENS, {{0, 0}, {0, 0}}, {{0, 0}, {1, 0}, 85, -400}}},
    .piece_count = 1, .socket_radius = 17, .rotation_step_deg = 22.5,
    .title = "FASE 4 / DISTRIBUINDO A LUZ",
    .objective = "Utilize a lente divergente para distribuir luz suficiente entre os três sensores e acender todas as lâmpadas.",
    .explanation = "Uma lente divergente faz os raios de luz se afastarem. Seus prolongamentos parecem partir de um ponto chamado foco virtual.",
    .guide = {
        .assembly = "Agora temos o problema contrário! Precisamos espalhar a luz. Observe como a posição da lente modifica a abertura do feixe e a quantidade de luz que chega a cada sensor.",
        .testing = "Vamos conferir os três sensores. Quanta luz chegou a cada um deles?",
        .success = "As três lâmpadas acenderam! Você encontrou uma posição em que a luz se espalha e alcança todos os sensores.",
        .error = "Compare as três leituras. Um feixe estreito pode não chegar aos sensores externos. Se abrir demais, parte da luz pode passar além deles."
    }
}};

Rect phase_inventory_slot(const Phase *phase, int piece_index)
{
    Rect tray = phase->layout->inventory;
    double gap = 8.0;
    int count = phase->layout->piece_count;
    double width = (tray.right - tray.left - (count - 1) * gap) / count;
    double left = tray.left + piece_index * (width + gap);

    return (Rect){left, tray.top, left + width, tray.bottom};
}

static Vec2 piece_center(const Phase *phase, int piece_index)
{
    int socket = phase->pieces[piece_index].socket;
    Rect tray = phase_inventory_slot(phase, piece_index);

    if (socket >= 0) return phase->layout->sockets[socket];
    return (Vec2){(tray.left + tray.right) / 2.0, tray.top + 50.0};
}

static bool inside_circle(Vec2 point, Vec2 center, double radius);

static Vec2 rotate_vector(Vec2 vector, double angle)
{
    double cosine = cos(angle);
    double sine = sin(angle);
    return (Vec2){vector.x * cosine - vector.y * sine,
                  vector.x * sine + vector.y * cosine};
}

double phase_piece_angle(const Phase *phase, int piece_index)
{
    return phase->pieces[piece_index].rotation_steps * phase->layout->rotation_step_deg;
}

static Vec2 current_piece_center(const Phase *phase, int piece_index)
{
    if (phase->dragging && phase->drag_piece == piece_index) {
        return (Vec2){phase->drag_position.x + phase->drag_offset.x,
                      phase->drag_position.y + phase->drag_offset.y};
    }
    return piece_center(phase, piece_index);
}

Segment phase_piece_segment(const Phase *phase, int piece_index)
{
    const PieceLayout *layout = &phase->layout->pieces[piece_index];
    Vec2 center = current_piece_center(phase, piece_index);
    double angle = phase_piece_angle(phase, piece_index) * OPTICS_PI / 180.0;

    if (layout->type == PIECE_LENS) {
        OpticalLens lens = phase_piece_lens(phase, piece_index);
        Segment aperture = {{center.x, center.y}, {center.x, center.y}};
        (void)optics_lens_aperture(&lens, &aperture);
        return aperture;
    }
    Vec2 start = rotate_vector(layout->mirror_geometry.start, angle);
    Vec2 end = rotate_vector(layout->mirror_geometry.end, angle);
    return (Segment){{center.x + start.x, center.y + start.y},
                     {center.x + end.x, center.y + end.y}};
}

OpticalLens phase_piece_lens(const Phase *phase, int piece_index)
{
    const OpticalLens *reference = &phase->layout->pieces[piece_index].lens_geometry;
    Vec2 center = current_piece_center(phase, piece_index);
    double angle = phase_piece_angle(phase, piece_index) * OPTICS_PI / 180.0;
    Vec2 offset = rotate_vector(reference->center, angle);
    Vec2 axis = rotate_vector(reference->axis, angle);

    return (OpticalLens){{center.x + offset.x, center.y + offset.y}, axis,
                         reference->half_aperture, reference->curvature_radius};
}

static bool point_near_segment(Vec2 point, Segment segment)
{
    double dx = segment.end.x - segment.start.x;
    double dy = segment.end.y - segment.start.y;
    double length_squared = dx * dx + dy * dy;
    double t = ((point.x - segment.start.x) * dx + (point.y - segment.start.y) * dy)
               / length_squared;

    t = fmax(0.0, fmin(1.0, t));
    return inside_circle(point, (Vec2){segment.start.x + dx * t, segment.start.y + dy * t}, 11.0);
}

static bool point_on_piece(const Phase *phase, int piece_index, Vec2 point)
{
    return point_near_segment(point, phase_piece_segment(phase, piece_index));
}

static void update_beam(Phase *phase)
{
    Segment mirrors[MAX_PIECES];
    OpticalLens lenses[MAX_PIECES];
    OpticalSensor sensors[MAX_PHASE_TARGETS];
    Ray rays[MAX_OPTICAL_RAYS];
    OpticsScene scene = {
        .bounds = phase->layout->board,
        .barrier = phase->layout->barrier,
        .mirrors = mirrors,
        .sensors = sensors,
        .sensor_count = phase->layout->target_count,
        .lenses = lenses
    };

    for (int i = 0; i < phase->layout->target_count; ++i)
        sensors[i] = (OpticalSensor){phase->layout->targets[i].sensor};
    for (int i = 0; i < phase->layout->piece_count; ++i) {
        if (phase->pieces[i].socket < 0) continue;
        if (phase->layout->pieces[i].type == PIECE_MIRROR)
            mirrors[scene.mirror_count++] = phase_piece_segment(phase, i);
        else
            lenses[scene.lens_count++] = phase_piece_lens(phase, i);
    }
    phase->ray_count = optics_emit_parallel_rays(phase->layout->emitter.origin,
        phase->layout->emitter.direction, phase->layout->ray_width, phase->layout->ray_count,
        phase->layout->emitter.power, rays);
    for (int i = 0; i < MAX_OPTICAL_SENSORS; ++i) {
        phase->predicted_received[i] = 0.0;
        phase->predicted_ray_hits[i] = 0;
    }
    for (int i = 0; i < phase->ray_count; ++i) {
        phase->ray_beams[i] = optics_trace(&scene, rays[i]);
        Beam *beam = &phase->ray_beams[i];
        optics_accumulate_sensor_power(beam, phase->predicted_received,
                                       phase->layout->target_count);
        if (beam->last_hit == HIT_SENSOR && beam->hit_sensor_index >= 0 &&
            beam->hit_sensor_index < phase->layout->target_count &&
            beam->hit_sensor_index < MAX_OPTICAL_SENSORS)
            phase->predicted_ray_hits[beam->hit_sensor_index]++;
    }
    for (int i = 0; i < MAX_OPTICAL_SENSORS; ++i) {
        phase->received[i] = 0.0;
        phase->received_ray_hits[i] = 0;
    }
}

void phase_init(Phase *phase, int phase_index)
{
    if (phase_index < 0 || phase_index >= PHASE_COUNT) phase_index = 0;
    *phase = (Phase){.layout = &phase_layouts[phase_index], .selected_piece = -1};
    for (int i = 0; i < phase->layout->piece_count; ++i) phase->pieces[i].socket = -1;
    update_beam(phase);
}

void phase_start_experiment(Phase *phase)
{
    phase_drag_cancel(phase);
    for (int i = 0; i < MAX_OPTICAL_SENSORS; ++i) {
        phase->received[i] = phase->predicted_received[i];
        phase->received_ray_hits[i] = phase->predicted_ray_hits[i];
    }
    phase->experiment_active = true;
}

void phase_end_experiment(Phase *phase)
{
    phase->experiment_active = false;
    phase_drag_cancel(phase);
    for (int i = 0; i < MAX_OPTICAL_SENSORS; ++i) {
        phase->received[i] = 0.0;
        phase->received_ray_hits[i] = 0;
    }
}

static bool inside_circle(Vec2 point, Vec2 center, double radius)
{
    double x = point.x - center.x;
    double y = point.y - center.y;
    return x * x + y * y <= radius * radius;
}

static bool inside_rect(Vec2 point, Rect rect)
{
    return point.x >= rect.left && point.x <= rect.right &&
           point.y >= rect.top && point.y <= rect.bottom;
}

static bool socket_occupied(const Phase *phase, int socket)
{
    for (int i = 0; i < phase->layout->piece_count; ++i) {
        if (phase->pieces[i].socket == socket) return true;
    }
    return false;
}

static bool socket_occupied_by_other(const Phase *phase, int socket, int piece_index)
{
    for (int i = 0; i < phase->layout->piece_count; ++i) {
        if (i != piece_index && phase->pieces[i].socket == socket) return true;
    }
    return false;
}

bool phase_click(Phase *phase, Vec2 point)
{
    if (phase->experiment_active) return false;
    const PhaseLayout *layout = phase->layout;
    int selected = phase->selected_piece;

    for (int i = 0; i < layout->piece_count; ++i) {
        PhasePiece *piece = &phase->pieces[i];
        if (inside_rect(point, phase_inventory_slot(phase, i))) {
            if (piece->socket >= 0 && selected == i) {
                piece->socket = -1;
                update_beam(phase);
            }
            phase->selected_piece = i;
            return true;
        }
        if (piece->socket >= 0 &&
            (inside_circle(point, layout->sockets[piece->socket], layout->socket_radius) ||
             point_on_piece(phase, i, point))) {
            phase->selected_piece = i;
            return true;
        }
    }
    if (selected < 0) return false;

    for (int i = 0; i < layout->socket_count; ++i) {
        if (inside_circle(point, layout->sockets[i], layout->socket_radius) &&
            !socket_occupied(phase, i)) {
            phase->pieces[selected].socket = i;
            update_beam(phase);
            return true;
        }
    }
    return false;
}

bool phase_drag_begin(Phase *phase, Vec2 point)
{
    if (phase->experiment_active) return false;
    for (int i = 0; i < phase->layout->piece_count; ++i) {
        Rect slot = phase_inventory_slot(phase, i);
        bool in_inventory = phase->pieces[i].socket < 0 && inside_rect(point, slot);
        bool on_placed_piece = phase->pieces[i].socket >= 0 &&
            (inside_circle(point, phase->layout->sockets[phase->pieces[i].socket],
                           phase->layout->socket_radius) || point_on_piece(phase, i, point));

        if (!in_inventory && !on_placed_piece) continue;
        Vec2 center = piece_center(phase, i);
        phase->selected_piece = i;
        phase->dragging = true;
        phase->drag_moved = false;
        phase->drag_start = point;
        phase->drag_position = point;
        phase->drag_offset = (Vec2){center.x - point.x, center.y - point.y};
        phase->drag_piece = i;
        return true;
    }
    return false;
}

bool phase_drag_move(Phase *phase, Vec2 point)
{
    if (!phase->dragging) return false;
    if (point.x == phase->drag_position.x && point.y == phase->drag_position.y) return false;
    phase->drag_position = point;
    if (hypot(point.x - phase->drag_start.x, point.y - phase->drag_start.y) >= 3.0)
        phase->drag_moved = true;
    if (phase->pieces[phase->drag_piece].socket >= 0) update_beam(phase);
    return true;
}

static bool beam_uses_drag_position(const Phase *phase)
{
    return phase->pieces[phase->drag_piece].socket >= 0 &&
           (phase->drag_position.x != phase->drag_start.x ||
            phase->drag_position.y != phase->drag_start.y);
}

bool phase_drag_cancel(Phase *phase)
{
    if (!phase->dragging) return false;
    bool restore = beam_uses_drag_position(phase);
    phase->dragging = false;
    if (restore) update_beam(phase);
    return true;
}

bool phase_socket_accepts_drag(const Phase *phase, int socket)
{
    return phase->dragging && !phase->experiment_active &&
           !socket_occupied_by_other(phase, socket, phase->drag_piece);
}

int phase_drag_target(const Phase *phase, Vec2 point)
{
    if (!phase->dragging) return -1;
    for (int i = 0; i < phase->layout->socket_count; ++i) {
        if (phase_socket_accepts_drag(phase, i) &&
            inside_circle(point, phase->layout->sockets[i], phase->layout->socket_radius))
            return i;
    }
    return -1;
}

bool phase_drag_end(Phase *phase, Vec2 point)
{
    int piece_index;
    if (!phase->dragging) return false;
    piece_index = phase->drag_piece;
    bool moved = phase->drag_moved ||
        hypot(point.x - phase->drag_start.x, point.y - phase->drag_start.y) >= 3.0;
    bool restore = beam_uses_drag_position(phase);
    int old_socket = phase->pieces[piece_index].socket;
    int target = moved ? phase_drag_target(phase, point) : -1;
    phase->dragging = false;
    if (!moved) {
        phase_click(phase, phase->drag_start);
        if (restore) update_beam(phase);
        return true;
    }

    if (target >= 0) {
        phase->pieces[piece_index].socket = target;
    } else {
        for (int i = 0; i < phase->layout->piece_count; ++i) {
            if (inside_rect(point, phase_inventory_slot(phase, i))) {
                phase->pieces[piece_index].socket = -1;
                break;
            }
        }
    }
    if (restore || old_socket != phase->pieces[piece_index].socket) update_beam(phase);
    return true;
}

bool phase_rotate(Phase *phase, int direction)
{
    if (phase->experiment_active) return false;
    int steps_per_turn = (int)lround(180.0 / phase->layout->rotation_step_deg);
    PhasePiece *piece;

    if (phase->selected_piece < 0) return false;
    piece = &phase->pieces[phase->selected_piece];
    piece->rotation_steps = (piece->rotation_steps + direction) % steps_per_turn;
    if (piece->socket >= 0) update_beam(phase);
    return true;
}

bool phase_sensor_predicted_lit(const Phase *phase, int index)
{
    return index >= 0 && index < phase->layout->target_count &&
           index < MAX_OPTICAL_SENSORS &&
           phase->predicted_received[index] + 1e-9 >=
               phase->layout->targets[index].minimum_power;
}

int phase_predicted_sensor_count(const Phase *phase)
{
    int count = 0;
    for (int i = 0; i < phase->layout->target_count; ++i)
        if (phase_sensor_predicted_lit(phase, i)) count++;
    return count;
}

bool phase_sensor_lit(const Phase *phase, int index)
{
    return phase->experiment_active && index >= 0 && index < phase->layout->target_count &&
           index < MAX_OPTICAL_SENSORS &&
           phase->received[index] + 1e-9 >= phase->layout->targets[index].minimum_power;
}

bool phase_goal_met(const Phase *phase)
{
    if (!phase->experiment_active || phase->layout->target_count <= 0) return false;
    for (int i = 0; i < phase->layout->target_count; ++i) {
        if (!phase_sensor_lit(phase, i)) return false;
    }
    return true;
}
