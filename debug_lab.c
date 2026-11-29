#include "debug_lab.h"

#include <math.h>
#include <stdio.h>
#include <allegro5/allegro_primitives.h>

#include "view.h"

enum {
	LAB_MIRROR_HALF_LENGTH = 28,
	LAB_SENSOR_HALF_LENGTH = 24,
	LAB_LENS_HALF_APERTURE = 32,
	LAB_LENS_DEFAULT_RADIUS = 160,
	LAB_OBSTACLE_HALF_WIDTH = 32,
	LAB_OBSTACLE_HALF_HEIGHT = 18
};

static const Rect lab_board = {40, 106, 760, 458};

typedef struct {
	Rect bounds;
	const char *label;
	LabComponentType type;
} LabButton;

enum { LAB_TOOL_WIDTH = (LAB_BUTTON_RIGHT - LAB_BUTTON_LEFT - 5 * LAB_BUTTON_GAP) / 6 };
#define TOOL_LEFT(index) (LAB_BUTTON_LEFT + (index) * (LAB_TOOL_WIDTH + LAB_BUTTON_GAP))

static const int ray_count_options[] = {1, 5, 9, 15};
static const Rect ray_count_buttons[] = {
	{PANEL_LEFT + PANEL_PADDING, 164, PANEL_LEFT + PANEL_PADDING + 62, 194},
	{PANEL_LEFT + PANEL_PADDING + 70, 164, PANEL_LEFT + PANEL_PADDING + 132, 194},
	{PANEL_LEFT + PANEL_PADDING + 140, 164, PANEL_LEFT + PANEL_PADDING + 202, 194},
	{PANEL_LEFT + PANEL_PADDING + 210, 164, PANEL_LEFT + PANEL_PADDING + 272, 194}
};
static const Rect width_decrease_button = {PANEL_LEFT + PANEL_PADDING, 294,
										 PANEL_LEFT + PANEL_PADDING + 48, 322};
static const Rect width_increase_button = {PANEL_RIGHT - PANEL_PADDING - 48, 294,
										 PANEL_RIGHT - PANEL_PADDING, 322};
static const Rect power_decrease_button = {PANEL_LEFT + PANEL_PADDING, 234,
										 PANEL_LEFT + PANEL_PADDING + 48, 262};
static const Rect power_increase_button = {PANEL_RIGHT - PANEL_PADDING - 48, 234,
										 PANEL_RIGHT - PANEL_PADDING, 262};
static const Rect threshold_decrease_button = {PANEL_LEFT + PANEL_PADDING, 402,
										 PANEL_LEFT + PANEL_PADDING + 48, 430};
static const Rect threshold_increase_button = {PANEL_RIGHT - PANEL_PADDING - 48, 402,
										 PANEL_RIGHT - PANEL_PADDING, 430};
static const Rect curvature_decrease_button = {PANEL_LEFT + PANEL_PADDING, 402,
										 PANEL_LEFT + PANEL_PADDING + 48, 430};
static const Rect curvature_increase_button = {PANEL_RIGHT - PANEL_PADDING - 48, 402,
										 PANEL_RIGHT - PANEL_PADDING, 430};

enum {
	LAB_MIN_BEAM_WIDTH = 0, LAB_MAX_BEAM_WIDTH = 160, LAB_BEAM_WIDTH_STEP = 10,
	LAB_MIN_LENS_RADIUS = LAB_LENS_HALF_APERTURE + 8, LAB_MAX_LENS_RADIUS = 400,
	LAB_LENS_RADIUS_STEP = 10
};
static const double lab_max_emitter_power = 2.0;
static const double lab_emitter_power_step = 0.1;
static const double lab_max_sensor_threshold = 2.0;
static const double lab_sensor_threshold_step = 0.05;

static const Rect converging_lens_button = {
	TOOL_LEFT(3), LAB_LENS_BUTTON_TOP, TOOL_LEFT(3) + LAB_TOOL_WIDTH, LAB_LENS_BUTTON_BOTTOM
};
static const Rect diverging_lens_button = {
	TOOL_LEFT(4), LAB_LENS_BUTTON_TOP, TOOL_LEFT(4) + LAB_TOOL_WIDTH, LAB_LENS_BUTTON_BOTTOM
};

static const LabButton lab_buttons[] = {
	{{TOOL_LEFT(0), LAB_BUTTON_FIRST_TOP, TOOL_LEFT(0) + LAB_TOOL_WIDTH,
	  LAB_BUTTON_FIRST_TOP + LAB_BUTTON_HEIGHT}, "NOVO ESPELHO", LAB_COMPONENT_MIRROR},
	{{TOOL_LEFT(1), LAB_BUTTON_FIRST_TOP, TOOL_LEFT(1) + LAB_TOOL_WIDTH,
	  LAB_BUTTON_FIRST_TOP + LAB_BUTTON_HEIGHT}, "NOVO SENSOR", LAB_COMPONENT_SENSOR},
	{{TOOL_LEFT(2), LAB_BUTTON_FIRST_TOP, TOOL_LEFT(2) + LAB_TOOL_WIDTH,
	  LAB_BUTTON_FIRST_TOP + LAB_BUTTON_HEIGHT}, "NOVO OBSTÁCULO", LAB_COMPONENT_OBSTACLE},
	{{TOOL_LEFT(5), LAB_BUTTON_FIRST_TOP, TOOL_LEFT(5) + LAB_TOOL_WIDTH,
	  LAB_BUTTON_FIRST_TOP + LAB_BUTTON_HEIGHT}, "RESTAURAR", LAB_COMPONENT_NONE}
};

