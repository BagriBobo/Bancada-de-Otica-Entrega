#include "../debug_lab.h"
#include "../view.h"

#include <allegro5/allegro_primitives.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static void check(bool passed, const char *description)
{
	if (!passed) {
		fprintf(stderr, "FALHOU: %s\n", description);
		exit(EXIT_FAILURE);
	}
	printf("OK: %s\n", description);
}

static Vec2 test_input_point(int x, int y)
{
	if (y == 522) {
		int option = x < LAB_BUTTON_LEFT + 60 ? 0 :
			x < LAB_BUTTON_LEFT + 156 ? 1 : x < LAB_BUTTON_LEFT + 220 ? 2 : 3;
		return (Vec2){PANEL_LEFT + PANEL_PADDING + 31 + option * 70, 179};
	}
	if (y == 550) return (Vec2){x < LAB_BUTTON_LEFT + 100 ? PANEL_LEFT + PANEL_PADDING + 24 :
		PANEL_RIGHT - PANEL_PADDING - 24, 308};
	if (y == 588) return (Vec2){x < LAB_BUTTON_LEFT + 100 ? PANEL_LEFT + PANEL_PADDING + 24 :
		PANEL_RIGHT - PANEL_PADDING - 24, 248};
	if (y == 626 || y == 664)
		return (Vec2){x < LAB_BUTTON_LEFT + 100 ? PANEL_LEFT + PANEL_PADDING + 24 :
			PANEL_RIGHT - PANEL_PADDING - 24, 416};
	if (y == LAB_BUTTON_FIRST_TOP + 27 || y == LAB_BUTTON_FIRST_TOP + 89 ||
		y == LAB_BUTTON_FIRST_TOP + 151 || y == LAB_BUTTON_FIRST_TOP + 213) {
		int tool = y == LAB_BUTTON_FIRST_TOP + 213 ? 5 :
			(y - LAB_BUTTON_FIRST_TOP - 27) / (LAB_BUTTON_HEIGHT + LAB_BUTTON_GAP);
		int tool_width = (LAB_BUTTON_RIGHT - LAB_BUTTON_LEFT - 5 * LAB_BUTTON_GAP) / 6;
		return (Vec2){LAB_BUTTON_LEFT + tool * (tool_width + LAB_BUTTON_GAP) + tool_width / 2,
			LAB_BUTTON_FIRST_TOP + LAB_BUTTON_HEIGHT / 2};
	}
	if (y == LAB_LENS_BUTTON_TOP + 24)
		return (Vec2){x < LAB_BUTTON_LEFT + 100 ? LAB_BUTTON_LEFT + 510 :
			LAB_BUTTON_LEFT + 658, LAB_LENS_BUTTON_TOP + LAB_BUTTON_HEIGHT / 2};
	if (x >= 40 && x <= 760 && y >= 106 && y <= 458)
		return view_board_to_screen((Vec2){x, y});
	return (Vec2){x, y};
}

static bool mouse_click(DebugLab *lab, int x, int y)
{
	Vec2 point = test_input_point(x, y);
	ALLEGRO_EVENT event = {.mouse = {.type = ALLEGRO_EVENT_MOUSE_BUTTON_DOWN,
									.button = 1, .x = (int)point.x, .y = (int)point.y}};
	bool result = debug_lab_handle(lab, &event);
	event.mouse.type = ALLEGRO_EVENT_MOUSE_BUTTON_UP;
	debug_lab_handle(lab, &event);
	return result;
}

static void mouse_drag(DebugLab *lab, int start_x, int start_y, int end_x, int end_y)
{
	Vec2 start = test_input_point(start_x, start_y);
	Vec2 end = test_input_point(end_x, end_y);
	ALLEGRO_EVENT event = {.mouse = {.type = ALLEGRO_EVENT_MOUSE_BUTTON_DOWN,
									.button = 1, .x = (int)start.x, .y = (int)start.y}};
	debug_lab_handle(lab, &event);
	event.mouse.type = ALLEGRO_EVENT_MOUSE_AXES;
	event.mouse.x = (int)end.x;
	event.mouse.y = (int)end.y;
	debug_lab_handle(lab, &event);
	event.mouse.type = ALLEGRO_EVENT_MOUSE_BUTTON_UP;
	event.mouse.button = 1;
	debug_lab_handle(lab, &event);
}

static void key(DebugLab *lab, int keycode)
{
	ALLEGRO_EVENT event = {.keyboard = {.type = ALLEGRO_EVENT_KEY_DOWN, .keycode = keycode}};
	debug_lab_handle(lab, &event);
}

