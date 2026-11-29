#include "optics.h"

#include <float.h>
#include <math.h>

#define EPSILON 1e-8

typedef struct { double distance; HitKind kind; int object_index; } Hit;

static Vec2 subtract(Vec2 a, Vec2 b)
{
    return (Vec2){a.x - b.x, a.y - b.y};
}

static Vec2 scale(Vec2 v, double factor)
{
    return (Vec2){v.x * factor, v.y * factor};
}

static double dot(Vec2 a, Vec2 b)
{
    return a.x * b.x + a.y * b.y;
}

static double cross(Vec2 a, Vec2 b)
{
    return a.x * b.y - a.y * b.x;
}

static Vec2 ray_point(Ray ray, double distance)
{
    return (Vec2){ray.origin.x + ray.direction.x * distance,
                  ray.origin.y + ray.direction.y * distance};
}

static void consider_segment(Ray ray, Segment segment, HitKind kind, int object_index, Hit *hit)
{
    Vec2 edge = subtract(segment.end, segment.start);
    Vec2 offset = subtract(segment.start, ray.origin);
    double determinant = cross(ray.direction, edge);
    double distance;
    double position;

    if (fabs(determinant) < EPSILON) return;
    distance = cross(offset, edge) / determinant;
    position = cross(offset, ray.direction) / determinant;
    if (distance > EPSILON && distance < hit->distance &&
        position >= -EPSILON && position <= 1.0 + EPSILON) {
        *hit = (Hit){distance, kind, object_index};
    }
}

static void consider_rectangle(Ray ray, Rect rect, HitKind kind, Hit *hit)
{
    Vec2 a = {rect.left, rect.top};
    Vec2 b = {rect.right, rect.top};
    Vec2 c = {rect.right, rect.bottom};
    Vec2 d = {rect.left, rect.bottom};

    consider_segment(ray, (Segment){a, b}, kind, -1, hit);
    consider_segment(ray, (Segment){b, c}, kind, -1, hit);
    consider_segment(ray, (Segment){c, d}, kind, -1, hit);
    consider_segment(ray, (Segment){d, a}, kind, -1, hit);
}

double optics_lens_focal_length(double curvature_radius)
{
    const double refractive_index = 1.5;
    double inverse_focal_length;

    if (!isfinite(curvature_radius) || curvature_radius == 0.0) return NAN;
    inverse_focal_length = (refractive_index - 1.0) *
        (1.0 / curvature_radius - 1.0 / -curvature_radius);
    return isfinite(inverse_focal_length) && inverse_focal_length != 0.0
        ? 1.0 / inverse_focal_length : NAN;
}

bool optics_lens_aperture(const OpticalLens *lens, Segment *aperture)
{
    double axis_length;
    double focal_length;
    Vec2 transverse;
    Vec2 offset;
    Segment candidate;

    if (!lens || !aperture || !isfinite(lens->center.x) || !isfinite(lens->center.y) ||
        !isfinite(lens->axis.x) || !isfinite(lens->axis.y) ||
        !isfinite(lens->half_aperture) || lens->half_aperture <= 0.0 ||
        !isfinite(lens->curvature_radius) || lens->curvature_radius == 0.0) return false;
    axis_length = hypot(lens->axis.x, lens->axis.y);
    focal_length = optics_lens_focal_length(lens->curvature_radius);
    if (!isfinite(axis_length) || fabs(axis_length - 1.0) > 1e-6 ||
        !isfinite(focal_length) || lens->half_aperture >= fabs(lens->curvature_radius))
        return false;
    transverse = (Vec2){-lens->axis.y, lens->axis.x};
    offset = scale(transverse, lens->half_aperture);
    candidate = (Segment){subtract(lens->center, offset),
                          (Vec2){lens->center.x + offset.x, lens->center.y + offset.y}};
    if (!isfinite(candidate.start.x) || !isfinite(candidate.start.y) ||
        !isfinite(candidate.end.x) || !isfinite(candidate.end.y)) return false;
    *aperture = candidate;
    return true;
}