static double degrees_to_radians(double degrees)
{
	return degrees * OPTICS_PI / 180.0;
}

static Vec2 direction(double degrees)
{
	double radians = degrees_to_radians(degrees);
	return (Vec2){cos(radians), sin(radians)};
}

static Vec2 add(Vec2 a, Vec2 b)
{
	return (Vec2){a.x + b.x, a.y + b.y};
}

static Vec2 subtract(Vec2 a, Vec2 b)
{
	return (Vec2){a.x - b.x, a.y - b.y};
}

static Vec2 rotate_point(Vec2 point, double degrees)
{
	Vec2 axis = direction(degrees);
	return (Vec2){point.x * axis.x - point.y * axis.y,
				  point.x * axis.y + point.y * axis.x};
}

static Segment component_segment(const LabComponent *component, double half_length)
{
	Vec2 offset = rotate_point((Vec2){half_length, 0}, component->rotation_deg);
	return (Segment){subtract(component->position, offset), add(component->position, offset)};
}

static double lens_curvature_radius(const LabComponent *component)
{
	return component->curvature_radius;
}

static OpticalLens component_lens(const LabComponent *component)
{
	return (OpticalLens){
		.center = component->position,
		.axis = direction(component->rotation_deg),
		.half_aperture = LAB_LENS_HALF_APERTURE,
		.curvature_radius = lens_curvature_radius(component)
	};
}

static void obstacle_segments(const LabComponent *component, Segment edges[4])
{
	Vec2 corners[4] = {
		{-LAB_OBSTACLE_HALF_WIDTH, -LAB_OBSTACLE_HALF_HEIGHT},
		{ LAB_OBSTACLE_HALF_WIDTH, -LAB_OBSTACLE_HALF_HEIGHT},
		{ LAB_OBSTACLE_HALF_WIDTH,  LAB_OBSTACLE_HALF_HEIGHT},
		{-LAB_OBSTACLE_HALF_WIDTH,  LAB_OBSTACLE_HALF_HEIGHT}
	};

	for (int i = 0; i < 4; ++i) {
		corners[i] = add(component->position, rotate_point(corners[i], component->rotation_deg));
	}
	for (int i = 0; i < 4; ++i) {
		edges[i] = (Segment){corners[i], corners[(i + 1) % 4]};
	}
}

static bool inside_rect(Vec2 point, Rect rect)
{
	return point.x >= rect.left && point.x <= rect.right &&
		   point.y >= rect.top && point.y <= rect.bottom;
}

static void update_beam(DebugLab *lab)
{
	Segment mirrors[LAB_MAX_COMPONENTS];
	OpticalSensor sensors[LAB_MAX_COMPONENTS];
	OpticalLens lenses[MAX_OPTICAL_LENSES];
	Segment obstacle_edges[LAB_MAX_COMPONENTS * 4];
	Ray rays[MAX_OPTICAL_RAYS];
	OpticsScene scene = {
		.bounds = lab_board,
		.barrier = {0, 0, 0, 0},
		.mirrors = mirrors,
		.sensors = sensors,
		.obstacle_edges = obstacle_edges,
		.lenses = lenses
	};
	Vec2 emitter_direction = direction(lab->emitter.rotation_deg);
	int ray_count = optics_emit_parallel_rays(lab->emitter.position, emitter_direction,
											 lab->beam_width, lab->ray_count,
											 lab->emitter_power, rays);

	for (int i = 0; i < lab->mirror_count; ++i) {
		mirrors[scene.mirror_count++] = component_segment(&lab->mirrors[i], LAB_MIRROR_HALF_LENGTH);
	}
	for (int i = 0; i < LAB_MAX_COMPONENTS; ++i) {
		lab->sensor_power[i] = 0.0;
		lab->sensor_ray_count[i] = 0;
	}
	for (int i = 0; i < lab->sensor_count; ++i) {
		sensors[scene.sensor_count++] = (OpticalSensor){
			component_segment(&lab->sensors[i], LAB_SENSOR_HALF_LENGTH)};
	}
	for (int i = 0; i < lab->obstacle_count; ++i) {
		obstacle_segments(&lab->obstacles[i], &obstacle_edges[scene.obstacle_edge_count]);
		scene.obstacle_edge_count += 4;
	}
	for (int i = 0; i < lab->lens_count; ++i) {
		lenses[scene.lens_count++] = component_lens(&lab->lenses[i]);
	}
	for (int i = 0; i < ray_count; ++i) {
		lab->ray_beams[i] = inside_rect(rays[i].origin, lab_board)
			? optics_trace(&scene, rays[i])
			: (Beam){.power = rays[i].power, .hit_sensor_index = -1};
		optics_accumulate_sensor_power(&lab->ray_beams[i], lab->sensor_power,
								  lab->sensor_count);
		int sensor = lab->ray_beams[i].hit_sensor_index;
		if (lab->ray_beams[i].last_hit == HIT_SENSOR && sensor >= 0 &&
			sensor < lab->sensor_count)
			++lab->sensor_ray_count[sensor];
	}
	lab->beam = ray_count > 0 ? lab->ray_beams[0] : (Beam){.hit_sensor_index = -1};
}

