// SPDX-License-Identifier: GPL-3.0-or-later

//
// Created by rob on 11/02/25.
//

#include <fftw3.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>
#include "model/fft.h"
#include "frontend/app.h"
#include "model/jack_control.h"


int main(int argc, char **argv){

    process_callback_args* a = (process_callback_args*)fftw_malloc(sizeof(process_callback_args));
    if (a == NULL) {
        fprintf(stderr, "Erreur d'allocation mémoire pour process_callback_args\n");
        return 0;
    }

    jack_control_args *b;
    
    gtk_activation(argc, argv, a, b);

    return 0;
}
