#include "../game.h"
#include "../record.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(bool passed, const char *description)
{
    if (!passed) {
        fprintf(stderr, "FALHOU: %s\n", description);
        exit(EXIT_FAILURE);
    }
    printf("OK: %s\n", description);
}

static Vec2 inventory_point(const Phase *phase, int piece)
{
    Rect slot = phase_inventory_slot(phase, piece);
    return (Vec2){(slot.left + slot.right) / 2.0, slot.top + 50};
}

static bool select_and_place(Phase *phase, int piece, int socket, int steps)
{
    if (!phase_click(phase, inventory_point(phase, piece)) ||
        !phase_click(phase, phase->layout->sockets[socket])) return false;
    int direction = steps < 0 ? -1 : 1;
    for (int i = 0; i < abs(steps); ++i) {
        if (!phase_rotate(phase, direction)) return false;
    }
    return true;
}

static int count_phase_four_solutions(const PhaseLayout *layout)
{
    int solutions = 0;

    for (int socket = 0; socket < layout->socket_count; ++socket) {
        for (int angle = 0; angle < 8; ++angle) {
            Phase phase;
            phase_init(&phase, 3);
            phase.layout = layout;
            if (!select_and_place(&phase, 0, socket, angle)) continue;
            phase_start_experiment(&phase);
            if (phase_goal_met(&phase)) ++solutions;
        }
    }
    return solutions;
}

static bool drag_piece(Phase *phase, Vec2 start, Vec2 end)
{
    return phase_drag_begin(phase, start) && phase_drag_move(phase, end) &&
           phase_drag_end(phase, end);
}

static void test_phase_one(void)
{
    Phase phase;
    phase_init(&phase, 0);

    check(!phase_goal_met(&phase) && phase.received[0] == 0.0 &&
          phase.ray_count == 1 && phase.ray_beams[0].last_hit == HIT_BARRIER,
          "fase 1 comeca bloqueada sem publicar leitura fora do experimento");
    check(!phase_click(&phase, phase.layout->sockets[1]) && !phase_rotate(&phase, -1),
          "encaixe e rotacao exigem selecionar peca");
    check(phase_click(&phase, inventory_point(&phase, 0)) && phase.selected_piece == 0 &&
          !phase_click(&phase, (Vec2){700, 500}) && phase.pieces[0].socket == -1,
          "inventario seleciona e peca so encaixa nos pontos validos");
    check(phase_click(&phase, phase.layout->sockets[1]) && !phase_goal_met(&phase),
          "espelho horizontal na fase 1 nao acende a lampada");
    check(phase_rotate(&phase, 1) && phase.ray_beams[0].reflection_count == 1 &&
          !phase_goal_met(&phase), "E produz tentativa incorreta");
    phase_rotate(&phase, -1);
    phase_rotate(&phase, -1);
    check(phase.predicted_received[0] == 1.0 && phase.predicted_ray_hits[0] == 1 &&
          phase_sensor_predicted_lit(&phase, 0) && !phase_sensor_lit(&phase, 0) &&
          phase.received[0] == 0.0,
          "previsao da fase 1 indica potencia suficiente sem ativar o sensor");
    phase_start_experiment(&phase);
    check(phase_goal_met(&phase) && phase_sensor_lit(&phase, 0) && phase.received[0] == 1.0 &&
          phase.received_ray_hits[0] == 1 &&
          phase.ray_beams[0].power == 1.0 && phase.ray_beams[0].hit_sensor_index == 0 &&
          phase.ray_beams[0].reflection_count == 1 &&
          fabs(phase.ray_beams[0].reflections[0].incidence_deg - 67.5) < 1e-7 &&
          fabs(phase.ray_beams[0].segments[1].end.y - 140) < 1e-7,
          "solucao anterior acende a lampada com incidencia de 67,5 graus");
    phase_end_experiment(&phase);
    check(phase.received[0] == 0.0 && phase_click(&phase, phase.layout->sockets[0]) &&
          !phase_goal_met(&phase) && phase_click(&phase, phase.layout->sockets[1]) &&
          !phase_goal_met(&phase) && phase_rotate(&phase, -1) && !phase_goal_met(&phase),
          "mover ou girar recalcula a lampada imediatamente");

    int solutions = 0;
    for (int socket = 0; socket < phase.layout->socket_count; ++socket) {
        for (int angle = 0; angle < 8; ++angle) {
            phase_init(&phase, 0);
            select_and_place(&phase, 0, socket, angle);
            phase_start_experiment(&phase);
            if (phase_goal_met(&phase) && phase.ray_beams[0].reflection_count == 1) ++solutions;
        }
    }
    check(solutions == 1, "uma solucao por reflexao nos 24 arranjos da fase 1");
}