bool debug_lab_has_active_sensor(const DebugLab *lab)
{
	for (int i = 0; i < lab->sensor_count; ++i) {
		if (lab->sensor_power[i] > 0.0 &&
			lab->sensor_power[i] + 1e-9 >= lab->sensor_minimum_power[i]) return true;
	}
	return false;
}

void debug_lab_init(DebugLab *lab)
{
	*lab = (DebugLab){
		.emitter = {{85, 320}, 0, 0.0, 0.0},
		.emitter_power = 1.0,
		.beam_width = 80,
		.ray_count = 1,
		.mirror_count = 1,
		.sensor_count = 1,
		.selected_type = LAB_COMPONENT_NONE,
		.selected_index = -1
	};
	lab->mirrors[0] = (LabComponent){{360, 320}, 45, LAB_LENS_CONVERGING, 0.0};
	lab->sensors[0] = (LabComponent){{360, 430}, 0, LAB_LENS_CONVERGING, 0.0};
	lab->sensor_minimum_power[0] = 0.1;
	update_beam(lab);
}

static LabComponent *selected_component(DebugLab *lab)
{
	switch (lab->selected_type) {
	case LAB_COMPONENT_EMITTER: return &lab->emitter;
	case LAB_COMPONENT_MIRROR:
		return lab->selected_index >= 0 && lab->selected_index < lab->mirror_count
			? &lab->mirrors[lab->selected_index] : NULL;
	case LAB_COMPONENT_SENSOR:
		return lab->selected_index >= 0 && lab->selected_index < lab->sensor_count
			? &lab->sensors[lab->selected_index] : NULL;
	case LAB_COMPONENT_OBSTACLE:
		return lab->selected_index >= 0 && lab->selected_index < lab->obstacle_count
			? &lab->obstacles[lab->selected_index] : NULL;
	case LAB_COMPONENT_LENS:
		return lab->selected_index >= 0 && lab->selected_index < lab->lens_count
			? &lab->lenses[lab->selected_index] : NULL;
	case LAB_COMPONENT_NONE: return NULL;
	}
	return NULL;
}

static const LabComponent *selected_component_const(const DebugLab *lab)
{
	switch (lab->selected_type) {
	case LAB_COMPONENT_EMITTER: return &lab->emitter;
	case LAB_COMPONENT_MIRROR:
		return lab->selected_index >= 0 && lab->selected_index < lab->mirror_count
			? &lab->mirrors[lab->selected_index] : NULL;
	case LAB_COMPONENT_SENSOR:
		return lab->selected_index >= 0 && lab->selected_index < lab->sensor_count
			? &lab->sensors[lab->selected_index] : NULL;
	case LAB_COMPONENT_OBSTACLE:
		return lab->selected_index >= 0 && lab->selected_index < lab->obstacle_count
			? &lab->obstacles[lab->selected_index] : NULL;
	case LAB_COMPONENT_LENS:
		return lab->selected_index >= 0 && lab->selected_index < lab->lens_count
			? &lab->lenses[lab->selected_index] : NULL;
	case LAB_COMPONENT_NONE: return NULL;
	}
	return NULL;
}

static bool near_segment(Vec2 point, Segment segment, double radius)
{
	Vec2 edge = subtract(segment.end, segment.start);
	double length_squared = edge.x * edge.x + edge.y * edge.y;
	double t = ((point.x - segment.start.x) * edge.x + (point.y - segment.start.y) * edge.y)
			   / length_squared;
	Vec2 closest;

	t = fmax(0.0, fmin(1.0, t));
	closest = add(segment.start, (Vec2){edge.x * t, edge.y * t});
	return hypot(point.x - closest.x, point.y - closest.y) <= radius;
}

static bool component_hit(LabComponentType type, const LabComponent *component, Vec2 point)
{
	Vec2 local = rotate_point(subtract(point, component->position), -component->rotation_deg);
	switch (type) {
	case LAB_COMPONENT_EMITTER:
		return fabs(local.x) <= 23 && fabs(local.y) <= 16;
	case LAB_COMPONENT_MIRROR:
		return near_segment(point, component_segment(component, LAB_MIRROR_HALF_LENGTH), 12);
	case LAB_COMPONENT_SENSOR:
		return near_segment(point, component_segment(component, LAB_SENSOR_HALF_LENGTH), 12);
	case LAB_COMPONENT_OBSTACLE:
			return fabs(local.x) <= LAB_OBSTACLE_HALF_WIDTH &&
				   fabs(local.y) <= LAB_OBSTACLE_HALF_HEIGHT;
	case LAB_COMPONENT_LENS: {
		Segment aperture;
		OpticalLens lens = component_lens(component);
		return optics_lens_aperture(&lens, &aperture) && near_segment(point, aperture, 12);
	}
	case LAB_COMPONENT_NONE: return false;
	}
	return false;
}

