// SPDX-License-Identifier: GPL-3.0-or-later

//
// Created by eii on 22/03/25.
//

#ifndef SELF_FFT_H
#define SELF_FFT_H
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <complex.h>

int power_of_two(int n);

void fft(int n, double complex *in, double complex *out);

void ifft(int n, double complex *in, double complex *out);

// Effectue la transformation de Fourier discrète en utilisant l'algorithme de Bluestein
// N: taille de la séquence d'entrée
// in :tableau d'entrée de taille N (complexe)
// out:tableau de sortie de taille N (complexe)

void bluestein_fft(int N, double complex *in, double complex *out);
#endif //BLUESTIEN_FFT_H