static void test_phase_two(void)
{
    Phase phase;
    phase_init(&phase, 1);
    check(phase.layout->piece_count == 2 && phase.ray_beams[0].last_hit == HIT_BARRIER &&
          select_and_place(&phase, 0, 0, -1) && !phase_goal_met(&phase),
          "fase 2 tem dois espelhos e o primeiro sozinho nao resolve");
    check(phase_click(&phase, inventory_point(&phase, 1)) &&
          phase_click(&phase, phase.layout->sockets[0]) && phase.selected_piece == 0 &&
          phase.pieces[0].socket == 0 && phase.pieces[1].socket == -1,
          "clicar num encaixe ocupado seleciona a peca sem sobrepor espelhos");
    check(select_and_place(&phase, 1, 1, 0) && !phase_goal_met(&phase) &&
          phase.predicted_received[0] == 1.0 && phase.predicted_ray_hits[0] == 1 &&
          phase_sensor_predicted_lit(&phase, 0) && !phase_sensor_lit(&phase, 0),
          "montagem da fase 2 prevê o receptor sem ativar lâmpadas");
    phase_start_experiment(&phase);
    check(phase_goal_met(&phase) && phase.ray_beams[0].reflection_count == 2 &&
          phase.pieces[0].rotation_steps == -1,
          "espelhos independentes acendem a lampada com duas reflexoes");
    phase_init(&phase, 1);
    check(drag_piece(&phase, inventory_point(&phase, 0), phase.layout->sockets[0]) &&
          drag_piece(&phase, inventory_point(&phase, 1), phase.layout->sockets[0]) &&
          phase.pieces[0].socket == 0 && phase.pieces[1].socket == -1,
          "drag impede que duas pecas ocupem o mesmo encaixe");
    phase_init(&phase, 1);
    select_and_place(&phase, 0, 0, -1);
    phase_end_experiment(&phase);
    check(phase_click(&phase, inventory_point(&phase, 1)) && !phase_goal_met(&phase) &&
          phase.pieces[1].socket == -1 && phase_click(&phase, phase.layout->sockets[1]) &&
          !phase_goal_met(&phase), "recolher e recolocar uma peca recalcula o feixe em montagem");

    int wins_one = 0;
    int wins_two = 0;
    bool all_two_reflections = true;
    int sockets = phase.layout->socket_count;
    for (int a = 0; a < sockets; ++a) {
        for (int i = 0; i < 8; ++i) {
            phase_init(&phase, 1);
            select_and_place(&phase, 0, a, i);
            phase_start_experiment(&phase);
            if (phase_goal_met(&phase)) ++wins_one;
            phase_init(&phase, 1);
            select_and_place(&phase, 1, a, i);
            phase_start_experiment(&phase);
            if (phase_goal_met(&phase)) ++wins_one;

            for (int b = 0; b < sockets; ++b) {
                if (a == b) continue;
                for (int j = 0; j < 8; ++j) {
                    phase_init(&phase, 1);
                    select_and_place(&phase, 0, a, i);
                    select_and_place(&phase, 1, b, j);
                    phase_start_experiment(&phase);
                    if (phase_goal_met(&phase)) {
                        ++wins_two;
                        all_two_reflections = all_two_reflections &&
                            phase.ray_beams[0].reflection_count == 2;
                    }
                }
            }
        }
    }
    check(wins_one == 0 && wins_two == 2 && all_two_reflections,
          "fase 2: 64 arranjos com uma peca e 768 com duas, acerto exige duas reflexoes");
}

static int count_phase_three_solutions(void)
{
    int solutions = 0;
    Phase phase;
    phase_init(&phase, 2);
    int sockets = phase.layout->socket_count;

    for (int socket = 0; socket < sockets; ++socket) {
        for (int angle = 0; angle < 8; ++angle) {
            phase_init(&phase, 2);
            if (!select_and_place(&phase, 0, socket, angle)) continue;
            phase_start_experiment(&phase);
            if (phase_goal_met(&phase)) ++solutions;
        }
    }
    return solutions;
}

