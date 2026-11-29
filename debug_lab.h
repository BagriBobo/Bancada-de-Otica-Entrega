#ifndef DEBUG_LAB_H
#define DEBUG_LAB_H

#include <allegro5/allegro.h>

#include "optics.h"
#include "view.h"

enum { LAB_MAX_COMPONENTS = MAX_OPTICAL_SENSORS };

typedef enum {
	LAB_COMPONENT_NONE,
	LAB_COMPONENT_EMITTER,
	LAB_COMPONENT_MIRROR,
	LAB_COMPONENT_SENSOR,
	LAB_COMPONENT_OBSTACLE,
	LAB_COMPONENT_LENS
} LabComponentType;

typedef enum {
	LAB_LENS_CONVERGING,
	LAB_LENS_DIVERGING
} LabLensType;

typedef struct {
	Vec2 position;
	double rotation_deg;
	LabLensType lens_type;
	double curvature_radius;
} LabComponent;

typedef struct DebugLab {
	LabComponent emitter;
	double emitter_power;
	double beam_width;
	int ray_count;
	Beam ray_beams[MAX_OPTICAL_RAYS];
	LabComponent mirrors[LAB_MAX_COMPONENTS];
	LabComponent sensors[LAB_MAX_COMPONENTS];
	double sensor_power[LAB_MAX_COMPONENTS];
	double sensor_minimum_power[LAB_MAX_COMPONENTS];
	int sensor_ray_count[LAB_MAX_COMPONENTS];
	LabComponent obstacles[LAB_MAX_COMPONENTS];
	LabComponent lenses[MAX_OPTICAL_LENSES];
	int mirror_count;
	int sensor_count;
	int obstacle_count;
	int lens_count;
	LabComponentType selected_type;
	int selected_index;
	bool dragging;
	Vec2 drag_offset;
	Beam beam;
} DebugLab;

void debug_lab_init(DebugLab *lab);
bool debug_lab_has_active_sensor(const DebugLab *lab);
bool debug_lab_handle(DebugLab *lab, const ALLEGRO_EVENT *event);
void debug_lab_draw(const DebugLab *lab, const UiFonts *fonts, const SceneView *view);

#endif
