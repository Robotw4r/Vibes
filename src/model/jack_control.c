// SPDX-License-Identifier: GPL-3.0-or-later

///@file jack_control.c
///
#include "jack_control.h"



// Définition du type audio utilisé par JACK (déjà défini par jack.h normalement)
typedef jack_default_audio_sample_t sample_t;

int debug = 0;
int opcode = 0;

jack_port_t *input;
jack_port_t *output;

/// @brief Fonction "temps réel" appelée en callback par jack
/// @param nframes nombre de valeurs par échantillon
/// @param arg structure process_callback_args (voir fft.h)
/// @return
/*int sound_op(jack_nframes_t nframes, void *arg) {
    process_callback_args *ar= (process_callback_args *)arg;

     ar->in = (sample_t *)jack_port_get_buffer(ar->input, nframes);
    ar->out = (sample_t *)jack_port_get_buffer(ar->output, nframes);

    switch (opcode) {
        case 0:
            // Copier directement les données d’entrée vers la sortie
            memcpy(ar->out, ar->in, sizeof(sample_t) * nframes);
            break;

        case 1:
            // Augmentation simple du volume
            for (jack_nframes_t i = 0; i < nframes; i++) {
                ar->out[i] = ar->in[i] * 1.0f;  // Pas de changement ici, mais on peut augmenter à 2.0f par exemple
            }
            break;

        case 2:
            // Prévu pour un traitement plus avancé (ex : égaliseur graphique)
            // Pour l’instant, on copie simplement
            memcpy(ar->out, ar->in, sizeof(sample_t) * nframes);
            break;

        default:
            memcpy(ar->out, ar->in, sizeof(sample_t) * nframes);
            break;
    }

    if (debug) {
        for (jack_nframes_t i = 0; i < nframes; i++) {
            printf("%f ", ar->in[i]);
        }
        printf("\nNombre d’échantillons : %u\n\n", nframes);
    }

    return 0;
}*/

/// @brief fonction d'initialsiation du client jack
/// @param client
/// @param a structure process_callback_args (voir fft.h)
/// @return 0 if process callback is finished
int jack_control(jack_client_t *client, process_callback_args* a) {

    a->input = jack_port_register (client, "input", JACK_DEFAULT_AUDIO_TYPE, JackPortIsInput, 0);
    a->output = jack_port_register (client, "output", JACK_DEFAULT_AUDIO_TYPE, JackPortIsOutput, 0);

    if ((a->input == NULL) || (a->output == NULL)) {
        fprintf(stderr, "no more JACK ports available\n");
        return -1;
    }



    /*jack_connect(client, "playback_FL",
        "input");

    jack_connect(client, "playback_FR", "input");

    if (!jack_port_connected(a->input)){
        fprintf(stderr, "JACK connection failed\n");
    }*/
    jack_nframes_t samples = jack_get_buffer_size(client);

    declaration_process_callback_args(samples, a);

    jack_set_process_callback (client, callback_process, a);

    jack_activate(client);

    //Mise en place des connexions entre les différentes entrées-sorties
    const char **ports = jack_get_ports(client, NULL, NULL, 0);

    for (int i = 0; ports && ports[i]; ++i) {
        //printf("Port disponible : %s\n", ports[i]);
        // Tu peux ici détecter "monitor" dans le nom pour filtrer
        if (strstr(ports[i], "PipeWire:playback_FL")){
            jack_connect(client, ports[i],"Vibes:input");
        }
        if (strstr(ports[i], "PipeWire:playback_FR")){
            jack_connect(client, ports[i],"Vibes:input");
        }
        if (strstr(ports[i], "system:playback_1")){
            jack_disconnect(client, "PipeWire:playback_FL",ports[i]);
            jack_connect(client, "Vibes:output",ports[i]);
        }
        if (strstr(ports[i], "system:playback_2")){
            jack_disconnect(client, "PipeWire:playback_FR",ports[i]);
            jack_connect(client, "Vibes:output",ports[i]);
        }
    }

    return 0;
}