static bool select_at(DebugLab *lab, Vec2 point)
{
	if (component_hit(LAB_COMPONENT_EMITTER, &lab->emitter, point)) {
		lab->selected_type = LAB_COMPONENT_EMITTER;
		lab->selected_index = 0;
		return true;
	}
	for (int i = lab->obstacle_count - 1; i >= 0; --i) {
		if (component_hit(LAB_COMPONENT_OBSTACLE, &lab->obstacles[i], point)) {
			lab->selected_type = LAB_COMPONENT_OBSTACLE;
			lab->selected_index = i;
			return true;
		}
	}
	for (int i = lab->lens_count - 1; i >= 0; --i) {
		if (component_hit(LAB_COMPONENT_LENS, &lab->lenses[i], point)) {
			lab->selected_type = LAB_COMPONENT_LENS;
			lab->selected_index = i;
			return true;
		}
	}
	for (int i = lab->sensor_count - 1; i >= 0; --i) {
		if (component_hit(LAB_COMPONENT_SENSOR, &lab->sensors[i], point)) {
			lab->selected_type = LAB_COMPONENT_SENSOR;
			lab->selected_index = i;
			return true;
		}
	}
	for (int i = lab->mirror_count - 1; i >= 0; --i) {
		if (component_hit(LAB_COMPONENT_MIRROR, &lab->mirrors[i], point)) {
			lab->selected_type = LAB_COMPONENT_MIRROR;
			lab->selected_index = i;
			return true;
		}
	}
	lab->selected_type = LAB_COMPONENT_NONE;
	lab->selected_index = -1;
	return false;
}

static void add_component(DebugLab *lab, LabComponentType type, LabLensType lens_type)
{
	LabComponent *items = NULL;
	int *count = NULL;
	double rotation = 0;

	if (type == LAB_COMPONENT_MIRROR) {
		items = lab->mirrors;
		count = &lab->mirror_count;
	} else if (type == LAB_COMPONENT_SENSOR) {
		items = lab->sensors;
		count = &lab->sensor_count;
		rotation = 90;
	} else if (type == LAB_COMPONENT_OBSTACLE) {
		items = lab->obstacles;
		count = &lab->obstacle_count;
	} else if (type == LAB_COMPONENT_LENS) {
		items = lab->lenses;
		count = &lab->lens_count;
	}
	int capacity = type == LAB_COMPONENT_LENS ? MAX_OPTICAL_LENSES : LAB_MAX_COMPONENTS;
	if (!items || *count >= capacity) return;

	int index = (*count)++;
	double curvature_radius = type == LAB_COMPONENT_LENS
		? (lens_type == LAB_LENS_DIVERGING ? -LAB_LENS_DEFAULT_RADIUS
												  : LAB_LENS_DEFAULT_RADIUS)
		: 0.0;
	items[index] = (LabComponent){{300 + (index % 4) * 55, 250 + (index % 3) * 48},
								  rotation, lens_type, curvature_radius};
	if (type == LAB_COMPONENT_SENSOR) lab->sensor_minimum_power[index] = 0.1;
	lab->selected_type = type;
	lab->selected_index = index;
	update_beam(lab);
}

static void remove_selected(DebugLab *lab)
{
	LabComponent *items = NULL;
	int *count = NULL;

	if (lab->selected_type == LAB_COMPONENT_MIRROR) {
		items = lab->mirrors;
		count = &lab->mirror_count;
	} else if (lab->selected_type == LAB_COMPONENT_SENSOR) {
		items = lab->sensors;
		count = &lab->sensor_count;
	} else if (lab->selected_type == LAB_COMPONENT_OBSTACLE) {
		items = lab->obstacles;
		count = &lab->obstacle_count;
	} else if (lab->selected_type == LAB_COMPONENT_LENS) {
		items = lab->lenses;
		count = &lab->lens_count;
	} else {
		return;
	}

	int removed = lab->selected_index;
	int last = --*count;
	if (removed != last) {
		items[removed] = items[last];
		if (lab->selected_index == last) lab->selected_index = removed;
	}
	lab->selected_type = LAB_COMPONENT_NONE;
	lab->selected_index = -1;
	update_beam(lab);
}

static void clamp_selected(DebugLab *lab, LabComponent *component)
{
	double margin_x = lab->selected_type == LAB_COMPONENT_OBSTACLE ? 36 :
		lab->selected_type == LAB_COMPONENT_LENS ? 36 : 24;
	double margin_y = lab->selected_type == LAB_COMPONENT_OBSTACLE ? 36 :
		lab->selected_type == LAB_COMPONENT_LENS ? 36 : 24;

	component->position.x = fmax(lab_board.left + margin_x,
								 fmin(lab_board.right - margin_x, component->position.x));
	component->position.y = fmax(lab_board.top + margin_y,
								 fmin(lab_board.bottom - margin_y, component->position.y));
}

static bool adjust_emitter_power(DebugLab *lab, double delta)
{
	double adjusted = fmax(0.0, fmin(lab_max_emitter_power, lab->emitter_power + delta));
	if (adjusted == lab->emitter_power) return false;
	lab->emitter_power = adjusted;
	update_beam(lab);
	return true;
}

static bool adjust_sensor_threshold(DebugLab *lab, double delta)
{
	if (lab->selected_type != LAB_COMPONENT_SENSOR || lab->selected_index < 0 ||
		lab->selected_index >= lab->sensor_count) return false;
	int sensor = lab->selected_index;
	double adjusted = fmax(0.0, fmin(lab_max_sensor_threshold,
		lab->sensor_minimum_power[sensor] + delta));
	if (adjusted == lab->sensor_minimum_power[sensor]) return false;
	lab->sensor_minimum_power[sensor] = adjusted;
	return true;
}