static double emitted_power(const DebugLab *lab)
{
	double total = 0.0;
	for (int i = 0; i < lab->ray_count; ++i) total += lab->ray_beams[i].power;
	return total;
}

static Vec2 rendered_board_point(double x, double y)
{
	ViewTransform window = view_transform_for_size(1600, 900);
	Vec2 point = view_board_to_screen((Vec2){x, y});
	return (Vec2){window.offset_x + window.scale * point.x,
		window.offset_y + window.scale * point.y};
}

static bool rendered_color_near(Vec2 point, int radius_x, int radius_y,
							unsigned char r, unsigned char g, unsigned char b)
{
	for (int y = (int)point.y - radius_y; y <= (int)point.y + radius_y; ++y) {
		for (int x = (int)point.x - radius_x; x <= (int)point.x + radius_x; ++x) {
			unsigned char actual_r, actual_g, actual_b;
			al_unmap_rgb(al_get_pixel(al_get_target_bitmap(), x, y),
						 &actual_r, &actual_g, &actual_b);
			if (actual_r == r && actual_g == g && actual_b == b) return true;
		}
	}
	return false;
}

int main(void)
{
	DebugLab lab;
	debug_lab_init(&lab);
	mouse_click(&lab, LAB_BUTTON_LEFT + 220, 522);
	for (int i = 0; i < 8; ++i) mouse_click(&lab, LAB_BUTTON_RIGHT - 24, 550);
	mouse_drag(&lab, 85, 320, 85, 130);
	double lost_power = 0.0;
	for (int i = 0; i < lab.ray_count; ++i) {
		if (lab.ray_beams[i].segment_count == 0) lost_power += lab.ray_beams[i].power;
	}
	check(lab.beam_width == 160 && lab.ray_beams[0].segment_count == 0 &&
		  lab.ray_beams[0].hit_sensor_index == -1 && lab.ray_beams[14].segment_count > 0 &&
		  fabs(emitted_power(&lab) - 1.0) < 1e-12 && lost_power > 0.0 &&
		  lab.sensor_power[0] < 1.0,
		  "raios fora da bancada perdem potencia sem renormalizar o feixe");
	debug_lab_init(&lab);
	check(lab.beam.reflection_count == 1 && lab.beam.last_hit == HIT_SENSOR &&
		  lab.beam.hit_sensor_index == 0 && lab.sensor_power[0] == 1.0,
		  "laboratorio identifica e ativa o sensor atingido apos uma reflexao");
	check(lab.ray_count == 1 && lab.beam_width == 80 && sizeof lab < 16384 &&
		  emitted_power(&lab) == 1.0 && lab.sensor_power[0] == 1.0 &&
		  lab.sensor_ray_count[0] == 1 && lab.sensor_minimum_power[0] == 0.1,
		  "emissor de um raio preserva potencia total e agrega a leitura do sensor");
	mouse_click(&lab, LAB_BUTTON_RIGHT - 24, 588);
	check(fabs(lab.emitter_power - 1.1) < 1e-12 &&
		  fabs(emitted_power(&lab) - 1.1) < 1e-12 &&
		  fabs(lab.sensor_power[0] - 1.1) < 1e-12,
		  "potencia total ajustavel atualiza o raio e a leitura sem renormalizar");
	for (int i = 0; i < 20; ++i) mouse_click(&lab, LAB_BUTTON_RIGHT - 24, 588);
	check(lab.emitter_power == 2.0 && fabs(emitted_power(&lab) - 2.0) < 1e-12,
		  "potencia do emissor respeita o limite superior de 2.0");
	for (int i = 0; i < 30; ++i) mouse_click(&lab, LAB_BUTTON_LEFT + 24, 588);
	check(lab.emitter_power == 0.0 && emitted_power(&lab) == 0.0 &&
		  lab.sensor_power[0] == 0.0 && !debug_lab_has_active_sensor(&lab),
		  "potencia do emissor respeita zero sem manter sensores ativos");
	for (int i = 0; i < 10; ++i) mouse_click(&lab, LAB_BUTTON_RIGHT - 24, 588);
	mouse_click(&lab, 360, 430);
	mouse_click(&lab, LAB_BUTTON_RIGHT - 24, 626);
	check(lab.selected_type == LAB_COMPONENT_SENSOR &&
		  fabs(lab.sensor_minimum_power[0] - 0.15) < 1e-12 &&
		  debug_lab_has_active_sensor(&lab),
		  "limiar ajustavel pertence ao sensor selecionado e controla sua ativacao");
	for (int i = 0; i < 20; ++i) mouse_click(&lab, LAB_BUTTON_RIGHT - 24, 626);
	check(fabs(lab.sensor_minimum_power[0] - 1.15) < 1e-12 &&
		  !debug_lab_has_active_sensor(&lab),
		  "sensor fica inativo quando a potencia recebida nao alcanca seu limiar");
	for (int i = 0; i < 40; ++i) mouse_click(&lab, LAB_BUTTON_LEFT + 24, 626);
	check(lab.sensor_minimum_power[0] == 0.0 && debug_lab_has_active_sensor(&lab),
		  "limiar do sensor respeita o limite inferior zero");
	mouse_click(&lab, LAB_BUTTON_RIGHT - 24, 550);
	mouse_click(&lab, LAB_BUTTON_LEFT + 24, 550);
	check(fabs(lab.sensor_power[0] - 1.0) < 1e-12,
		  "medicoes repetidas zeram a leitura antes de recalcular o feixe");
	mouse_click(&lab, LAB_BUTTON_LEFT + 92, 522);
	int rays_at_sensor = 0;
	double summed_sensor_power = 0.0;
	for (int i = 0; i < lab.ray_count; ++i) {
		if (lab.ray_beams[i].last_hit == HIT_SENSOR && lab.ray_beams[i].hit_sensor_index == 0) {
			++rays_at_sensor;
			summed_sensor_power += lab.ray_beams[i].power;
		}
	}
	check(lab.ray_count == 5 && fabs(emitted_power(&lab) - 1.0) < 1e-12 &&
		  fabs(lab.ray_beams[0].power - 0.2) < 1e-12 && rays_at_sensor > 0 &&
		  lab.sensor_ray_count[0] == rays_at_sensor &&
		  fabs(lab.sensor_power[0] - summed_sensor_power) < 1e-12,
		  "contagem e potencia do sensor correspondem somente aos raios que chegam");
	mouse_click(&lab, LAB_BUTTON_LEFT + 156, 522);
	check(lab.ray_count == 9 && fabs(emitted_power(&lab) - 1.0) < 1e-12 &&
		  fabs(lab.ray_beams[0].power - 1.0 / 9.0) < 1e-12 &&
		  lab.sensor_power[0] > 0.0,
		  "nove raios mantem potencia individual e leitura do sensor");
	mouse_click(&lab, LAB_BUTTON_LEFT + 220, 522);
	check(lab.ray_count == 15 && fabs(emitted_power(&lab) - 1.0) < 1e-12 &&
		  lab.ray_beams[0].segment_count > 0 && lab.ray_beams[14].segment_count > 0,
		  "painel ativa quinze raios e calcula todos os trajetos com potencia conservada");
	mouse_click(&lab, LAB_BUTTON_RIGHT - 24, 550);
	check(lab.beam_width == 90 && lab.ray_beams[0].segments[0].start.y == 275 &&
		  lab.ray_beams[14].segments[0].start.y == 365,
		  "controle de largura atualiza uniformemente as origens extremas");
	mouse_click(&lab, LAB_BUTTON_LEFT + 28, 522);
	mouse_click(&lab, LAB_BUTTON_LEFT + 24, 550);
	check(lab.ray_count == 1 && lab.beam_width == 80 &&
		  lab.ray_beams[0].segments[0].start.y == 320,
		  "selecionar um raio preserva o emissor original centralizado");

	mouse_click(&lab, (LAB_BUTTON_LEFT + LAB_BUTTON_RIGHT) / 2,
				LAB_BUTTON_FIRST_TOP + LAB_BUTTON_HEIGHT / 2);
	check(lab.mirror_count == 2 && lab.selected_type == LAB_COMPONENT_MIRROR,
		  "botao adiciona espelho e seleciona a nova peca");
	double angle = lab.mirrors[1].rotation_deg;
	key(&lab, ALLEGRO_KEY_E);
	check(lab.mirrors[1].rotation_deg == angle + 15,
		  "Q/E rotacionam componente selecionado no laboratorio");
	mouse_click(&lab, (LAB_BUTTON_LEFT + LAB_BUTTON_RIGHT) / 2,
				LAB_BUTTON_FIRST_TOP + LAB_BUTTON_HEIGHT + LAB_BUTTON_GAP + LAB_BUTTON_HEIGHT / 2);
	check(lab.sensor_count == 2 && lab.selected_type == LAB_COMPONENT_SENSOR &&
		  fabs(lab.sensor_power[1] - 1.0) < 1e-12 && lab.sensor_power[0] == 0.0 &&
		  debug_lab_has_active_sensor(&lab) && lab.beam.hit_sensor_index == 1,
		  "laboratorio credita somente o primeiro sensor atingido pelo raio");
	key(&lab, ALLEGRO_KEY_DELETE);
	check(lab.sensor_count == 1 && fabs(lab.sensor_power[0] - 1.0) < 1e-12 &&
		  lab.sensor_power[1] == 0.0 && lab.beam.hit_sensor_index == 0,
		  "remover sensor recalcula a potencia apenas para o sensor restante");
	mouse_drag(&lab, 360, 430, 500, 430);
	check(lab.sensor_count == 1 && lab.sensor_power[0] == 0.0 &&
		  !debug_lab_has_active_sensor(&lab) && lab.beam.hit_sensor_index == -1,
		  "nova medicao limpa potencia anterior quando o sensor sai da trajetoria");
	mouse_drag(&lab, 500, 430, 360, 430);
	check(fabs(lab.sensor_power[0] - 1.0) < 1e-12 && lab.beam.hit_sensor_index == 0,
		  "sensor volta a ativar quando a geometria o coloca no caminho do raio");
	mouse_click(&lab, (LAB_BUTTON_LEFT + LAB_BUTTON_RIGHT) / 2,
				LAB_BUTTON_FIRST_TOP + 2 * (LAB_BUTTON_HEIGHT + LAB_BUTTON_GAP) + LAB_BUTTON_HEIGHT / 2);
	check(lab.obstacle_count == 1 && lab.selected_type == LAB_COMPONENT_OBSTACLE,
		  "laboratorio permite adicionar obstaculos");
	key(&lab, ALLEGRO_KEY_DELETE);
	check(lab.obstacle_count == 0 && lab.selected_type == LAB_COMPONENT_NONE,
		  "Delete remove o componente selecionado sem afetar os demais");
	mouse_click(&lab, LAB_BUTTON_LEFT + 48, LAB_LENS_BUTTON_TOP + 24);
	check(lab.lens_count == 1 && lab.selected_type == LAB_COMPONENT_LENS &&
		  lab.lenses[0].lens_type == LAB_LENS_CONVERGING &&
		  optics_lens_focal_length(160.0) == 160.0 && lab.lenses[0].rotation_deg == 0.0,
		  "botao cria lente convergente horizontal com foco assinado positivo");
	mouse_click(&lab, LAB_BUTTON_RIGHT - 24, 664);
	OpticalLens adjusted_lens = {
		lab.lenses[0].position, {1, 0}, 32.0,
		lab.lenses[0].curvature_radius
	};
	check(lab.lenses[0].curvature_radius == 170.0 &&
		  optics_lens_focal_length(lab.lenses[0].curvature_radius) == 170.0 &&
		  optics_lens_aperture(&adjusted_lens, &(Segment){0}),
		  "curvatura ajusta o foco derivado e respeita a abertura da lente");
	for (int i = 0; i < 13; ++i) mouse_click(&lab, LAB_BUTTON_LEFT + 24, 664);
	check(lab.lenses[0].curvature_radius == 40.0 &&
		  optics_lens_focal_length(lab.lenses[0].curvature_radius) == 40.0,
		  "curvatura nao cruza o limite inferior de abertura mais oito pixels");
	mouse_click(&lab, LAB_BUTTON_LEFT + 24, 664);
	check(lab.lenses[0].curvature_radius == 40.0,
		  "curvatura nao pode invalidar a abertura da lente");
	for (int i = 0; i < 36; ++i) mouse_click(&lab, LAB_BUTTON_RIGHT - 24, 664);
	check(lab.lenses[0].curvature_radius == 400.0,
		  "curvatura respeita o limite superior de 400 pixels");
	mouse_click(&lab, LAB_BUTTON_RIGHT - 24, 664);
	check(lab.lenses[0].curvature_radius == 400.0,
		  "curvatura permanece dentro do limite superior");
	for (int i = 0; i < 24; ++i) mouse_click(&lab, LAB_BUTTON_LEFT + 24, 664);
	check(lab.lenses[0].curvature_radius == 160.0,
		  "curvatura pode retornar ao foco inicial sem alteracao independente de foco");
	mouse_drag(&lab, 300, 250, 200, 296);
	check(lab.beam.interaction_count >= 1 &&
		  fabs(lab.beam.segments[0].end.x - 200) < 1.0 &&
		  fabs(lab.beam.power - 1.0) < 1e-12,
		  "lente convergente entra no tracado sem alterar potencia do raio");
	key(&lab, ALLEGRO_KEY_E);
	check(lab.lenses[0].rotation_deg == 15.0,
		  "Q/E gira a lente selecionada e atualiza sua orientacao optica");
	key(&lab, ALLEGRO_KEY_DELETE);
	check(lab.lens_count == 0 && fabs(lab.sensor_power[0] - 1.0) < 1e-12,
		  "Delete remove lente e recalcula a leitura do sensor");
	mouse_click(&lab, LAB_BUTTON_RIGHT - 48, LAB_LENS_BUTTON_TOP + 24);
	check(lab.lens_count == 1 && lab.lenses[0].lens_type == LAB_LENS_DIVERGING &&
		  lab.lenses[0].curvature_radius == -160.0 &&
		  optics_lens_focal_length(lab.lenses[0].curvature_radius) == -160.0,
		  "botao cria lente divergente com foco assinado negativo");
	mouse_click(&lab, LAB_BUTTON_RIGHT - 24, 664);
	check(lab.lenses[0].curvature_radius == -170.0 &&
		  optics_lens_focal_length(lab.lenses[0].curvature_radius) == -170.0,
		  "ajuste preserva sinal divergente e deriva foco virtual da curvatura");
	key(&lab, ALLEGRO_KEY_DELETE);
	for (int i = 0; i < MAX_OPTICAL_LENSES; ++i)
		mouse_click(&lab, LAB_BUTTON_LEFT + 48, LAB_LENS_BUTTON_TOP + 24);
	check(lab.lens_count == MAX_OPTICAL_LENSES,
		  "sandbox armazena dezesseis lentes em vetor fixo");
	mouse_click(&lab, LAB_BUTTON_RIGHT - 48, LAB_LENS_BUTTON_TOP + 24);
	check(lab.lens_count == MAX_OPTICAL_LENSES,
		  "sandbox rejeita a decima setima lente sem exceder o vetor");
	mouse_click(&lab, (LAB_BUTTON_LEFT + LAB_BUTTON_RIGHT) / 2,
				LAB_BUTTON_FIRST_TOP + 3 * (LAB_BUTTON_HEIGHT + LAB_BUTTON_GAP) + LAB_BUTTON_HEIGHT / 2);
	check(lab.lens_count == 0 && lab.sensor_count == 1 &&
		  fabs(lab.sensor_power[0] - 1.0) < 1e-12,
		  "limpar remove as lentes e restaura a leitura do sensor");

	mouse_drag(&lab, 85, 320, 130, 330);
	check(fabs(lab.emitter.position.x - 130) < 1.0 &&
		  fabs(lab.emitter.position.y - 330) < 1.0,
		  "emissor acompanha o cursor ao arrastar");
	key(&lab, ALLEGRO_KEY_E);
	check(lab.emitter.rotation_deg == 15,
		  "emissor selecionado pode ser girado e recalcula o feixe");
	mouse_click(&lab, LAB_BUTTON_LEFT + 220, 522);
	clock_t started = clock();
	for (int i = 0; i < 1000; ++i) key(&lab, ALLEGRO_KEY_E);
	double elapsed = (double)(clock() - started) / (double)CLOCKS_PER_SEC;
	printf("INFO: 1000 atualizacoes com 15 raios em %.3f s; DebugLab ocupa %zu bytes\n",
		   elapsed, sizeof lab);
	check(lab.ray_count == MAX_OPTICAL_RAYS && elapsed < 5.0,
		  "mil atualizacoes com quinze raios respondem em menos de cinco segundos");
	mouse_click(&lab, LAB_BUTTON_LEFT + 28, 522);

	Vec2 drag_start = test_input_point(130, 330);
	Vec2 drag_move = test_input_point(165, 330);
	ALLEGRO_EVENT drag = {.mouse = {.type = ALLEGRO_EVENT_MOUSE_BUTTON_DOWN,
								   .button = 1, .x = (int)drag_start.x, .y = (int)drag_start.y}};
	debug_lab_handle(&lab, &drag);
	drag.mouse.type = ALLEGRO_EVENT_MOUSE_AXES;
	drag.mouse.x = (int)drag_move.x;
	debug_lab_handle(&lab, &drag);
	ALLEGRO_EVENT focus_out = {.type = ALLEGRO_EVENT_DISPLAY_SWITCH_OUT};
	check(lab.dragging && debug_lab_handle(&lab, &focus_out) && !lab.dragging &&
		  fabs(lab.emitter.position.x - 165) < 1.0 &&
		  fabs(lab.beam.segments[0].start.x - 165) < 1.0,
		  "perder o foco termina o arraste livre na ultima posicao aplicada");
	drag.mouse.x = (int)test_input_point(190, 330).x;
	check(!debug_lab_handle(&lab, &drag) && fabs(lab.emitter.position.x - 165) < 1.0,
		  "movimento posterior nao arrasta mais o componente do laboratorio");

	mouse_click(&lab, (LAB_BUTTON_LEFT + LAB_BUTTON_RIGHT) / 2,
				LAB_BUTTON_FIRST_TOP + 3 * (LAB_BUTTON_HEIGHT + LAB_BUTTON_GAP) + LAB_BUTTON_HEIGHT / 2);
	check(lab.mirror_count == 1 && lab.sensor_count == 1 && lab.obstacle_count == 0 &&
		  fabs(lab.emitter.position.x - 85) < 1e-12 && lab.beam.reflection_count == 1 &&
		  lab.beam.last_hit == HIT_SENSOR && lab.beam.hit_sensor_index == 0 &&
		  fabs(lab.sensor_power[0] - 1.0) < 1e-12,
		  "limpar restaura a bancada padrao e atualiza o trajeto do laser");

	check(al_init() && al_init_primitives_addon() && al_init_font_addon(),
		  "Allegro inicializa para testar desenho do laboratorio");
	al_set_new_bitmap_flags(ALLEGRO_MEMORY_BITMAP);
	ALLEGRO_BITMAP *frame = al_create_bitmap(1600, 900);
	ALLEGRO_FONT *font = al_create_builtin_font();
	UiFonts fonts = {font, font, font, font};
	SceneView view = {.guides = true};
	check(frame && font, "recursos de desenho em memoria estao prontos");
	al_set_target_bitmap(frame);
	mouse_click(&lab, LAB_BUTTON_LEFT + 220, 522);
	view_draw_lab_scaled(&lab, &fonts, &view, 1600, 900);
	unsigned char red, green, blue;
	al_unmap_rgb(al_get_pixel(frame, 500, 375), &red, &green, &blue);
	check(red == 25 && green == 40 && blue == 56,
		  "laboratorio e seus guias podem ser desenhados com escala de janela");
	bool first_edge_visible = rendered_color_near(rendered_board_point(250, 280), 4, 4,
										  255, 96, 91);
	check(first_edge_visible && rendered_color_near(rendered_board_point(250, 360), 4, 4,
												 255, 96, 91),
		  "renderiza simultaneamente as trajetorias dos raios das duas extremidades");
	mouse_click(&lab, LAB_BUTTON_LEFT + 48, LAB_LENS_BUTTON_TOP + 24);
	view.guides = false;
	view_draw_lab_scaled(&lab, &fonts, &view, 1600, 900);
	bool lens_contour_visible = rendered_color_near(rendered_board_point(300, 250), 14, 52,
													255, 222, 130);
	check(lens_contour_visible,
		  "contorno curvo da lente e renderizado na mesma escala da bancada");
	Vec2 real_focus = rendered_board_point(460, 250);
	bool focus_marker_visible = rendered_color_near(real_focus, 12, 12, 134, 220, 255);
	check(!focus_marker_visible,
		  "G desativado oculta o eixo optico e o foco real da lente");
	view.guides = true;
	view_draw_lab_scaled(&lab, &fonts, &view, 1600, 900);
	focus_marker_visible = rendered_color_near(real_focus, 12, 12, 134, 220, 255);
	check(focus_marker_visible,
		  "G ativado desenha eixo optico e marca o foco real");
	mouse_click(&lab, LAB_BUTTON_RIGHT - 48, LAB_LENS_BUTTON_TOP + 24);
	view_draw_lab_scaled(&lab, &fonts, &view, 1600, 900);
	focus_marker_visible = rendered_color_near(rendered_board_point(195, 298), 12, 12,
												  134, 220, 255);
	check(focus_marker_visible,
		  "guia da lente divergente marca o foco virtual no lado de entrada");
	al_destroy_font(font);
	al_destroy_bitmap(frame);
	al_uninstall_system();
	return EXIT_SUCCESS;
}
