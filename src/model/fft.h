// SPDX-License-Identifier: GPL-3.0-or-later
///@file fft.h
///
#ifndef FFT_H
#define FFT_H

#include <fftw3.h>
#include <jack/jack.h>

/// @struct process_callback_args
/// @brief Structure used for the process in JACK's callback
typedef struct {
    fftw_complex *signal_in;         // Signal complexe d'entrée (FFTW)
    fftw_complex *signal_out;        // Résultat de la FFT
    fftw_complex *fourier_transform; // Optionnel, pour stockage temporaire
    jack_default_audio_sample_t *in; // Signal d'entrée brut (audio)
    jack_default_audio_sample_t *out;// Signal de sortie (audio)
    fftw_complex *window;                   // Fenêtre (Hann, Hamming, etc.)
    fftw_complex *output_overlap;
    fftw_plan forward;               // Plan FFTW pour FFT directe
    fftw_plan backward;              // Plan FFTW pour IFFT
    jack_port_t *input;              // Port JACK d'entrée
    jack_port_t *output;             // Port JACK de sortie
    double **slider_values;          // Tableau de valeurs de chaque slider
    double *gain;
    int num_sliders;                 // Nombre de sliders
    int f_s;                         // number of frames
} process_callback_args;


void init_hann_window(fftw_complex *window, jack_nframes_t samples);
int callback_process(jack_nframes_t samples, void *arg);
void declaration_process_callback_args(jack_nframes_t samples, process_callback_args* a);
void free_process_callback_args(process_callback_args* a);

#endif // FFT_H