static void test_phase_three(void)
{
    Phase phase;
    phase_init(&phase, 2);
    check(phase.layout->ray_count == MAX_OPTICAL_RAYS && phase.layout->ray_width == 72.0 &&
          phase.layout->target_count == 1 && phase.layout->simulated_wick &&
          phase.layout->targets[0].minimum_power == 0.95 &&
          phase.layout->pieces[0].lens_geometry.curvature_radius > 0.0,
          "fase 3 usa feixe largo, lente convergente, pavio pequeno e limiar de potencia");
    check(strstr(phase.layout->explanation, "não cria energia") != NULL &&
          strstr(phase.layout->guide.success, "sem criar energia") != NULL,
          "cientista explica que a lente concentra luz sem criar energia");

    check(phase.predicted_received[0] > 0.0 &&
          phase.predicted_received[0] < phase.layout->targets[0].minimum_power &&
          phase.predicted_ray_hits[0] > 0 && !phase_sensor_predicted_lit(&phase, 0) &&
          phase.received[0] == 0.0 && !phase_sensor_lit(&phase, 0),
          "sem lente a previsao mostra potencia insuficiente sem acender o pavio");
    phase_start_experiment(&phase);
    check(phase.received[0] == phase.predicted_received[0] &&
          phase.received_ray_hits[0] == phase.predicted_ray_hits[0] &&
          !phase_sensor_lit(&phase, 0) && !phase_goal_met(&phase),
          "resultado confirmado da fase 3 coincide com a previsao insuficiente");
    phase_end_experiment(&phase);

    check(select_and_place(&phase, 0, 0, 0) && phase.predicted_ray_hits[0] == 5 &&
          !phase_sensor_predicted_lit(&phase, 0),
          "foco antes do pavio deixa cinco raios no receptor");
    check(phase_click(&phase, phase.layout->sockets[2]) && phase.predicted_ray_hits[0] == 7 &&
          !phase_sensor_predicted_lit(&phase, 0),
          "foco depois do pavio deixa sete raios no receptor");
    check(phase_click(&phase, phase.layout->sockets[1]) && phase.received[0] == 0.0 &&
          fabs(phase.predicted_received[0] - 1.0) < 1e-12 &&
          phase.predicted_ray_hits[0] == MAX_OPTICAL_RAYS &&
          phase_sensor_predicted_lit(&phase, 0) && !phase_sensor_lit(&phase, 0) &&
          !phase_goal_met(&phase),
          "montagem com lente prevê potência suficiente sem acender o pavio");
    phase_start_experiment(&phase);
    bool rays_reach_wick = phase.ray_count == MAX_OPTICAL_RAYS;
    for (int i = 0; i < phase.ray_count; ++i)
        rays_reach_wick = rays_reach_wick && phase.ray_beams[i].last_hit == HIT_SENSOR &&
                          phase.ray_beams[i].hit_sensor_index == 0 &&
                          phase.ray_beams[i].interaction_count == 1;
    check(phase_goal_met(&phase) && phase_sensor_lit(&phase, 0) &&
          fabs(phase.received[0] - phase.predicted_received[0]) < 1e-12 &&
          phase.received_ray_hits[0] == phase.predicted_ray_hits[0] &&
          fabs(phase.received[0] - 1.0) < 1e-9 && rays_reach_wick,
          "resultado da lente no foco coincide com a previsão dos quinze raios");

    PhaseLayout insufficient = *phase.layout;
    insufficient.targets[0].minimum_power = phase.received[0] + 0.01;
    phase.layout = &insufficient;
    phase_start_experiment(&phase);
    check(phase.received[0] < insufficient.targets[0].minimum_power &&
          !phase_sensor_lit(&phase, 0) && !phase_goal_met(&phase),
          "potencia recebida abaixo do limiar nao acende o pavio nem conclui a fase");
    phase_end_experiment(&phase);
    check(count_phase_three_solutions() == 1,
          "entre as 24 montagens com lente, apenas o foco no pavio vence");
}

