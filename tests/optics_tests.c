#include "../optics.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static void check(bool passed, const char *description)
{
    if (!passed) {
        fprintf(stderr, "FALHOU: %s\n", description);
        exit(EXIT_FAILURE);
    }
    printf("OK: %s\n", description);
}

static bool near(double a, double b)
{
    return fabs(a - b) < 1e-7;
}

int main(void)
{
    Ray emitted[MAX_OPTICAL_RAYS];
    check(optics_emit_parallel_rays((Vec2){10, 50}, (Vec2){3, 0}, 40, 5, 1.0, emitted) == 5 &&
          near(emitted[0].origin.y, 30) && near(emitted[1].origin.y, 40) &&
          near(emitted[2].origin.y, 50) && near(emitted[3].origin.y, 60) &&
          near(emitted[4].origin.y, 70),
          "cinco origens distribuidas uniformemente no segmento perpendicular");
    bool parallel = true;
    for (int i = 0; i < 5; ++i) {
        parallel = parallel && near(emitted[i].direction.x, 1) &&
                   near(emitted[i].direction.y, 0);
    }
    check(parallel, "todos os raios emitidos inicialmente sao paralelos e normalizados");
    check(optics_emit_parallel_rays((Vec2){10, 50}, (Vec2){1, 0}, 40, 1, 1.0, emitted) == 1 &&
          near(emitted[0].origin.x, 10) && near(emitted[0].origin.y, 50) &&
          near(emitted[0].direction.x, 1) && near(emitted[0].power, 1.0),
          "um unico raio preserva origem e direcao do emissor existente");
    check(optics_emit_parallel_rays((Vec2){0, 0}, (Vec2){1, 0}, 10,
                                   MAX_OPTICAL_RAYS + 1, 1.0, emitted) == MAX_OPTICAL_RAYS &&
          optics_emit_parallel_rays((Vec2){0, 0}, (Vec2){0, 0}, 10, 1, 1.0, emitted) == 0,
          "emissao respeita o limite de raios e rejeita direcao nula");
    const int ray_counts[] = {1, 5, 9, 15};
    bool divided_power = true;
    for (int i = 0; i < (int)(sizeof ray_counts / sizeof ray_counts[0]); ++i) {
        double emitted_power = 0.0;
        int count = optics_emit_parallel_rays((Vec2){10, 50}, (Vec2){1, 0}, 80,
                                              ray_counts[i], 1.0, emitted);
        divided_power = divided_power && count == ray_counts[i];
        for (int ray = 0; ray < count; ++ray) {
            emitted_power += emitted[ray].power;
            divided_power = divided_power && near(emitted[ray].power, 1.0 / count);
        }
        divided_power = divided_power && near(emitted_power, 1.0);
    }
    check(divided_power, "potencia total e distribuida entre 1, 5, 9 e 15 raios");
    bool zero_power = optics_emit_parallel_rays((Vec2){10, 50}, (Vec2){1, 0}, 80,
                                                5, 0.0, emitted) == 5;
    for (int i = 0; i < 5; ++i) zero_power = zero_power && emitted[i].power == 0.0;
    check(zero_power && optics_emit_parallel_rays((Vec2){10, 50}, (Vec2){1, 0}, 80,
                                                  5, -1.0, emitted) == 0 &&
          optics_emit_parallel_rays((Vec2){10, 50}, (Vec2){1, 0}, 80,
                                   5, NAN, emitted) == 0 &&
          optics_emit_parallel_rays((Vec2){10, 50}, (Vec2){1, 0}, 80,
                                   5, INFINITY, emitted) == 0,
          "potencia zero e aceita; valores negativos e nao finitos sao rejeitados");

    Segment mirrors[2] = {{{40, 60}, {60, 40}}};
    OpticalSensor sensors[3] = {
        {{{85, 45}, {85, 55}}},
        {{{60, 45}, {60, 55}}}
    };
    OpticsScene scene = {
        .bounds = {0, 0, 100, 100},
        .barrier = {70, 40, 75, 60},
        .sensors = sensors,
        .sensor_count = 1,
        .mirrors = mirrors
    };
    Ray emitter = {{10, 50}, {1, 0}, 1.0};
    Beam beam = optics_trace(&scene, emitter);

    check(beam.last_hit == HIT_BARRIER && beam.hit_sensor_index == -1 &&
          beam.interaction_count == 0 && beam.power == emitter.power &&
          near(beam.segments[0].end.x, 70),
          "a divisoria intercepta o feixe e conserva sua potencia");
    emitter.origin.y = 20;
    beam = optics_trace(&scene, emitter);
    check(beam.last_hit == HIT_BOUNDARY && beam.hit_sensor_index == -1 &&
          near(beam.segments[0].end.x, 100),
          "sem sensor no caminho, o raio termina na borda sem indice atingido");
    emitter.origin.y = 50;
    scene.barrier = (Rect){70, 70, 75, 80};
    beam = optics_trace(&scene, emitter);
    check(beam.last_hit == HIT_SENSOR && beam.hit_sensor_index == 0 &&
          beam.reflection_count == 0,
          "sensor geometrico responde ao raio direto quando esta no caminho");

    scene.mirror_count = 1;
    sensors[0].segment = (Segment){{45, 20}, {55, 20}};
    beam = optics_trace(&scene, emitter);
    check(beam.last_hit == HIT_SENSOR && beam.hit_sensor_index == 0 &&
          beam.reflection_count == 1 && beam.interaction_count == 1 && beam.segment_count == 2 &&
          beam.reflections[0].segment_index == 0 && near(beam.segments[0].end.x, 50) &&
          near(beam.segments[1].end.x, 50) && near(beam.segments[1].end.y, 20),
          "espelho a 45 graus desvia o raio em 90 graus");
    Reflection bounce = beam.reflections[0];
    check(near(bounce.incidence_deg, 45) && near(bounce.reflection_deg, 45) &&
          near(hypot(bounce.normal.x, bounce.normal.y), 1) && bounce.normal.x < 0,
          "angulos iguais em relacao a normal unitaria voltada para o emissor");

    scene.barrier = (Rect){48, 30, 52, 35};
    beam = optics_trace(&scene, emitter);
    check(beam.reflection_count == 1 && beam.last_hit == HIT_BARRIER &&
          near(beam.segments[1].end.y, 35), "a divisoria tambem bloqueia um raio refletido");

    mirrors[0] = (Segment){{40, 50}, {60, 50}};
    beam = optics_trace(&scene, emitter);
    check(beam.reflection_count == 0 && beam.last_hit == HIT_BOUNDARY,
          "espelho colinear nao produz reflexao isolada");
    mirrors[0] = (Segment){{40, 30}, {60, 40}};
    beam = optics_trace(&scene, emitter);
    check(beam.reflection_count == 0 && beam.last_hit == HIT_BOUNDARY,
          "cruzar apenas o prolongamento do espelho nao reflete");
    mirrors[0] = (Segment){{50, 40}, {50, 60}};
    beam = optics_trace(&scene, emitter);
    check(beam.reflection_count == 1 && near(beam.segments[1].end.x, 0) &&
          near(beam.reflections[0].incidence_deg, 0) && near(beam.reflections[0].reflection_deg, 0),
          "incidencia perpendicular retorna para o lado do emissor");

    mirrors[0] = (Segment){{40, 60}, {60, 40}};
    mirrors[1] = (Segment){{40, 40}, {60, 20}};
    scene.mirror_count = 2;
    scene.barrier = (Rect){70, 70, 75, 80};
    sensors[0].segment = (Segment){{90, 25}, {90, 35}};
    beam = optics_trace(&scene, emitter);
    check(beam.reflection_count == 2 && beam.interaction_count == 2 && beam.segment_count == 3 &&
          beam.power == emitter.power &&
          beam.reflections[0].segment_index == 0 && beam.reflections[1].segment_index == 1 &&
          beam.last_hit == HIT_SENSOR && beam.hit_sensor_index == 0 &&
          near(beam.segments[1].end.y, 30) && near(beam.segments[2].end.x, 90) &&
          near(beam.reflections[1].incidence_deg, 45) && near(beam.reflections[1].reflection_deg, 45),
          "duas reflexoes consecutivas com normal e angulos proprios");
    scene.barrier = (Rect){70, 27, 75, 33};
    beam = optics_trace(&scene, emitter);
    check(beam.reflection_count == 2 && beam.last_hit == HIT_BARRIER &&
          near(beam.segments[2].end.x, 70), "divisoria bloqueia o terceiro trecho do raio");

    Segment obstacle_edges[4] = {
        {{70, 45}, {75, 45}}, {{75, 45}, {75, 55}},
        {{75, 55}, {70, 55}}, {{70, 55}, {70, 45}}
    };
    scene.mirror_count = 0;
    scene.barrier = (Rect){0, 0, 0, 0};
    sensors[0] = (OpticalSensor){{{90, 45}, {90, 55}}};
    sensors[1] = (OpticalSensor){{{60, 45}, {60, 55}}};
    scene.sensor_count = 2;
    emitter.origin = (Vec2){10, 50};
    beam = optics_trace(&scene, emitter);
    check(beam.last_hit == HIT_SENSOR && beam.hit_sensor_index == 1 &&
          near(beam.segments[0].end.x, 60),
          "o sensor mais proximo e identificado por seu indice na cena");
    double received[2] = {0.0, 0.0};
    optics_accumulate_sensor_power(&beam, received, 2);
    emitter.origin = (Vec2){95, 50};
    emitter.direction = (Vec2){-1, 0};
    emitter.power = 0.25;
    Beam other_sensor_beam = optics_trace(&scene, emitter);
    optics_accumulate_sensor_power(&other_sensor_beam, received, 2);
    check(near(received[0], 0.25) && near(received[1], 1.0) &&
          other_sensor_beam.hit_sensor_index == 0,
          "cada trajetoria credita uma vez apenas o primeiro sensor terminal valido");
    Beam stale_sensor = {.power = 1.0, .last_hit = HIT_BARRIER, .hit_sensor_index = 0};
    optics_accumulate_sensor_power(&stale_sensor, received, 2);
    check(near(received[0], 0.25),
          "indice de sensor residual nao credita feixe terminado em obstaculo");
    double zero_received[2] = {0.0, 0.0};
    optics_emit_parallel_rays((Vec2){10, 50}, (Vec2){1, 0}, 0, 1, 0.0, emitted);
    Beam zero_power_beam = optics_trace(&scene, emitted[0]);
    optics_accumulate_sensor_power(&zero_power_beam, zero_received, 2);
    check(zero_power_beam.hit_sensor_index == 1 && zero_received[1] == 0.0,
          "trajetoria com potencia zero nao acende sensor");
    scene.sensor_count = 0;
    beam = optics_trace(&scene, emitter);
    check(beam.last_hit == HIT_BOUNDARY && beam.hit_sensor_index == -1,
          "remover sensores da cena nao deixa uma ativacao residual");
    sensors[0].segment = (Segment){{90, 45}, {90, 55}};
    scene.sensor_count = 1;
    emitter.origin = (Vec2){10, 50};
    emitter.direction = (Vec2){1, 0};
    emitter.power = 1.0;
    scene.obstacle_edges = obstacle_edges;
    scene.obstacle_edge_count = 4;
    beam = optics_trace(&scene, emitter);
    check(beam.last_hit == HIT_BARRIER && beam.hit_sensor_index == -1 &&
          near(beam.segments[0].end.x, 70),
          "obstaculos bloqueiam o feixe sem ativar sensor posterior");
    scene.obstacle_edges = NULL;
    scene.obstacle_edge_count = 0;

    mirrors[0] = (Segment){{20, 40}, {20, 60}};
    mirrors[1] = (Segment){{80, 40}, {80, 60}};
    scene.mirror_count = 2;
    sensors[0].segment = (Segment){{90, 25}, {90, 35}};
    emitter.origin = (Vec2){50, 50};
    beam = optics_trace(&scene, emitter);
    check(beam.last_hit == HIT_REFLECTION_LIMIT && beam.hit_sensor_index == -1 &&
          beam.reflection_count == MAX_REFLECTIONS &&
          beam.interaction_count == MAX_REFLECTIONS &&
          beam.segment_count == MAX_REFLECTIONS + 1 &&
          near(beam.segments[0].end.x, 80) && near(beam.segments[1].end.x, 20) &&
          near(beam.segments[2].end.x, 80),
          "espelhos paralelos podem ser atingidos novamente, ate o limite");

    Segment reflecting_mirror = {{50, 0}, {50, 100}};
    OpticalSensor return_sensors[5] = {
        {{{90, 27}, {90, 33}}}, {{{90, 37}, {90, 43}}}, {{{90, 47}, {90, 53}}},
        {{{90, 57}, {90, 63}}}, {{{90, 67}, {90, 73}}}
    };
    OpticsScene independent_scene = {
        .bounds = {0, 0, 100, 100}, .mirrors = &reflecting_mirror, .mirror_count = 1,
        .sensors = return_sensors, .sensor_count = 5
    };
    check(optics_emit_parallel_rays((Vec2){80, 50}, (Vec2){-1, 0}, 40, 5, 1.0, emitted) == 5,
          "emissor cria o feixe para testar reflexoes independentes");
    bool reflected_independently = true;
    for (int i = 0; i < 5; ++i) {
        Beam ray_beam = optics_trace(&independent_scene, emitted[i]);
        reflected_independently = reflected_independently && ray_beam.reflection_count == 1 &&
            ray_beam.hit_sensor_index == 4 - i && near(ray_beam.segments[0].start.y,
                                                       emitted[i].origin.y);
    }
    check(reflected_independently,
          "cada raio reflete de forma independente e identifica seu proprio sensor");

    OpticalSensor partial_sensor = {{{90, 0}, {90, 100}}};
    OpticsScene partial_scene = {
        .bounds = {0, 0, 100, 100}, .barrier = {48, 45, 52, 55},
        .sensors = &partial_sensor, .sensor_count = 1
    };
    double received_power[1] = {0.0};
    optics_emit_parallel_rays((Vec2){10, 50}, (Vec2){1, 0}, 40, 5, 1.0, emitted);
    int sensor_hits = 0;
    int blocked_rays = 0;
    for (int i = 0; i < 5; ++i) {
        Beam ray_beam = optics_trace(&partial_scene, emitted[i]);
        sensor_hits += ray_beam.hit_sensor_index == 0;
        blocked_rays += ray_beam.last_hit == HIT_BARRIER;
        optics_accumulate_sensor_power(&ray_beam, received_power, 1);
    }
    check(sensor_hits == 4 && blocked_rays == 1 && near(received_power[0], 0.8),
          "obstaculo bloqueia um de cinco raios sem renormalizar a potencia recebida");
    received_power[0] = 0.0;
    for (int i = 0; i < 5; ++i) {
        Beam ray_beam = optics_trace(&partial_scene, emitted[i]);
        optics_accumulate_sensor_power(&ray_beam, received_power, 1);
    }
    check(near(received_power[0], 0.8),
          "nova medicao zerada nao acumula residuos da leitura anterior");
    optics_emit_parallel_rays((Vec2){10, 20}, (Vec2){1, 0}, 0, 1, 1.0, emitted);
    Beam unblocked_single_ray = optics_trace(&partial_scene, emitted[0]);
    received_power[0] = 0.0;
    optics_accumulate_sensor_power(&unblocked_single_ray, received_power, 1);
    check(near(received_power[0], 1.0),
          "raio unico transmite toda a potencia quando nao encontra bloqueio");
    optics_emit_parallel_rays((Vec2){10, 50}, (Vec2){1, 0}, 0, 1, 1.0, emitted);
    Beam blocked_single_ray = optics_trace(&partial_scene, emitted[0]);
    received_power[0] = 0.0;
    optics_accumulate_sensor_power(&blocked_single_ray, received_power, 1);
    check(blocked_single_ray.last_hit == HIT_BARRIER && received_power[0] == 0.0,
          "bloqueio total de um raio deixa potencia recebida em zero");

    OpticalLens lens = {{50, 50}, {1, 0}, 20, 100};
    Segment lens_aperture;
    check(near(optics_lens_focal_length(100.0), 100.0) &&
          near(optics_lens_focal_length(-160.0), -160.0) &&
          near(optics_lens_focal_length(240.0), 240.0) &&
          isnan(optics_lens_focal_length(0.0)) &&
          optics_lens_aperture(&lens, &lens_aperture) &&
          near(lens_aperture.start.x, 50.0) && near(lens_aperture.start.y, 30.0) &&
          near(lens_aperture.end.x, 50.0) && near(lens_aperture.end.y, 70.0),
          "equacao do fabricante e abertura finita usam raio e eixo da lente");
    OpticsScene lens_scene = {
        .bounds = {0, 0, 100, 100}, .lenses = &lens, .lens_count = 1
    };
    Ray lens_ray = {{10, 60}, {1, 0}, 0.75};
    Beam converged = optics_trace(&lens_scene, lens_ray);
    check(converged.last_hit == HIT_BOUNDARY && converged.interaction_count == 1 &&
          converged.reflection_count == 0 && converged.power == lens_ray.power &&
          near(converged.segments[0].end.x, 50) && near(converged.segments[0].end.y, 60) &&
          near(converged.segments[1].end.x, 100) && near(converged.segments[1].end.y, 55),
          "lente convergente aplica f=R, conta interacao e preserva potencia");
    lens.curvature_radius = -100;
    Beam diverged = optics_trace(&lens_scene, lens_ray);
    double virtual_focus_y = diverged.segments[1].end.y +
        (-50.0 - diverged.segments[1].end.x) *
        (diverged.segments[1].end.y - diverged.segments[1].start.y) /
        (diverged.segments[1].end.x - diverged.segments[1].start.x);
    check(near(diverged.segments[1].end.y, 65) && near(virtual_focus_y, 50),
          "lente divergente forma foco virtual e usa raio negativo");
    double real_focus_y = converged.segments[1].end.y +
        (150.0 - converged.segments[1].end.x) *
        (converged.segments[1].end.y - converged.segments[1].start.y) /
        (converged.segments[1].end.x - converged.segments[1].start.x);
    check(near(real_focus_y, 50), "lente convergente forma foco real a distancia f=R");
    lens.curvature_radius = 100;
    lens_ray.origin.y = 50;
    Beam central_ray = optics_trace(&lens_scene, lens_ray);
    check(near(central_ray.segments[1].end.y, 50),
          "raio paralelo ao eixo que cruza o centro permanece paralelo");
    lens_ray = (Ray){{90, 60}, {-1, 0}, 0.4};
    Beam reverse_incidence = optics_trace(&lens_scene, lens_ray);
    check(reverse_incidence.interaction_count == 1 &&
          near(reverse_incidence.segments[1].end.x, 0) &&
          near(reverse_incidence.segments[1].end.y, 55),
          "incidencia pela face oposta converge com a mesma lente simetrica");
    lens.axis = (Vec2){0, 1};
    lens_ray = (Ray){{60, 10}, {0, 1}, 0.4};
    Beam rotated_lens = optics_trace(&lens_scene, lens_ray);
    check(rotated_lens.interaction_count == 1 &&
          near(rotated_lens.segments[1].end.x, 55) &&
          near(rotated_lens.segments[1].end.y, 100),
          "eixo girado orienta a abertura e a refracao na mesma base local");
    lens.axis = (Vec2){1, 0};
    lens_ray.origin = (Vec2){10, 72};
    lens_ray.direction = (Vec2){1, 0};
    Beam aperture_miss = optics_trace(&lens_scene, lens_ray);
    check(aperture_miss.interaction_count == 0 && aperture_miss.segment_count == 1 &&
          aperture_miss.last_hit == HIT_BOUNDARY && near(aperture_miss.segments[0].end.x, 100),
          "raio fora da abertura finita segue para o proximo objeto");
    lens_ray = (Ray){{50, 10}, {0, 1}, 0.5};
    Beam parallel_plane = optics_trace(&lens_scene, lens_ray);
    check(parallel_plane.interaction_count == 0 && parallel_plane.last_hit == HIT_BOUNDARY &&
          near(parallel_plane.segments[0].end.y, 100),
          "raio paralelo ao plano da lente nao gera intersecao espuria");
    lens.half_aperture = 20;
    lens.curvature_radius = 20;
    lens_ray = (Ray){{10, 50}, {1, 0}, 1.0};
    Beam invalid_lens = optics_trace(&lens_scene, lens_ray);
    check(invalid_lens.interaction_count == 0 && invalid_lens.last_hit == HIT_BOUNDARY,
          "lente com abertura maior ou igual ao raio nao e usada");
    OpticalLens invalid_lenses[] = {
        {{NAN, 50}, {1, 0}, 20, 100},
        {{50, 50}, {2, 0}, 20, 100},
        {{50, 50}, {NAN, 0}, 20, 100},
        {{50, 50}, {0, 0}, 20, 100},
        {{50, 50}, {1, 0}, INFINITY, 100},
        {{50, 50}, {1, 0}, 20, NAN}
    };
    lens_scene.lenses = invalid_lenses;
    lens_scene.lens_count = (int)(sizeof invalid_lenses / sizeof invalid_lenses[0]);
    Beam invalid_parameters = optics_trace(&lens_scene, lens_ray);
    check(invalid_parameters.interaction_count == 0 &&
          invalid_parameters.last_hit == HIT_BOUNDARY,
          "parametros de lente nao finitos ou eixo degenerado sao rejeitados");
    lens.half_aperture = 20;
    lens.curvature_radius = 100;
    lens_scene.lenses = &lens;
    lens_scene.lens_count = 1;
    OpticalSensor refracted_sensor = {{{90, 55}, {90, 57}}};
    lens_scene.sensors = &refracted_sensor;
    lens_scene.sensor_count = 1;
    lens_ray.origin.y = 60;
    lens_ray.power = 0.75;
    Beam refracted_sensor_hit = optics_trace(&lens_scene, lens_ray);
    check(refracted_sensor_hit.last_hit == HIT_SENSOR &&
          refracted_sensor_hit.hit_sensor_index == 0 && refracted_sensor_hit.power == 0.75,
          "raio refratado atinge e credita o sensor terminal");
    Segment tied_mirror = {{50, 30}, {50, 70}};
    lens_scene.sensors = NULL;
    lens_scene.sensor_count = 0;
    lens_scene.mirrors = &tied_mirror;
    lens_scene.mirror_count = 1;
    Beam exact_tie = optics_trace(&lens_scene, lens_ray);
    check(exact_tie.last_hit == HIT_BOUNDARY && exact_tie.reflection_count == 1,
          "empate exato entre espelho e lente mantem a prioridade legada do espelho");
    Segment return_mirror = {{80, 0}, {80, 100}};
    lens_scene.mirrors = &return_mirror;
    lens_ray.origin = (Vec2){10, 55};
    lens_ray.direction = (Vec2){1, 0};
    Beam lens_return = optics_trace(&lens_scene, lens_ray);
    check(lens_return.reflection_count == 1 && lens_return.interaction_count == 3 &&
          lens_return.segment_count == 4 && lens_return.segments[0].end.x == 50 &&
          near(lens_return.segments[2].end.x, 50) &&
          lens_return.segments[2].end.y != lens_return.segments[0].end.y,
          "apos reflexao, o raio pode retornar e interagir novamente com a mesma lente");

    OpticalLens lens_chain[MAX_OPTICAL_LENSES];
    OpticalSensor final_sensor = {{{150, 45}, {150, 55}}};
    OpticsScene chain_scene = {
        .bounds = {0, 0, 200, 100}, .sensors = &final_sensor, .sensor_count = 1,
        .lenses = lens_chain, .lens_count = MAX_INTERACTIONS
    };
    for (int i = 0; i < MAX_OPTICAL_LENSES; ++i)
        lens_chain[i] = (OpticalLens){{15 + 10.0 * i, 50}, {1, 0}, 32, 160};
    Ray chain_ray = {{5, 50}, {1, 0}, 0.6};
    Beam twelve_lenses = optics_trace(&chain_scene, chain_ray);
    check(twelve_lenses.interaction_count == MAX_INTERACTIONS &&
          twelve_lenses.segment_count == MAX_INTERACTIONS + 1 &&
          twelve_lenses.last_hit == HIT_SENSOR && twelve_lenses.hit_sensor_index == 0 &&
          twelve_lenses.power == chain_ray.power &&
          near(twelve_lenses.segments[MAX_INTERACTIONS].start.x, 125) &&
          near(twelve_lenses.segments[MAX_INTERACTIONS].end.x, 150),
          "doze lentes preservam potencia e deixam o sensor alcancavel no trecho terminal");
    lens_chain[MAX_INTERACTIONS] = (OpticalLens){{135, 50}, {1, 0}, 32, 160};
    chain_scene.lens_count = MAX_INTERACTIONS + 1;
    Beam over_limit = optics_trace(&chain_scene, chain_ray);
    check(over_limit.interaction_count == MAX_INTERACTIONS &&
          over_limit.last_hit == HIT_INTERACTION_LIMIT && over_limit.hit_sensor_index == -1,
          "a decima terceira transformacao e interrompida antes do sensor");
    return EXIT_SUCCESS;
}
