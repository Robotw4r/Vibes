// SPDX-License-Identifier: GPL-3.0-or-later

//
// Created by rob on 11/03/25.
//

#ifndef JACK_CONTROL_H
#define JACK_CONTROL_H

#include <jack/jack.h>
#include "fft.h"
#include <string.h>
#include <unistd.h>
#include <stdio.h>
#include <math.h>
/**
 * @struct jack_control_args
 * @brief a structure used to manage JACK server needs
 */
typedef struct
{
    jack_client_t *client;
    const char* name;
    jack_options_t options;
    jack_status_t status;
}jack_control_args;

int sound_op(jack_nframes_t samples, void* arg);
int jack_control(jack_client_t *client, process_callback_args* a);
#endif //JACK_CONTROL_H