static void test_phase_four(void)
{
    Phase phase;
    phase_init(&phase, 3);
    check(phase.layout->target_count == 3 && phase.layout->ray_count == MAX_OPTICAL_RAYS &&
          phase.layout->piece_count == 1 && phase.layout->socket_count == 3 &&
          phase.layout->targets[0].minimum_power == 0.10 &&
          phase.layout->targets[1].minimum_power == 0.10 &&
          phase.layout->targets[2].minimum_power == 0.10 &&
          phase.layout->pieces[0].lens_geometry.curvature_radius < 0.0,
          "fase 4 usa quinze raios, tres receptores e uma lente divergente");
    check(!phase_sensor_predicted_lit(&phase, 0) &&
          phase_sensor_predicted_lit(&phase, 1) &&
          !phase_sensor_predicted_lit(&phase, 2) &&
          phase_predicted_sensor_count(&phase) == 1 && phase.received[1] == 0.0,
          "previsao parcial da fase 4 identifica apenas o receptor central");
    phase_start_experiment(&phase);
    check(!phase_goal_met(&phase) && !phase_sensor_lit(&phase, 0) &&
          phase_sensor_lit(&phase, 1) && !phase_sensor_lit(&phase, 2),
          "teste confirma a previsão parcial sem vencer");
    phase_end_experiment(&phase);

    check(select_and_place(&phase, 0, 0, 0) && phase_predicted_sensor_count(&phase) == 0 &&
          phase.predicted_ray_hits[0] == 1 && phase.predicted_ray_hits[1] == 1 &&
          phase.predicted_ray_hits[2] == 1,
          "feixe aberto demais faz um raio por sensor, abaixo do minimo de 10 por cento");
    check(phase_click(&phase, phase.layout->sockets[2]) && phase_predicted_sensor_count(&phase) == 1 &&
          phase.predicted_ray_hits[0] == 0 && phase.predicted_ray_hits[1] == 3 &&
          phase.predicted_ray_hits[2] == 0,
          "feixe estreito chega apenas ao sensor central");
    check(phase_click(&phase, phase.layout->sockets[1]), "lente divergente pode ser movida");
    check(phase_predicted_sensor_count(&phase) == 3 &&
          phase_sensor_predicted_lit(&phase, 0) && phase_sensor_predicted_lit(&phase, 1) &&
          phase_sensor_predicted_lit(&phase, 2) &&
          phase.predicted_ray_hits[0] == 2 && phase.predicted_ray_hits[1] == 3 &&
          phase.predicted_ray_hits[2] == 2 && phase.received[0] == 0.0,
          "previsão da lente divergente distribui raios suficientes aos três sensores");
    phase_start_experiment(&phase);
    check(phase_goal_met(&phase) && phase_sensor_lit(&phase, 0) &&
          phase_sensor_lit(&phase, 1) && phase_sensor_lit(&phase, 2) &&
          fabs(phase.received[0] - phase.predicted_received[0]) < 1e-12 &&
          fabs(phase.received[1] - phase.predicted_received[1]) < 1e-12 &&
          fabs(phase.received[2] - phase.predicted_received[2]) < 1e-12 &&
          phase.received_ray_hits[0] == phase.predicted_ray_hits[0] &&
          phase.received_ray_hits[1] == phase.predicted_ray_hits[1] &&
          phase.received_ray_hits[2] == phase.predicted_ray_hits[2] &&
          fabs(phase.received[0] - 2.0 / 15.0) < 1e-9 &&
          fabs(phase.received[1] - 3.0 / 15.0) < 1e-9 &&
          fabs(phase.received[2] - 2.0 / 15.0) < 1e-9,
          "lente divergente envia 2, 3 e 2 raios aos receptores");

    PhaseLayout converging = *phase.layout;
    converging.pieces[0].lens_geometry.curvature_radius *= -1.0;
    int divergent_solutions = count_phase_four_solutions(phase.layout);
    int convergent_solutions = count_phase_four_solutions(&converging);
    printf("INFO: configuracoes de fase 4: %d divergentes, %d convergentes\n",
           divergent_solutions, convergent_solutions);
    check(divergent_solutions == 1 && convergent_solutions == 0,
          "enumeracao encontra uma solucao divergente e nenhuma com lente convergente");
}