static bool adjust_lens_curvature(DebugLab *lab, double delta)
{
	if (lab->selected_type != LAB_COMPONENT_LENS || lab->selected_index < 0 ||
		lab->selected_index >= lab->lens_count) return false;
	LabComponent *lens = &lab->lenses[lab->selected_index];
	double magnitude = fmax(LAB_MIN_LENS_RADIUS, fmin(LAB_MAX_LENS_RADIUS,
		fabs(lens->curvature_radius) + delta));
	if (magnitude == fabs(lens->curvature_radius)) return false;
	lens->curvature_radius = lens->lens_type == LAB_LENS_DIVERGING ? -magnitude : magnitude;
	update_beam(lab);
	return true;
}

static bool lab_mouse_down(DebugLab *lab, Vec2 point)
{
	for (size_t i = 0; i < sizeof ray_count_buttons / sizeof ray_count_buttons[0]; ++i) {
		if (!inside_rect(point, ray_count_buttons[i])) continue;
		if (lab->ray_count != ray_count_options[i]) {
			lab->ray_count = ray_count_options[i];
			update_beam(lab);
		}
		return true;
	}
	if (inside_rect(point, width_decrease_button)) {
		if (lab->beam_width > LAB_MIN_BEAM_WIDTH) {
			lab->beam_width = fmax(LAB_MIN_BEAM_WIDTH,
									 lab->beam_width - LAB_BEAM_WIDTH_STEP);
			update_beam(lab);
		}
		return true;
	}
	if (inside_rect(point, width_increase_button)) {
		if (lab->beam_width < LAB_MAX_BEAM_WIDTH) {
			lab->beam_width = fmin(LAB_MAX_BEAM_WIDTH,
									 lab->beam_width + LAB_BEAM_WIDTH_STEP);
			update_beam(lab);
		}
		return true;
	}
	if (inside_rect(point, power_decrease_button)) {
		adjust_emitter_power(lab, -lab_emitter_power_step);
		return true;
	}
	if (inside_rect(point, power_increase_button)) {
		adjust_emitter_power(lab, lab_emitter_power_step);
		return true;
	}
	if (lab->selected_type == LAB_COMPONENT_SENSOR && inside_rect(point, threshold_decrease_button)) {
		adjust_sensor_threshold(lab, -lab_sensor_threshold_step);
		return true;
	}
	if (lab->selected_type == LAB_COMPONENT_SENSOR && inside_rect(point, threshold_increase_button)) {
		adjust_sensor_threshold(lab, lab_sensor_threshold_step);
		return true;
	}
	if (lab->selected_type == LAB_COMPONENT_LENS && inside_rect(point, curvature_decrease_button)) {
		adjust_lens_curvature(lab, -LAB_LENS_RADIUS_STEP);
		return true;
	}
	if (lab->selected_type == LAB_COMPONENT_LENS && inside_rect(point, curvature_increase_button)) {
		adjust_lens_curvature(lab, LAB_LENS_RADIUS_STEP);
		return true;
	}
	if (inside_rect(point, converging_lens_button)) {
		add_component(lab, LAB_COMPONENT_LENS, LAB_LENS_CONVERGING);
		return true;
	}
	if (inside_rect(point, diverging_lens_button)) {
		add_component(lab, LAB_COMPONENT_LENS, LAB_LENS_DIVERGING);
		return true;
	}
	for (size_t i = 0; i < sizeof lab_buttons / sizeof lab_buttons[0]; ++i) {
		if (!inside_rect(point, lab_buttons[i].bounds)) continue;
		if (lab_buttons[i].type == LAB_COMPONENT_NONE) debug_lab_init(lab);
		else add_component(lab, lab_buttons[i].type, LAB_LENS_CONVERGING);
		return true;
	}
	Vec2 board_point;
	if (!view_screen_to_board_area(point, &board_point) || !inside_rect(board_point, lab_board)) {
		lab->selected_type = LAB_COMPONENT_NONE;
		lab->selected_index = -1;
		return true;
	}
	select_at(lab, board_point);
	LabComponent *component = selected_component(lab);
	if (component) {
		lab->dragging = true;
		lab->drag_offset = subtract(component->position, board_point);
	}
	return true;
}

static bool lab_mouse_move(DebugLab *lab, Vec2 point)
{
	LabComponent *component;
	Vec2 board_point;
	if (!lab->dragging || !view_screen_to_board_area(point, &board_point)) return false;
	component = selected_component(lab);
	if (!component) {
		lab->dragging = false;
		return false;
	}
	Vec2 previous = component->position;
	component->position = add(board_point, lab->drag_offset);
	clamp_selected(lab, component);
	if (component->position.x == previous.x && component->position.y == previous.y) return false;
	update_beam(lab);
	return true;
}