static Hit nearest_hit(const OpticsScene *scene, Ray ray)
{
    Hit hit = {DBL_MAX, HIT_BOUNDARY, -1};

    if (!scene) return hit;
    consider_rectangle(ray, scene->bounds, HIT_BOUNDARY, &hit);
    consider_rectangle(ray, scene->barrier, HIT_BARRIER, &hit);
    for (int i = 0; scene->sensors && i < scene->sensor_count && i < MAX_OPTICAL_SENSORS; ++i) {
        consider_segment(ray, scene->sensors[i].segment, HIT_SENSOR, i, &hit);
    }
    for (int i = 0; scene->obstacle_edges && i < scene->obstacle_edge_count; ++i) {
        consider_segment(ray, scene->obstacle_edges[i], HIT_BARRIER, -1, &hit);
    }
    for (int i = 0; scene->mirrors && i < scene->mirror_count; ++i) {
        consider_segment(ray, scene->mirrors[i], HIT_MIRROR, i, &hit);
    }
    for (int i = 0; scene->lenses && i < scene->lens_count && i < MAX_OPTICAL_LENSES; ++i) {
        Segment aperture;
        if (optics_lens_aperture(&scene->lenses[i], &aperture))
            consider_segment(ray, aperture, HIT_LENS, i, &hit);
    }
    return hit;
}

static bool refract_thin_lens(Ray *ray, const OpticalLens *lens, Vec2 impact)
{
    double axis_length = hypot(lens->axis.x, lens->axis.y);
    Vec2 axis;
    Vec2 transverse;
    Vec2 from_center;
    Vec2 propagation_axis;
    double axial_component;
    double transverse_component;
    double height;
    double focal_length;
    Vec2 outgoing;
    double outgoing_length;

    if (!isfinite(ray->direction.x) || !isfinite(ray->direction.y)) return false;
    axis_length = hypot(lens->axis.x, lens->axis.y);
    if (!isfinite(axis_length) || fabs(axis_length - 1.0) > 1e-6) return false;
    axis = scale(lens->axis, 1.0 / axis_length);
    transverse = (Vec2){-axis.y, axis.x};
    propagation_axis = dot(ray->direction, axis) < 0.0 ? scale(axis, -1.0) : axis;
    axial_component = dot(ray->direction, propagation_axis);
    if (!isfinite(axial_component) || axial_component <= 0.0) return false;
    from_center = subtract(impact, lens->center);
    height = dot(from_center, transverse);
    focal_length = optics_lens_focal_length(lens->curvature_radius);
    if (!isfinite(focal_length) || focal_length == 0.0) return false;
    transverse_component = dot(ray->direction, transverse) -
                           axial_component * height / focal_length;
    outgoing = (Vec2){axial_component * propagation_axis.x + transverse_component * transverse.x,
                      axial_component * propagation_axis.y + transverse_component * transverse.y};
    outgoing_length = hypot(outgoing.x, outgoing.y);
    if (!isfinite(outgoing_length) || outgoing_length < EPSILON) return false;
    ray->direction = scale(outgoing, 1.0 / outgoing_length);
    return true;
}

static double angle_to_normal(Vec2 direction, Vec2 normal)
{
    return atan2(fabs(cross(direction, normal)), dot(direction, normal))
           * 180.0 / OPTICS_PI;
}

int optics_emit_parallel_rays(Vec2 origin, Vec2 direction, double width, int count,
                              double total_power, Ray rays[MAX_OPTICAL_RAYS])
{
    double direction_length;
    double ray_power;
    Vec2 perpendicular;

    if (!rays || count <= 0 || !isfinite(width) || !isfinite(total_power) ||
        total_power < 0.0 || !isfinite(direction.x) || !isfinite(direction.y)) return 0;
    if (count > MAX_OPTICAL_RAYS) count = MAX_OPTICAL_RAYS;
    if (width < 0.0) width = 0.0;
    direction_length = hypot(direction.x, direction.y);
    if (direction_length < EPSILON) return 0;
    direction = scale(direction, 1.0 / direction_length);
    perpendicular = (Vec2){-direction.y, direction.x};
    ray_power = total_power / count;

    for (int i = 0; i < count; ++i) {
        double offset = count == 1 ? 0.0 : width * ((double)i / (count - 1) - 0.5);
        rays[i] = (Ray){
            {origin.x + perpendicular.x * offset, origin.y + perpendicular.y * offset},
            direction,
            ray_power
        };
    }
    return count;
}

