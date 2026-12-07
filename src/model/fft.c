// SPDX-License-Identifier: GPL-3.0-or-later
///@file fft.c
#include "fft.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>

#define M_PI 3.14159265358979323846	/* pi */

/// @brief Initialisation d'une fenêtre de Hann, permettant la perte d'artefacts audio par l'adoucissement de l'application de la fft.
/// @param window
/// @param samples
void init_hann_window(fftw_complex *window, jack_nframes_t samples) {
    if(window == NULL){
        fprintf(stderr, "init_hann_window : window is NULL");
    }
    for (int i = 0; i <(int) samples; i++) {
        window[i][0] = (0.5 * (1.0 - cos(2.0 * M_PI * i / (samples-1))));
        window[i][1] = 0;
    }
}

/// @brief fonction callback executant la fft
/// @param samples
/// @param arg
/// @return 0 if everything went right
int callback_process(jack_nframes_t samples, void *arg) {

    process_callback_args* a = (process_callback_args*)arg;

    a->in = jack_port_get_buffer(a->input, samples);
    a->out = jack_port_get_buffer(a->output, samples);

    /*if (a->in == NULL || a->out == NULL) {
        return -1;
    }*/

    for (int k = 0; k < (int)samples; k++) {

        a->signal_in[k][0] = a->in[k];

    }

    // Exécuter la FFT
    fftw_execute(a->forward);

    //Traitement de notre son
    int j = 0;
    int n = (int)(samples/(2 * (int)a->num_sliders));

    for (int i = 0; i < (int)samples/2; i++){
        if ((j = i/(n+1)) >= a->num_sliders) {
            j = a->num_sliders-1;
        }

        a->fourier_transform[i][0] *= a->slider_values[j][0];
        a->fourier_transform[i][1] *= a->slider_values[j][0];

        a->fourier_transform[samples - i - 1][0] *= a->slider_values[j][0];
        a->fourier_transform[samples - i - 1][1] *= a->slider_values[j][0];
    }

    fftw_execute(a->backward);

    for (int i = 0; i < (int)samples; i++) {
        a->out[i] = (jack_default_audio_sample_t)(a->signal_out[i][0]/(samples));
    }

    return 0;
}

/**
 * @brief Initialisation of a process_callback_args structure
 * @param samples
 * @param process_callback_args* a
 */
void declaration_process_callback_args(jack_nframes_t samples, process_callback_args* a) {
    a->num_sliders=31;

    a->slider_values = (double**)malloc(sizeof(double*) * 31);
    

    for (int i = 0 ; i<31; i++){
        //a->slider_value[i][0] pour la valeur du gain du slider i
        //a->slider_value[i][1] pour la valeur de f0 la frequence centrale du slider i (10 sliders)
        //a->slider_value[i][2] pour la valeur de f0 la frequence centrale du slider i (15 sliders)
        //a->slider_value[i][3] pour la valeur de f0 la frequence centrale du slider i (31 sliders)
        a->slider_values[i] = malloc(sizeof(double) * 6);
    }

    for (int i = 0 ; i<10; i++){
        a->slider_values[i][1] = round(31*2*(i+1));
    }

    for (int i = 0 ; i<15; i++){
        a->slider_values[i][2] = round(25*pow(2, 0.66666)*(i+1));
    }

    for (int i = 0 ; i<31; i++){
        a->slider_values[i][3] = round(20*pow(2, 0.3333333)*(i+1));
    }

    a->gain = (double*)malloc(sizeof(double) * samples);

    // Allocation mémoire pour les tableaux FFTW
    a->signal_in  = (fftw_complex*) fftw_malloc(sizeof(fftw_complex) * samples);
    a->signal_out = (fftw_complex*) fftw_malloc(sizeof(fftw_complex) * samples);
    a->fourier_transform = (fftw_complex*) fftw_malloc(sizeof(fftw_complex) * samples);

    // Initialisation des tableaux signal_in et signal_out
    for (int i = 0; i < (int) samples; i++) {
        a->signal_in[i][1] = 0;  // Partie réelle
        a->signal_in[i][0] = 0;  // Partie imaginaire
        a->signal_out[i][0] = 0;
        a->signal_out[i][1] = 0;
        a->fourier_transform[i][0] = 0;
        a->fourier_transform[i][1] = 0;

    }

    // Plan FFTW
    a->forward = fftw_plan_dft_1d((int)samples, a->signal_in, a->fourier_transform, FFTW_FORWARD, FFTW_MEASURE);
    a->backward = fftw_plan_dft_1d((int)samples, a->fourier_transform, a->signal_out, FFTW_BACKWARD, FFTW_MEASURE);
}

/// @brief Nettoyage de la mémoire
/// @param arg structure process_callback_args (voir fft.h)

void free_process_callback_args(process_callback_args* a) {
    if (!a) return;
    fftw_destroy_plan(a->forward);
    fftw_destroy_plan(a->backward);
    fftw_free(a->signal_in);
    fftw_free(a->signal_out);
    fftw_free(a->fourier_transform);
    fftw_free(a->window);
    for (int i = 0; i < a->num_sliders; i++) {
        free(a->slider_values[i]);
    }
    free(a->slider_values);
    free(a->gain);
    free(a);
}

