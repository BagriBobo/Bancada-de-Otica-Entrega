#include "audio.h"

#include <allegro5/allegro_acodec.h>
#include <stdio.h>

static ALLEGRO_SAMPLE *load_effect(ALLEGRO_PATH *path, const char *name)
{
    al_set_path_filename(path, name);
    ALLEGRO_SAMPLE *sample = al_load_sample(al_path_cstr(path, ALLEGRO_NATIVE_PATH_SEP));
    if (!sample) fprintf(stderr, "Efeito sonoro indisponivel: %s.\n", name);
    return sample;
}

void game_audio_init(GameAudio *audio)
{
    *audio = (GameAudio){0};
    if (!al_install_audio()) {
        fprintf(stderr, "Dispositivo de audio indisponivel. O jogo continua em silencio.\n");
        return;
    }
    if (!al_init_acodec_addon() || !al_reserve_samples(4)) {
        fprintf(stderr, "Falha ao configurar o audio. O jogo continua em silencio.\n");
        al_uninstall_audio();
        return;
    }
    audio->mixer = al_get_default_mixer();

    ALLEGRO_PATH *path = al_get_standard_path(ALLEGRO_RESOURCES_PATH);
    if (!path) {
        fprintf(stderr, "Falha ao localizar os recursos de audio.\n");
        game_audio_shutdown(audio);
        return;
    }
    al_append_path_component(path, "assets");
    al_append_path_component(path, "audio");
    audio->placement = load_effect(path, "encaixe.wav");
    audio->sensor = load_effect(path, "sensor.wav");
    al_set_path_filename(path, "quiet-library.ogg");
    audio->music = al_load_audio_stream(al_path_cstr(path, ALLEGRO_NATIVE_PATH_SEP), 4, 1024);
    al_destroy_path(path);

    if (!audio->music ||
        !al_set_audio_stream_playmode(audio->music, ALLEGRO_PLAYMODE_LOOP) ||
        !al_set_audio_stream_gain(audio->music, 0.32f) ||
        !al_attach_audio_stream_to_mixer(audio->music, audio->mixer)) {
        fprintf(stderr, "Musica de fundo indisponivel: quiet-library.ogg.\n");
        if (audio->music) al_destroy_audio_stream(audio->music);
        audio->music = NULL;
    }
}

void game_audio_toggle_mute(GameAudio *audio)
{
    if (!audio->mixer) return;
    bool muted = !audio->muted;
    if (!al_set_mixer_gain(audio->mixer, muted ? 0.0f : 1.0f)) return;
    audio->muted = muted;
    if (muted) al_stop_samples();
}

void game_audio_play(GameAudio *audio, bool piece_placed, bool sensor_activated)
{
    if (!audio->mixer || audio->muted) return;
    if (piece_placed && audio->placement) {
        al_play_sample(audio->placement, 1.0f, 0.0f, 1.0f, ALLEGRO_PLAYMODE_ONCE, NULL);
    }
    if (sensor_activated && audio->sensor) {
        al_play_sample(audio->sensor, 1.0f, 0.0f, 1.0f, ALLEGRO_PLAYMODE_ONCE, NULL);
    }
}

void game_audio_shutdown(GameAudio *audio)
{
    if (!audio->mixer) return;
    al_stop_samples();
    if (audio->music) al_destroy_audio_stream(audio->music);
    if (audio->placement) al_destroy_sample(audio->placement);
    if (audio->sensor) al_destroy_sample(audio->sensor);
    al_uninstall_audio();
    *audio = (GameAudio){0};
}