bool debug_lab_handle(DebugLab *lab, const ALLEGRO_EVENT *event)
{
	if (event->type == ALLEGRO_EVENT_DISPLAY_SWITCH_OUT) {
		bool was_dragging = lab->dragging;
		lab->dragging = false;
		return was_dragging;
	}
	if (event->type == ALLEGRO_EVENT_KEY_DOWN) {
		if (event->keyboard.keycode == ALLEGRO_KEY_ESCAPE) return false;
		if (event->keyboard.repeat) return false;
		if (event->keyboard.keycode == ALLEGRO_KEY_DELETE) {
			remove_selected(lab);
			return true;
		}
		if (event->keyboard.keycode == ALLEGRO_KEY_Q || event->keyboard.keycode == ALLEGRO_KEY_E) {
			LabComponent *component = selected_component(lab);
			if (!component) return false;
			double turn = event->keyboard.keycode == ALLEGRO_KEY_Q ? -15.0 : 15.0;
			component->rotation_deg += turn;
			update_beam(lab);
			return true;
		}
	}
	if (event->type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN && event->mouse.button == 1) {
		return lab_mouse_down(lab, (Vec2){event->mouse.x, event->mouse.y});
	}
	if (event->type == ALLEGRO_EVENT_MOUSE_AXES) {
		return lab_mouse_move(lab, (Vec2){event->mouse.x, event->mouse.y});
	}
	if (event->type == ALLEGRO_EVENT_MOUSE_BUTTON_UP && event->mouse.button == 1 && lab->dragging) {
		lab_mouse_move(lab, (Vec2){event->mouse.x, event->mouse.y});
		lab->dragging = false;
		return true;
	}
	return false;
}

static void fill_rect(Rect rect, ALLEGRO_COLOR color)
{
	al_draw_filled_rectangle((float)rect.left, (float)rect.top,
							 (float)rect.right, (float)rect.bottom, color);
}

static void draw_obstacle(const LabComponent *component, const SceneView *view, ALLEGRO_COLOR color)
{
	ALLEGRO_TRANSFORM previous = *al_get_current_transform();
	ALLEGRO_TRANSFORM local;
	al_build_transform(&local, (float)component->position.x, (float)component->position.y, 1, 1,
					   (float)degrees_to_radians(component->rotation_deg));
	al_compose_transform(&local, &previous);
	al_use_transform(&local);
	view_draw_barrier(view, (Rect){-LAB_OBSTACLE_HALF_WIDTH, -LAB_OBSTACLE_HALF_HEIGHT,
								   LAB_OBSTACLE_HALF_WIDTH, LAB_OBSTACLE_HALF_HEIGHT}, color);
	al_use_transform(&previous);
}

static ALLEGRO_COLOR selection_color(bool selected)
{
	return selected ? al_map_rgb(255, 222, 130) : al_map_rgb(233, 242, 250);
}

static void draw_adjust_buttons(const ALLEGRO_FONT *font, Rect decrease, Rect increase,
								const SceneView *view, bool can_decrease, bool can_increase)
{
	view_draw_button(font, decrease, "−", view->pointer_position, view->pointer_valid,
					 view_button_held(view, decrease), can_decrease, BUTTON_SECONDARY, false);
	view_draw_button(font, increase, "+", view->pointer_position, view->pointer_valid,
					 view_button_held(view, increase), can_increase, BUTTON_SECONDARY, false);
}

static const char *component_name(LabComponentType type)
{
	switch (type) {
	case LAB_COMPONENT_EMITTER: return "Emissor";
	case LAB_COMPONENT_MIRROR: return "Espelho";
	case LAB_COMPONENT_SENSOR: return "Sensor";
	case LAB_COMPONENT_OBSTACLE: return "Obstáculo";
	case LAB_COMPONENT_LENS: return "Lente";
	case LAB_COMPONENT_NONE: return "Nenhum";
	}
	return "Nenhum";
}

static void draw_lab_button(const UiFonts *fonts, const SceneView *view, Rect bounds,
							const char *label, bool enabled, ButtonRole role, bool selected)
{
	view_draw_button(fonts->button, bounds, label, view->pointer_position, view->pointer_valid,
					 view_button_held(view, bounds), enabled, role, selected);
}

