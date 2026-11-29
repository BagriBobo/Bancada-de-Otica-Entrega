#ifndef BANCADA_AUDIO_H
#define BANCADA_AUDIO_H

#include <allegro5/allegro_audio.h>

typedef struct {
    ALLEGRO_MIXER *mixer;
    ALLEGRO_AUDIO_STREAM *music;
    ALLEGRO_SAMPLE *placement;
    ALLEGRO_SAMPLE *sensor;
    bool muted;
} GameAudio;

void game_audio_init(GameAudio *audio);
void game_audio_toggle_mute(GameAudio *audio);
void game_audio_play(GameAudio *audio, bool piece_placed, bool sensor_activated);
void game_audio_shutdown(GameAudio *audio);

#endif
