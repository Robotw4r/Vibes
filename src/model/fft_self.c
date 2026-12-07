// SPDX-License-Identifier: GPL-3.0-or-later

//
// Created by eii on 22/03/25.
//

#include "fft_self.h"

#define M_PI 3.14159265358979323846	/* pi */

/**
 * @brief Calculer la plus petite puissance de 2 >= n,car c'est obligé pour radix-2
 * @param n
 * @return int
 */
int power_of_two(int n) {
    int m = 1;
    while (m < n) m <<= 1;
    return m;
}

/**
 * @brief FFT récursive radix-2 simple
 * @param n
 * @param in
 * @param out
 */
void fft(int n, double complex *in, double complex *out) {
    if (n == 1) { out[0] = in[0]; return; }

    double complex *even = malloc(n / 2 * sizeof(double complex)); //les paires
    double complex *odd = malloc(n / 2 * sizeof(double complex)); //les impaires
    double complex *even_out = malloc(n / 2 * sizeof(double complex));
    double complex *odd_out = malloc(n / 2 * sizeof(double complex));

    // Séparer les entrées en parties paires et impaires
    for (int i = 0; i < n / 2; i++) {
        even[i] = in[2 * i];
        odd[i] = in[2 * i + 1];
    }

    // Appels récursifs
    fft(n / 2, even, even_out);
    fft(n / 2, odd, odd_out);

    // Combinaison des résultats
    for (int k = 0; k < n / 2; k++) {
        double complex t = cexp(-2.0 * I * M_PI * k / n) * odd_out[k]; //e^{-j * 2π * k / n}
        out[k] = even_out[k] + t; //La première moitié de la production
        out[k + n / 2] = even_out[k] - t; //La deuxième moitié de la sortie
    }

    free(even); free(odd); free(even_out); free(odd_out);
}

// IFFT simple
/**
 * @brief IFFT récursive radix-2 simple
 * @param n
 * @param in
 * @param out
 */
void ifft(int n, double complex *in, double complex *out) {
    // Conjugaison des entrées
    for (int i = 0; i < n; i++) out[i] = conj(in[i]);

    // Utilisation de la FFT classique
    fft(n, out, out);

    // Conjugaison et normalisation
    for (int i = 0; i < n; i++) out[i] = conj(out[i]) / n;
}

// FFT de Bluestein, c'est pour tous les longeurs de entré

/**
 * @brief FFT de Bluestein, c'est pour tous les longeurs de entré
 * @param N
 * @param in
 * @param out
 */
void bluestein_fft(int N, double complex *in, double complex *out) {
    int M = power_of_two(2 * N - 1); // Taille du vecteur de convolution

    // 1. Préparer les séquences a et b
    double complex *a = calloc(M, sizeof(double complex));
    double complex *b = calloc(M, sizeof(double complex));

    for (int n = 0; n < N; n++) {
        double angle = M_PI * (n * n) / N;
        a[n] = in[n] * cexp(-I * angle);   // a[n] = x[n] * e^{-jπ n² / N}
        b[n] = cexp(I * angle);            // b[n] = e^{jπ n² / N}
        if (n != 0) b[M - n] = cexp(I * angle); // b[-n] = b[M - n]
    }

    // 2. Calculer FFT(a) et FFT(b)
    double complex *A = calloc(M, sizeof(double complex));
    double complex *B = calloc(M, sizeof(double complex));
    fft(M, a, A);
    fft(M, b, B);

    // 3. Produit élément par élément A * B
    double complex *C = calloc(M, sizeof(double complex));
    for (int i = 0; i < M; i++) C[i] = A[i] * B[i];

    // 4. Calcul de l'IFFT
    ifft(M, C, C);

    // 5. Récupération du résultat final, car on a déja fait des convolutions, il manque
    // un partie 'cexp(-I * angle)', on doit multiplier par ca pour obtenir la valeur finale

    for (int k = 0; k < N; k++) {
        double angle = M_PI * (k * k) / N;
        out[k] = C[k] * cexp(-I * angle);
    }

    free(a); free(b); free(A); free(B); free(C);
}