static void test_campaign(void)
{
    Game game;
    game_init(&game, 0);
    check(game.screen == SCREEN_MENU && !game_confirm(&game), "menu ignora confirmacao");
    game_start(&game);
    check(game.phase.layout->guide.assembly != NULL &&
          strstr(game.phase.layout->explanation, "normal") != NULL,
          "fase 1 fornece orientacao sobre reflexao e normal");
    check(game.attempts == 3 && game.phase_index == 0 && !game_next_phase(&game) &&
          game_confirm(&game) && game.attempts == 2 && game.last_test_failed &&
          game.result_presenting && game.phase.experiment_active &&
          game.phase.received[0] == 0.0 && !game_confirm(&game),
          "confirmar no escuro gasta uma tentativa unica durante a apresentacao");
    for (int i = 0; i < 16; ++i) game_tick(&game);
    check(game.screen == SCREEN_PLAYING && game.attempts == 2 &&
          game.phase.pieces[0].socket == -1 && !game.phase.experiment_active,
          "erro retorna a montagem preservando a configuracao");
    check(select_and_place(&game.phase, 0, 1, -1) && !phase_goal_met(&game.phase) &&
          game.attempts == 2 && game.score == 0 && game.screen == SCREEN_PLAYING,
          "montagem com solucao nao ativa sensor, tentativas nem pontos");
    check(game_confirm(&game) && phase_goal_met(&game.phase) && game.result_presenting &&
          !game_confirm(&game),
          "acerto entra em apresentacao continua e bloqueia confirmacoes repetidas");
    for (int i = 0; i < 16; ++i) game_tick(&game);
    check(game.screen == SCREEN_PHASE_COMPLETE && game.phase_points == 150 && game.score == 150 &&
          game.record == 150 && !game_confirm(&game),
          "acerto com duas tentativas pontua 150 uma vez apos a apresentacao");
    check(game_next_phase(&game) && game.phase_index == 1 && game.attempts == 3 &&
          strstr(game.phase.layout->guide.assembly, "caminho em duas etapas") != NULL,
          "fase 2 apresenta o conceito de reflexoes sucessivas");
    check(game.score == 150 && game.phase_points == 0 && !game.last_test_failed && !game_next_phase(&game),
          "fase 2 inicia com tres tentativas e preserva pontos");
    check(select_and_place(&game.phase, 0, 0, -1) && select_and_place(&game.phase, 1, 1, 0) &&
          game_confirm(&game) && game.result_presenting,
          "fase 2 entra em apresentacao antes da pontuacao final");
    for (int i = 0; i < 16; ++i) game_tick(&game);
    check(game.screen == SCREEN_PHASE_COMPLETE && game.phase_points == 175 && game.score == 325 &&
          game.record == 325 && !game_confirm(&game),
          "fase 2 conclui e soma 175 pontos sem erros");
    check(game_next_phase(&game) && game.phase_index == 2 &&
          game.phase.layout->ray_count == MAX_OPTICAL_RAYS &&
          game.phase.layout->target_count == 1 && game.phase.layout->simulated_wick &&
          game.phase.layout->pieces[0].type == PIECE_LENS,
          "fase 3 introduz o experimento de concentracao em um pavio simulado");
    check(select_and_place(&game.phase, 0, 1, 0) && !phase_sensor_lit(&game.phase, 0) &&
          !phase_goal_met(&game.phase) && game.attempts == 3 && game.score == 325,
          "montar a lente nao acende o pavio nem altera tentativas ou pontuacao");
    check(game_confirm(&game) && phase_sensor_lit(&game.phase, 0) && phase_goal_met(&game.phase),
          "fase 3 acende o pavio apenas no experimento com potencia suficiente");
    for (int i = 0; i < 16; ++i) game_tick(&game);
    check(game.screen == SCREEN_PHASE_COMPLETE && game.score == 500,
          "fase 3 continua a progressao de pontuacao da campanha");
    check(game_next_phase(&game) && game.phase_index == 3 && game.phase.layout->piece_count == 1 &&
          select_and_place(&game.phase, 0, 1, 0) && game_confirm(&game) &&
          phase_goal_met(&game.phase) && phase_sensor_lit(&game.phase, 0) &&
          phase_sensor_lit(&game.phase, 1) && phase_sensor_lit(&game.phase, 2),
          "fase 4 vence com a lente divergente no ponto 2 e os tres receptores ativos");
    for (int i = 0; i < 16; ++i) game_tick(&game);
    check(game.screen == SCREEN_GAME_COMPLETE && game.score == 675 &&
          game.record == 675 && !game_confirm(&game),
          "fim de jogo conclui as quatro fases e preserva o recorde");

    game_start(&game);
    for (int i = 0; i < 3; ++i) {
        game_confirm(&game);
        for (int tick = 0; tick < 16; ++tick) game_tick(&game);
    }
    check(game.screen == SCREEN_GAME_OVER && game.attempts == 0 && !game_confirm(&game) &&
          game.record == 675, "terceira falha abre game over sem alterar o recorde");
    game_start(&game);
    check(game.screen == SCREEN_PLAYING && game.phase_index == 0 && game.attempts == 3 &&
          game.score == 0 && game.record == 675 && game.phase.pieces[0].socket == -1,
          "reiniciar repoe fase, tentativas, pecas e pontuacao, preservando o recorde");
}

