#ifndef PHASE_H
#define PHASE_H

#include "optics.h"

#define PHASE_COUNT 4
#define MAX_SOCKETS 4
#define MAX_PIECES 2
#define MAX_PHASE_TARGETS 3

typedef struct {
    const char *assembly;
    const char *testing;
    const char *success;
    const char *error;
} EducationalGuide;

typedef enum {
    PIECE_MIRROR,
    PIECE_LENS
} PieceType;

typedef struct {
    PieceType type;
    Segment mirror_geometry;
    OpticalLens lens_geometry;
} PieceLayout;

typedef struct {
    Segment sensor;
    Vec2 lamp;
    double minimum_power;
} PhaseTarget;

typedef struct {
    Rect board;
    Ray emitter;
    int ray_count;
    double ray_width;
    Rect barrier;
    PhaseTarget targets[MAX_PHASE_TARGETS];
    int target_count;
    bool simulated_wick;
    Rect inventory;
    Vec2 sockets[MAX_SOCKETS];
    int socket_count;
    PieceLayout pieces[MAX_PIECES];
    int piece_count;
    double socket_radius;
    double rotation_step_deg;
    const char *title;
    const char *objective;
    const char *explanation;
    EducationalGuide guide;
} PhaseLayout;

typedef struct {
    int socket; /* -1 enquanto a peca esta no inventario. */
    int rotation_steps;
} PhasePiece;

typedef struct {
    const PhaseLayout *layout;
    PhasePiece pieces[MAX_PIECES];
    double predicted_received[MAX_OPTICAL_SENSORS];
    int predicted_ray_hits[MAX_OPTICAL_SENSORS];
    double received[MAX_OPTICAL_SENSORS];
    int received_ray_hits[MAX_OPTICAL_SENSORS];
    int selected_piece;
    bool dragging;
    bool drag_moved;
    Vec2 drag_start;
    Vec2 drag_position;
    Vec2 drag_offset;
    int drag_piece;
    bool experiment_active;
    Beam ray_beams[MAX_OPTICAL_RAYS];
    int ray_count;
} Phase;

void phase_init(Phase *phase, int phase_index);
void phase_start_experiment(Phase *phase);
void phase_end_experiment(Phase *phase);
bool phase_click(Phase *phase, Vec2 point);
bool phase_drag_begin(Phase *phase, Vec2 point);
bool phase_drag_move(Phase *phase, Vec2 point);
bool phase_socket_accepts_drag(const Phase *phase, int socket);
int phase_drag_target(const Phase *phase, Vec2 point);
bool phase_drag_end(Phase *phase, Vec2 point);
bool phase_drag_cancel(Phase *phase);
bool phase_rotate(Phase *phase, int direction);
Rect phase_inventory_slot(const Phase *phase, int piece_index);
Segment phase_piece_segment(const Phase *phase, int piece_index);
OpticalLens phase_piece_lens(const Phase *phase, int piece_index);
double phase_piece_angle(const Phase *phase, int piece_index);
bool phase_sensor_predicted_lit(const Phase *phase, int index);
int phase_predicted_sensor_count(const Phase *phase);
bool phase_sensor_lit(const Phase *phase, int index);
bool phase_goal_met(const Phase *phase);

#endif