void debug_lab_draw(const DebugLab *lab, const UiFonts *fonts, const SceneView *view)
{
	bool guides = view->guides;
	ALLEGRO_COLOR text = al_map_rgb(233, 242, 250);
	ALLEGRO_COLOR muted = al_map_rgb(163, 185, 204);
	ALLEGRO_COLOR cyan = al_map_rgb(134, 220, 255);
	ALLEGRO_COLOR laser = al_map_rgb(255, 96, 91);
	ALLEGRO_COLOR sensor_color = al_map_rgb(116, 153, 183);
	Vec2 emitter_direction = direction(lab->emitter.rotation_deg);
	ViewTransform board_transform = view_board_transform();
	ALLEGRO_TRANSFORM previous = *al_get_current_transform();
	ALLEGRO_TRANSFORM board;

	al_clear_to_color(al_map_rgb(15, 24, 36));
	fill_rect((Rect){0, 0, LOGICAL_WIDTH, HEADER_HEIGHT}, al_map_rgb(20, 32, 46));
	al_draw_text(fonts->title, cyan, 30, 5, 0, "LABORATÓRIO DE ÓTICA");
	al_draw_text(fonts->auxiliary, muted, 32, 42, 0,
				 "Arraste componentes  ·  Q/E gira  ·  G alterna guias  ·  Delete remove");
	fill_rect((Rect){0, HEADER_HEIGHT, LOGICAL_WIDTH, HEADER_HEIGHT + 1},
			  al_map_rgb(60, 85, 109));

	al_build_transform(&board, board_transform.offset_x, board_transform.offset_y,
					   board_transform.scale, board_transform.scale, 0);
	al_compose_transform(&board, &previous);
	al_use_transform(&board);
	view_draw_workbench(lab_board);
	for (int i = 0; i < lab->obstacle_count; ++i)
		draw_obstacle(&lab->obstacles[i], view, selection_color(
			lab->selected_type == LAB_COMPONENT_OBSTACLE && lab->selected_index == i));
	for (int ray = 0; ray < lab->ray_count; ++ray) {
		const Beam *beam = &lab->ray_beams[ray];
		for (int i = 0; i < beam->segment_count; ++i) {
			Segment segment = beam->segments[i];
			al_draw_line((float)segment.start.x, (float)segment.start.y,
						 (float)segment.end.x, (float)segment.end.y, laser, 2.0f);
		}
		if (guides) view_draw_beam_guides(beam);
	}
	if (guides) {
		for (int i = 0; i < lab->lens_count; ++i) {
			OpticalLens lens = component_lens(&lab->lenses[i]);
			bool label = lab->lens_count == 1 || (lab->selected_type == LAB_COMPONENT_LENS &&
						 lab->selected_index == i);
			view_draw_lens_focus_guide(&lens, emitter_direction, lab_board, label ? fonts->auxiliary : NULL);
		}
	}
	view_draw_emitter(view, lab->emitter.position, emitter_direction,
					  lab->ray_count > 1 ? lab->beam_width : 0,
					  selection_color(lab->selected_type == LAB_COMPONENT_EMITTER), laser);
	for (int i = 0; i < lab->mirror_count; ++i)
		view_draw_mirror(component_segment(&lab->mirrors[i], LAB_MIRROR_HALF_LENGTH),
						 selection_color(lab->selected_type == LAB_COMPONENT_MIRROR &&
										 lab->selected_index == i));
	for (int i = 0; i < lab->lens_count; ++i) {
		OpticalLens lens = component_lens(&lab->lenses[i]);
		view_draw_optical_lens(&lens, selection_color(
			lab->selected_type == LAB_COMPONENT_LENS && lab->selected_index == i));
	}
	for (int i = 0; i < lab->sensor_count; ++i) {
		bool active = lab->sensor_power[i] > 0.0 &&
			lab->sensor_power[i] + 1e-9 >= lab->sensor_minimum_power[i];
		ALLEGRO_COLOR color = active ? al_map_rgb(255, 222, 130) : sensor_color;
		if (!active && lab->selected_type == LAB_COMPONENT_SENSOR &&
			lab->selected_index == i) color = cyan;
		const LabComponent *sensor = &lab->sensors[i];
		Segment segment = component_segment(sensor, LAB_SENSOR_HALF_LENGTH);
		view_draw_sensor_display(view, add(sensor->position,
			rotate_point((Vec2){0, 14}, sensor->rotation_deg)), active);
		al_draw_line(segment.start.x, segment.start.y, segment.end.x, segment.end.y, color, 5.0f);
		char received[24];
		view_format_decimal(received, sizeof received, lab->sensor_power[i], 2);
		al_draw_textf(fonts->auxiliary, color, (float)lab->sensors[i].position.x,
					  (float)lab->sensors[i].position.y - 21, ALLEGRO_ALIGN_CENTRE,
					  "S%d  %s u · %d %s", i + 1, received,
					  lab->sensor_ray_count[i], lab->sensor_ray_count[i] == 1 ? "raio" : "raios");
	}
	al_use_transform(&previous);

	fill_rect((Rect){PANEL_LEFT, HEADER_HEIGHT + 8, PANEL_RIGHT, INVENTORY_BAR_TOP - 8},
			  al_map_rgb(20, 32, 46));
	al_draw_rectangle(PANEL_LEFT, HEADER_HEIGHT + 8, PANEL_RIGHT, INVENTORY_BAR_TOP - 8,
					  al_map_rgb(60, 85, 109), 1.0f);
	float left = PANEL_LEFT + PANEL_PADDING;
	al_draw_text(fonts->title, cyan, left, 102, 0, "EMISSOR");
	al_draw_text(fonts->auxiliary, muted, left, 137, 0, "Raios paralelos");
	for (size_t i = 0; i < sizeof ray_count_buttons / sizeof ray_count_buttons[0]; ++i) {
		char count[4];
		(void)snprintf(count, sizeof count, "%d", ray_count_options[i]);
		draw_lab_button(fonts, view, ray_count_buttons[i], count, true, BUTTON_SECONDARY,
					lab->ray_count == ray_count_options[i]);
	}
	char emitted[24];
	view_format_decimal(emitted, sizeof emitted, lab->emitter_power, 2);
	al_draw_textf(fonts->body, text, left, 210, 0, "Potência emitida  %s u", emitted);
	draw_adjust_buttons(fonts->body, power_decrease_button, power_increase_button, view,
					lab->emitter_power > 0.0, lab->emitter_power < lab_max_emitter_power);
	al_draw_textf(fonts->body, text, left, 270, 0, "Largura do feixe  %.0f u", lab->beam_width);
	draw_adjust_buttons(fonts->body, width_decrease_button, width_increase_button, view,
					lab->beam_width > LAB_MIN_BEAM_WIDTH, lab->beam_width < LAB_MAX_BEAM_WIDTH);

	const LabComponent *selected = selected_component_const(lab);
	bool sensor_selected = lab->selected_type == LAB_COMPONENT_SENSOR && selected;
	bool lens_selected = lab->selected_type == LAB_COMPONENT_LENS && selected;
	al_draw_text(fonts->title, cyan, left, 336, 0, "COMPONENTE SELECIONADO");
	if (sensor_selected) {
		int sensor = lab->selected_index;
		double power = lab->sensor_power[sensor];
		double minimum = lab->sensor_minimum_power[sensor];
		char threshold[24];
		char received[24];
		view_format_decimal(threshold, sizeof threshold, minimum, 2);
		view_format_decimal(received, sizeof received, power, 2);
		al_draw_textf(fonts->body, text, left, 370, 0, "Sensor %d  ·  mínimo %s u",
					  sensor + 1, threshold);
		draw_adjust_buttons(fonts->body, threshold_decrease_button,
						threshold_increase_button, view,
						lab->sensor_minimum_power[sensor] > 0.0,
						lab->sensor_minimum_power[sensor] < lab_max_sensor_threshold);
		if (lab->emitter_power > 0.0) {
			char percent[24];
			view_format_decimal(percent, sizeof percent, 100 * power / lab->emitter_power, 1);
			al_draw_textf(fonts->auxiliary, muted, left, 444, 0,
						  "Recebida  %s u · %s%% da emissão", received, percent);
		} else {
			al_draw_textf(fonts->auxiliary, muted, left, 444, 0, "Recebida  %s u", received);
		}
		int rays = lab->sensor_ray_count[sensor];
		al_draw_textf(fonts->auxiliary, muted, left, 462, 0, "%d %s · %s",
					  rays, rays == 1 ? "raio" : "raios",
					  power > 0.0 && power + 1e-9 >= minimum ? "SUFICIENTE" : "INSUFICIENTE");
	} else if (lens_selected) {
		OpticalLens lens = component_lens(selected);
		al_draw_textf(fonts->body, text, left, 370, 0, "Curvatura  R = %+.0f u",
					  lens.curvature_radius);
		draw_adjust_buttons(fonts->body, curvature_decrease_button,
						curvature_increase_button, view,
						fabs(lens.curvature_radius) > LAB_MIN_LENS_RADIUS,
						fabs(lens.curvature_radius) < LAB_MAX_LENS_RADIUS);
		double focal = optics_lens_focal_length(lens.curvature_radius);
		al_draw_textf(fonts->auxiliary, muted, left, 444, 0,
					  "Foco %s  ·  f = %+.0f u", focal < 0 ? "virtual" : "real", focal);
	} else if (selected) {
		al_draw_textf(fonts->body, text, left, 370, 0, "%s  ·  rotação %.0f°",
					  component_name(lab->selected_type), selected->rotation_deg);
		al_draw_textf(fonts->auxiliary, muted, left, 400, 0,
					  "Reflexões do raio 1: %d", lab->beam.reflection_count);
	} else {
		al_draw_text(fonts->body, muted, left, 370, 0,
					 "Selecione um sensor ou lente para ajustar.");
	}
	al_draw_text(fonts->auxiliary, muted, left, 488, 0,
				 "G mostra eixo óptico e foco real ou virtual.");
	al_draw_text(fonts->auxiliary, muted, left, 510, 0,
				 "F9 volta ao jogo  ·  Esc encerra");

	fill_rect((Rect){LAB_BUTTON_LEFT, LAB_BUTTON_FIRST_TOP - 12, LAB_BUTTON_RIGHT,
					 INVENTORY_BAR_BOTTOM}, al_map_rgb(20, 32, 46));
	al_draw_text(fonts->auxiliary, cyan, LAB_BUTTON_LEFT, 574, 0, "FERRAMENTAS DE CRIAÇÃO");
	const Rect lens_buttons[] = {converging_lens_button, diverging_lens_button};
	const char *lens_labels[] = {"NOVA LENTE\nCONVERGENTE", "NOVA LENTE\nDIVERGENTE"};
	for (int i = 0; i < 2; ++i)
		draw_lab_button(fonts, view, lens_buttons[i], lens_labels[i],
					lab->lens_count < MAX_OPTICAL_LENSES, BUTTON_PRIMARY, false);
	for (size_t i = 0; i < sizeof lab_buttons / sizeof lab_buttons[0]; ++i) {
		bool enabled = lab_buttons[i].type == LAB_COMPONENT_NONE ||
			(lab_buttons[i].type == LAB_COMPONENT_MIRROR && lab->mirror_count < LAB_MAX_COMPONENTS) ||
			(lab_buttons[i].type == LAB_COMPONENT_SENSOR && lab->sensor_count < LAB_MAX_COMPONENTS) ||
			(lab_buttons[i].type == LAB_COMPONENT_OBSTACLE && lab->obstacle_count < LAB_MAX_COMPONENTS);
		ButtonRole role = lab_buttons[i].type == LAB_COMPONENT_NONE ? BUTTON_NAVIGATION : BUTTON_PRIMARY;
		draw_lab_button(fonts, view, lab_buttons[i].bounds, lab_buttons[i].label, enabled, role, false);
	}
	al_draw_text(fonts->auxiliary, muted, LAB_BUTTON_LEFT, 674, 0,
				 "Crie espelhos, sensores, lentes e obstáculos; restaurar repõe a bancada inicial.");
}