static void test_perfect_campaign(void)
{
    Game game;
    game_init(&game, 0);
    game_start(&game);
    select_and_place(&game.phase, 0, 1, -1);
    for (int phase = 0; phase < PHASE_COUNT; ++phase) {
        if (phase > 0) {
            check(game_next_phase(&game), "campanha perfeita avanca para a proxima fase");
            if (phase == 1) {
                select_and_place(&game.phase, 0, 0, -1);
                select_and_place(&game.phase, 1, 1, 0);
            } else select_and_place(&game.phase, 0, 1, 0);
        }
        check(game_confirm(&game) && phase_goal_met(&game.phase),
              "campanha perfeita confirma a solucao de cada fase");
        for (int tick = 0; tick < 16; ++tick) game_tick(&game);
    }
    check(game.screen == SCREEN_GAME_COMPLETE && game.score == 700 && game.record == 700,
          "quatro acertos na primeira tentativa somam o recorde maximo de 700 pontos");
}

static void test_record(void)
{
    wchar_t folder[MAX_PATH];
    wchar_t path[MAX_PATH];
    FILE *file;
    DWORD length = GetTempPathW(MAX_PATH, folder);
    check(length != 0 && length < MAX_PATH && GetTempFileNameW(folder, L"bot", 0, path) != 0 &&
          DeleteFileW(path) && record_load(path) == 0, "arquivo de recorde ausente comeca em zero");
    check(record_save(path, 150) && record_load(path) == 150 &&
          record_save(path, 325) && record_load(path) == 325,
          "recorde persiste apos fechar e reabrir o arquivo");
    check(record_save(path, 100) && record_load(path) == 325,
          "salvar valor inferior preserva o recorde maior");
    check(!record_save(path, -1) && record_load(path) == 325,
          "pontuacao invalida preserva o arquivo anterior");
    if (_wfopen_s(&file, path, L"w") != 0) exit(EXIT_FAILURE);
    fputs("123invalido\n", file);
    fclose(file);
    check(record_load(path) == 0 && DeleteFileW(path), "arquivo corrompido inicia em zero");
}

static void test_record_retry(void)
{
    wchar_t folder[MAX_PATH];
    wchar_t base[MAX_PATH];
    wchar_t directory[MAX_PATH];
    wchar_t path[MAX_PATH];
    DWORD length = GetTempPathW(MAX_PATH, folder);
    check(length != 0 && length < MAX_PATH && GetTempFileNameW(folder, L"bdr", 0, base) != 0 &&
          DeleteFileW(base), "prepara caminho temporariamente indisponivel para gravacao");
    if (swprintf_s(directory, MAX_PATH, L"%ls_retry", base) < 0 ||
        swprintf_s(path, MAX_PATH, L"%ls\\recorde.txt", directory) < 0) exit(EXIT_FAILURE);
    bool started = record_writer_start(path);
    bool queued = started && record_writer_submit(350);
    Sleep(350);
    BOOL directory_created = CreateDirectoryW(directory, NULL);
    DWORD deadline = GetTickCount() + 10000;
    while (directory_created && record_load(path) != 350 &&
           (LONG)(GetTickCount() - deadline) < 0) Sleep(50);
    bool retried = record_load(path) == 350;
    bool raised = started && record_writer_submit(700);
    deadline = GetTickCount() + 10000;
    while (record_load(path) != 700 && (LONG)(GetTickCount() - deadline) < 0) Sleep(50);
    bool lower_accepted = started && record_writer_submit(100);
    bool stopped = started && record_writer_stop(10000);
    check(started && queued && directory_created && retried && raised && lower_accepted &&
          stopped && record_load(path) == 700,
          "nova tentativa restaura gravacao transitoria e preserva o maior recorde");
    DeleteFileW(path);
    RemoveDirectoryW(directory);
}

int main(void)
{
    test_phase_one();
    test_phase_two();
    test_phase_three();
    test_phase_four();
    test_campaign();
    test_perfect_campaign();
    test_record();
    test_record_retry();
    return EXIT_SUCCESS;
}