void optics_accumulate_sensor_power(const Beam *beam, double received[], int sensor_count)
{
    if (!beam || !received || sensor_count <= 0 || beam->last_hit != HIT_SENSOR ||
        beam->hit_sensor_index < 0 || beam->hit_sensor_index >= sensor_count ||
        !isfinite(beam->power) || beam->power < 0.0)
        return;
    received[beam->hit_sensor_index] += beam->power;
}

/* O emissor fica dentro da bancada. O espelho finito reflete pelos dois lados. */
Beam optics_trace(const OpticsScene *scene, Ray emitter)
{
    Beam beam = {.power = emitter.power, .hit_sensor_index = -1};
    Ray ray = emitter;

    if (!isfinite(ray.origin.x) || !isfinite(ray.origin.y) ||
        !isfinite(ray.direction.x) || !isfinite(ray.direction.y) ||
        hypot(ray.direction.x, ray.direction.y) < EPSILON) {
        beam.last_hit = HIT_BOUNDARY;
        return beam;
    }

    for (;;) {
        Hit hit = nearest_hit(scene, ray);
        if (hit.distance == DBL_MAX) {
            beam.last_hit = HIT_BOUNDARY;
            return beam;
        }
        bool transforms_ray = hit.kind == HIT_MIRROR || hit.kind == HIT_LENS;
        Vec2 end = ray_point(ray, hit.distance);
        int segment_index = beam.segment_count;

        if (beam.segment_count >= MAX_INTERACTIONS + 1) {
            beam.last_hit = HIT_INTERACTION_LIMIT;
            return beam;
        }
        beam.segments[beam.segment_count++] = (Segment){ray.origin, end};
        if (transforms_ray && beam.interaction_count >= MAX_INTERACTIONS) {
            beam.last_hit = HIT_INTERACTION_LIMIT;
            return beam;
        }
        beam.last_hit = hit.kind;
        if (hit.kind == HIT_SENSOR) beam.hit_sensor_index = hit.object_index;
        if (hit.kind == HIT_LENS) {
            beam.interaction_count++;
            if (!refract_thin_lens(&ray, &scene->lenses[hit.object_index], end)) return beam;
            ray.origin = end;
            continue;
        }
        if (hit.kind != HIT_MIRROR) return beam;
        if (beam.reflection_count >= MAX_REFLECTIONS) {
            beam.last_hit = HIT_REFLECTION_LIMIT;
            return beam;
        }

        beam.interaction_count++;
        Segment mirror = scene->mirrors[hit.object_index];
        Vec2 edge = subtract(mirror.end, mirror.start);
        Vec2 normal = {-edge.y, edge.x};
        Vec2 incoming = ray.direction;

        normal = scale(normal, 1.0 / hypot(normal.x, normal.y));
        if (dot(incoming, normal) > 0.0) normal = scale(normal, -1.0);
        /* Remove duas vezes a componente da direcao perpendicular ao espelho. */
        ray.direction = subtract(incoming, scale(normal, 2.0 * dot(incoming, normal)));
        /* A intersecao ignora distancias quase nulas, inclusive o proprio ponto de impacto. */
        ray.origin = end;
        beam.reflections[beam.reflection_count++] = (Reflection){
            .segment_index = segment_index,
            .normal = normal,
            .incidence_deg = angle_to_normal(scale(incoming, -1.0), normal),
            .reflection_deg = angle_to_normal(ray.direction, normal)
        };
    }
}
