#ifndef OPTICS_H
#define OPTICS_H

#include <stdbool.h>

#define OPTICS_PI 3.14159265358979323846
#define MAX_REFLECTIONS 8
#define MAX_INTERACTIONS 12
#define MAX_OPTICAL_SENSORS 16
#define MAX_OPTICAL_RAYS 15
#define MAX_OPTICAL_LENSES 16

typedef struct { double x, y; } Vec2;
typedef struct { Vec2 start, end; } Segment;
typedef struct { double left, top, right, bottom; } Rect;
typedef struct { Vec2 origin, direction; double power; } Ray;
typedef struct { Segment segment; } OpticalSensor;
typedef struct {
    Vec2 center;
    Vec2 axis;
    double half_aperture;
    double curvature_radius;
} OpticalLens;

typedef struct {
    Rect bounds;
    Rect barrier;
    const Segment *mirrors;
    int mirror_count;
    const OpticalSensor *sensors;
    int sensor_count;
    const Segment *obstacle_edges;
    int obstacle_edge_count;
    const OpticalLens *lenses;
    int lens_count;
} OpticsScene;

typedef enum {
    HIT_BOUNDARY, HIT_BARRIER, HIT_SENSOR, HIT_MIRROR, HIT_LENS,
    HIT_REFLECTION_LIMIT, HIT_INTERACTION_LIMIT
} HitKind;

typedef struct {
    int segment_index;
    Vec2 normal;
    double incidence_deg;
    double reflection_deg;
} Reflection;

typedef struct {
    Segment segments[MAX_INTERACTIONS + 1];
    Reflection reflections[MAX_REFLECTIONS];
    int segment_count;
    int reflection_count;
    int interaction_count;
    double power;
    HitKind last_hit;
    int hit_sensor_index; /* -1 sem sensor; senao, indice em OpticsScene.sensors. */
} Beam;

double optics_lens_focal_length(double curvature_radius);
bool optics_lens_aperture(const OpticalLens *lens, Segment *aperture);
int optics_emit_parallel_rays(Vec2 origin, Vec2 direction, double width, int count,
                              double total_power, Ray rays[MAX_OPTICAL_RAYS]);
void optics_accumulate_sensor_power(const Beam *beam, double received[], int sensor_count);
Beam optics_trace(const OpticsScene *scene, Ray emitter);

#endif
