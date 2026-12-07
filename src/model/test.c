// SPDX-License-Identifier: GPL-3.0-or-later

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <complex.h>
#include <string.h>


/**
 * \file test.c
 * \brief fichier de test unitaire des fichiers : fft.c fft_self.c jack_control.c
 * \author GUIGMA Rayat-Al Dine
 * \version 01
 * \date derniere modification  30/05/2025
 *
 * huit (08)  fonctions tests sont réalisees 
 * chaque fonction test , hors mis test_power_of_two , a un setup et un teardown propre à elle
 * Couverture des lignes de code à la date du 15/04/25 : 98/100
 * Couverture des fonctions à la date du 15/04/25 : 100/100
 *
 */

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <setjmp.h>
#include <stdint.h>
#include <unistd.h>
#include <jack/jack.h>

#include <cmocka.h>
#include "fft.h"
#include "fft_self.h"
#include "jack_control.h"  


#ifndef M_PI
#define M_PI 3.14159265358979323846  /* pi */
#endif

/**
 * \typedef uintmax_t
 * \brief entier non signe 64 bits
 */

/**
 * \typedef intmax_t
 * \brief entier signe 64 bits
 */
 
/**
 * \struct in_data
 * \brief deux tableau  de nombre complexe
 *
 * la transformee a en entree des reels et fournie en sortie des nombres complexes
 * cette structure permet donc acceder à l'entree et à la sortie de la transformee de fourier
 *
 */

typedef uint64_t uintmax_t;
typedef int64_t intmax_t;
typedef struct {
    double complex *input ;
    double complex *output;
} in_data;


 
static int teardown(void **state) ;
static void test_callback_process(void **state);
static int teardown_jack(void **state);
/****************TEST FFT****************/

 
/**
 * \fn static void test_init_hann_window(void **state)
 * \brief Teste la fonction init_hann_window définie dans fft.c
 * \param[in] state Pointeur vers un pointeur de donnee
 *
 * Elle verifie que les valeurs reelles correspondent à la formule de la fenêtre
 * (les imaginaires sont nulles)
 */

static void test_init_hann_window(void **state) {
    (void) state;  // éviter un avertissement de compilation si non utilisé

    jack_nframes_t samples = 8;
    fftw_complex *window = fftw_malloc(sizeof(fftw_complex) * samples);
    assert_non_null(window);
    double valeur =0;

    init_hann_window(window, samples);

    for (jack_nframes_t i = 0; i < samples; ++i) {
        valeur  = 0.5 * (1.0 - cos(2.0 * M_PI * i / (samples - 1)));
        assert_float_equal(creal(window[i]), valeur, 0.001);
        assert_float_equal(cimag(window[i]), 0.0, 0.001); // Imaginaire = 0
    }

    fftw_free(window);
}   //memoire toujours accessible du a l'appel de la librairie jack


/**
 * \fn void *__wrap_jack_port_get_buffer(jack_port_t *port, jack_nframes_t sample_size)
 * \brief Simulation(mock) de la fonction jack_port_get_buffer de la librairie JACK
 * \param[in] port Pointeur vers un port JACK
 * \param[in] sample_size Nombre d'échantillons
 * \return Pointeur simulé
 *
 * Utile pour simuler le comportement de la fonction jack_port_get_buffer
 *
 */
/* process_callback_args: structure contient toutes les données nécessaires pour effectuer le traitement :

	signaux complexes pour la FFT,ports JACK pour recevoir et envoyer l'audio , slider_values, gain, num_sliders, f_s )
*/
/* callback : recevoir un signal audio via JACK - le convertir en fréquence avec FFTW - appliquer des modifications via des sliders (gain par bande)-reconvertirle tout et envoie le résultat à la sortie.*/

float *__wrap_jack_port_get_buffer(jack_port_t *port, jack_nframes_t sample_size){
	//check_expected_ptr(port);
	//check_expected(sample_size);

	float *s = (float*)malloc(sample_size * sizeof(float));
	if (port ==  (jack_port_t*)1){
		for (int i = 0; i < (int)sample_size; i++) {
			s[i] = (float)(i % 256);  // Valeurs simples pour l'exemple
		}
	}else if (port ==  (jack_port_t*)2){
		for (int i = 0; i < (int)sample_size; i++) {
			s[i] = (float)0;  // Valeurs simples pour l'exemple
		}
	}
	return s;
}
 
/**
 * \fn static int setup(void **state)
 * \brief initialisation des variables de la structure process_callback_args 
 * \param[out] state Pointeur  vers un pointeur de donnee
 * \return 0 en cas de succes, -1 en cas d'échec 
 *
 */
// Fonction de setup pour initialiser les données avant chaque test
static int setup(void **state) {
    process_callback_args *args = (process_callback_args*)malloc(sizeof(process_callback_args));
    if (args == NULL) {
        return -1;
    }

    // Taille réduite à 52 échantillons
    size_t sample_size = 16;


    args->signal_in = (fftw_complex*)fftw_malloc(sizeof(fftw_complex) * sample_size);
    if (args->signal_in == NULL) return -1;

    args->signal_out = (fftw_complex*)fftw_malloc(sizeof(fftw_complex) * sample_size);
    if (args->signal_out == NULL) return -1;

    args->fourier_transform = (fftw_complex*)fftw_malloc(sizeof(fftw_complex) * sample_size);
    if (args->fourier_transform == NULL) return -1;

    args->output_overlap = (fftw_complex*)fftw_malloc(sizeof(fftw_complex) * sample_size);
    if (args->output_overlap == NULL) return -1;

  
    args->forward = fftw_plan_dft_1d((int)sample_size, args->signal_in, args->fourier_transform, FFTW_FORWARD, FFTW_MEASURE);
    args->backward = fftw_plan_dft_1d((int)sample_size, args->fourier_transform, args->signal_out, FFTW_BACKWARD, FFTW_MEASURE);

    args->slider_values = (double**)malloc(sizeof(double*) * 4);  
    if (args->slider_values == NULL) return -1;
    for (int i = 0; i < 4; i++) {
        args->slider_values[i] = (double*)malloc(sizeof(double) * 2);
        if (args->slider_values[i] == NULL) return -1;
    }

    args->gain = (double*)malloc(sizeof(double));
    if (args->gain == NULL) return -1;

    args->num_sliders = 4;
    args->f_s = 44100;  // fréquence d'échantillonnage
    args->input = (jack_port_t*)1;  // Port JACK simulé (pour le test)
    args->output = (jack_port_t*)2; // Port JACK simulé (pour le test)

    // Affectation de l'état
    *state = args;
    return 0;
}


/**
 * \fn static void test_callback_process(void **state)
 * \brief Test de la fonction callback_process
 * \param[in,out] state Pointeur vers une variable de la structure process_callback_args 
 *
 * Elle simule un traitement audio avec un signal qui retourne 0 (succès).
 */
static void test_callback_process(void **state) {
	process_callback_args *args = (process_callback_args*)(*state);

	size_t sample_size = 16;
	
	for (int j = 0; j < args->num_sliders; j++) {
		//args->slider_values[j][0] = 1.0;  // Exemple
		args->slider_values[j][1] = 1.0;
	}

	int result = callback_process(sample_size, args);

	printf("%d", result);
	assert_int_equal(result, 0);  
	assert_non_null(args->out);   
	
}

/**
 * \fn static int teardown(void **state)
 * \brief Libère la memoire alloue par setup
 * \param[in,out] state Pointeur vers la structure à liberer
 * \return 0
 *
 */
// Fonction de teardown pour libérer les ressources après chaque test
static int teardown(void **state) {
	process_callback_args *args = (process_callback_args*)(*state);

	// Libération de la mémoire allouée
	fftw_free(args->signal_in);
	fftw_free(args->signal_out);
	fftw_free(args->fourier_transform);
	fftw_free(args->output_overlap);
	free(args->in);
	free(args->out);
	for (int i = 0; i < 4; i++) {
		free(args->slider_values[i]);
	}
	free(args->slider_values);
	free(args->gain);
	fftw_destroy_plan(args->forward);
    fftw_destroy_plan(args->backward);
	fftw_cleanup();

	free(args);


	return 0;
}

/**
 * \fn static void test_declaration_process_callback_args(void **state)
 * \brief Test de la fonction declaration_process_callback_args
 * \param[in] state 
 *
 *   verifier si les buffers sont initialises à zero.
 */
static void test_declaration_process_callback_args(void **state) {
    (void)state;
    jack_nframes_t samples = 8;
    
    process_callback_args *a = malloc(sizeof(process_callback_args));
    assert_non_null(a);

    declaration_process_callback_args(samples, a);

   
    for (int i = 0; i < (int)samples; i++) {
        assert_float_equal(creal(a->signal_in[i]), 0.0, 1e-6);
        assert_float_equal(cimag(a->signal_in[i]), 0.0, 1e-6);
        assert_float_equal(creal(a->signal_out[i]), 0.0, 1e-6);
        assert_float_equal(cimag(a->signal_out[i]), 0.0, 1e-6);
        assert_float_equal(creal(a->fourier_transform[i]), 0.0, 1e-6);
        assert_float_equal(cimag(a->fourier_transform[i]), 0.0, 1e-6);
    }

    // Liere la memoire
    //free_process_callback_args(a);
    fftw_destroy_plan(a->forward);
            fftw_destroy_plan(a->backward);
    for (int i = 0; i < a->num_sliders; i++) {
        free(a->slider_values[i]);
    }
    fftw_free(a->signal_in);
            fftw_free(a->signal_out);
            fftw_free(a->fourier_transform);
            free(a->slider_values);
           free(a->gain);
    free(a);
}


/**
 * \fn static void test_free_process_callback_args(void **state)
 * \brief Test de la fonction free_process_callback_args
 * \param[in] state 
 *
 *   verifier la liberation affective de la variable de la structure process_callback_args
 */
static void test_free_process_callback_args(void **state){
(void)state;
 process_callback_args* a = malloc(sizeof(process_callback_args));
  assert_non_null(a);
  size_t samples = 16;
    a->num_sliders = 5;
    
    a->slider_values = malloc(sizeof(double*) * a->num_sliders);
    assert_non_null(a->slider_values);
    
    for (int i = 0; i < a->num_sliders; i++) {
        a->slider_values[i] = malloc(sizeof(double) * 4);
         assert_non_null(a->slider_values[i]);
    }

    a->gain = malloc(sizeof(double) *  a->num_sliders);
    assert_non_null(a->gain);
    
    a->signal_in = fftw_malloc(sizeof(fftw_complex) * samples);
    a->signal_out = fftw_malloc(sizeof(fftw_complex) * samples);
    a->fourier_transform = fftw_malloc(sizeof(fftw_complex) * samples);
    a->window = fftw_malloc(sizeof(fftw_complex) * samples);
     assert_non_null(a->signal_in);
    assert_non_null(a->signal_out);
    assert_non_null(a->fourier_transform);
    assert_non_null(a->window);

    a->forward = fftw_plan_dft_1d(samples, a->signal_in, a->fourier_transform, FFTW_FORWARD, FFTW_ESTIMATE);
    a->backward = fftw_plan_dft_1d(samples, a->fourier_transform, a->signal_out, FFTW_BACKWARD, FFTW_ESTIMATE);
   assert_non_null(a->forward);
    assert_non_null(a->backward);
    
    free_process_callback_args(a);
    
    // assert_null(a);

 }


/**********TEST FFT_SELF************************/


//test de la fonction puissance de 2
// prototype: int power_of_two(int n);
/**
 * \fn static void test_power_of_two(void **state) 
 * \brief test la fonction puissance de 2 par comparaison
 *
 */
 static void test_power_of_two(void **state) {
                
                (void) state ;
            assert_int_equal(power_of_two(1), 1);
            assert_int_equal(power_of_two(16), 16);
            assert_int_equal(power_of_two(3), 4);
            assert_int_not_equal(power_of_two(7), 7); 
               
        }

//void fft(int n, double complex *in, double complex *out);
/**
 * \fn static int setup_fft(void **state)
 * \brief initialisation de l'entree avec l'impulsion de dirac
 * \param[in] state pointeur vers un pointeur de donnee 
 *
 * \return -1 si  échec de l'initialisation
 * \return 0 si reussite de l'initialisation
 *
 */
 static int setup_fft(void **state) {
	double complex *input = NULL, *output = NULL;
	input = (double complex *) calloc (4, sizeof(double complex));
	output = (double complex *) calloc (4, sizeof(double complex));
	if(input==NULL|| output==NULL) return -1;


	*input = 1.0 + 0*I;
	for (int i=1; i<4;i++)
	{
	*(input+i) = 0.0 + 0.0*I;
	} 

	in_data *data =NULL;
	data=(in_data*) calloc(1,sizeof(in_data));
	if (data==NULL) {
	return -1;
	}
	data->input = input;
	data->output = output;
	*state = data;


	return 0;
}

/**
 * \fn static void test_fft(void **state)
 * \brief test de la fonction fft avec pour entree une impulsion de dirac
 * \param[in] state pointeur vers les tableaux d'entres et de sortie definit dans le setup'
 *
 */

static void test_fft(void **state) {
            int i=0;
            assert_non_null(*state);
            in_data *data =*state;
           
         fft(4,data->input,data->output);
         for (i=0;i<4;i++){
         assert_double_equal(creal(data->output[i]),1.0,0.01);
          assert_double_equal(cimag(data->output[i]),0.0,0.01);
         }

 }

/**
 * \fn static int teardown_fft (void **state)
 * \brief liberation de l'espace alloue par le setup_fft
 * \param[in] state pointeur vers un pointeur de donnee 
 *
 * \return 0 
 *
 */
static int teardown_fft (void **state){
           in_data *data = *state;
            free(data->input);

            free(data->output);
            free(data);
            return 0;
}

//void ifft(int n, double complex *in, double complex *out);
/**
 * \fn static int setup_ifft(void **state)
 * \brief initialisation avec la constante 1
 * \param[in] state pointeur vers un pointeur de donnee 
 *
 * \return -1 si  échec de l'initialisation
 * \return 0 si reussite de l'initialisation
 *
 */

static int setup_ifft(void **state)
        {
           double complex *input = NULL, *output = NULL;
            input = (double complex *) calloc (4, sizeof(double complex));
        output = (double complex *) calloc (4, sizeof(double complex));
            if(input==NULL|| output==NULL) return -1;

            for (int i=0; i<4;i++)
            {
                 *(input+i)= 1.0 + 0*I;
            } 

         in_data *data =NULL;
           data=(in_data*) calloc(1,sizeof(in_data));
           if (data==NULL) {
           return -1;
           }
           data->input = input;
           data->output = output;
            *state = data;         
           return 0;
}


/**
 * \fn static void test_ifft(void **state)
 * \brief test de la fonction ifft avec pour entree la constante 1
 * \param[in] state pointeur vers un pointeur de donnee 
 *
 */
 static void test_ifft(void **state){
            int i=0;
            assert_non_null(*state);
            in_data *data =*state;
           
         ifft(4,data->input,data->output);
         for (i=1;i<4;i++){
         assert_double_equal(creal(data->output[i]),0.0,0.01);
          assert_double_equal(cimag(data->output[i]),0.0,0.01);
         }

         assert_double_equal(creal(data->output[0]),1.0,0.01);
          assert_double_equal(cimag(data->output[0]),0.0,0.01);

         for (i=1;i<4;i++){
         assert_double_equal(creal(data->output[i]),0.0,0.01);
          assert_double_equal(cimag(data->output[i]),0.0,0.01);
         }

}

/**
 * \fn static int teardown_ifft(void **state)
 * \brief liberation de l'espace alloue par le setup_ifft
 * \param[in] state pointeur vers un pointeur de donnee 
 * \return 0 
 *
 */
static int teardown_ifft (void **state) {
           in_data *data = *state;
            free(data->input);

            free(data->output);
            free(data);
            return 0;

        }


// Cas test : transformée de {1, 0, 0, 0}
/**
 * \fn static int setup_bluestein_fft(void **state)
 * \brief initialisation de l'entree avec l'impulsion de dirac
 * \param[in] state pointeur vers un pointeur de donnee 
 *
 * \return -1 si  échec de l'initialisation
 * \return 0 si reussite de l'initialisation
 *
 */

static int setup_bluestein_fft(void **state){
           double complex *input = NULL, *output = NULL;
            input = (double complex *) calloc (4, sizeof(double complex));
        output = (double complex *) calloc (4, sizeof(double complex));
            if(input==NULL|| output==NULL) return -1;


            *input = 1.0 + 0*I;
            for (int i=1; i<4;i++)
            {
                 *(input+i) = 0.0 + 0.0*I;
            } 

         in_data *data =NULL;
           data=(in_data*) calloc(1,sizeof(in_data));
           if (data==NULL) {
           return -1;
           }
           data->input = input;
           data->output = output;
            *state = data;

         
           return 0;
}

/**
 * \fn static void test_bluestein_fft(void **state)
 * \brief test de la fonction dft avec pour entree une impulsion de dirac
 * \param[in] state pointeur vers les tableaux d'entres et de sortie definit dans le setup'
 *
 */
static void test_bluestein_fft(void **state) {

            int i=0;
            assert_non_null(*state);
            in_data *data =*state;

            bluestein_fft(4,data->input,data->output);

           for (i=0;i<4;i++){
         assert_double_equal(creal(data->output[i]),1.0,0.01);
          assert_double_equal(cimag(data->output[i]),0.0,0.01);
         }

}

/**
 * \fn static int teardown_bluestein_fft void **state)
 * \brief liberation de l'espace alloue par le setup_fft
 * \param[in] state pointeur vers un pointeur de donnee 
 *
 * \return 0 
 *
 */
static int teardown_bluestein_fft (void **state){
           in_data *data = *state;
            free(data->input);

            free(data->output);
            free(data);
            return 0;

}

/****************TEST JACK_CONTROL***************/
/**
 * \fn static int setup_jack(void **state)
 * \brief Initialise la variable de la structure process_callback_args 
 * \param[in] state pointeur vers un pointeur de donnee 
 *
  * \return -1 si  échec de l'initialisation
 * \return 0 si reussite de l'initialisation
 */
static int setup_jack(void **state) {
	size_t sample_size = 8;

	process_callback_args *args = malloc(sizeof(process_callback_args));
	if (!args) return -1;

	args->num_sliders = 10;

	args->output_overlap = fftw_malloc(sizeof(fftw_complex) * sample_size);
	args->signal_in = fftw_malloc(sizeof(fftw_complex) * sample_size);
	args->signal_out = fftw_malloc(sizeof(fftw_complex) * sample_size);
	args->fourier_transform = fftw_malloc(sizeof(fftw_complex) * sample_size);

	args->in = malloc(sizeof(jack_default_audio_sample_t) * sample_size);
	args->out = malloc(sizeof(jack_default_audio_sample_t) * sample_size);

	args->slider_values = malloc(sizeof(double*) * args->num_sliders);
	args->gain = malloc(sizeof(double) * sample_size);

	if (!args->signal_in || !args->signal_out || !args->fourier_transform ||
	!args->in || !args->out || !args->slider_values || !args->output_overlap || !args->gain) {
	teardown((void**)&args);
	return -1;
	}

	memset(args->signal_in, 0, sizeof(fftw_complex) * sample_size);
	memset(args->fourier_transform, 0, sizeof(fftw_complex) * sample_size);

	for (int i = 0; i < args->num_sliders; i++) {
	args->slider_values[i] = malloc(sizeof(double) * 2);
	if (!args->slider_values[i]) {
	teardown((void**)&args);
	return -1;
	}
	}

	args->f_s = 2000;
	args->input = (jack_port_t*)1;
	args->output = (jack_port_t*)2;

	args->forward = fftw_plan_dft_1d(sample_size, args->signal_in, args->fourier_transform, FFTW_FORWARD, FFTW_ESTIMATE);
	if (!args->forward) {
	teardown((void**)&args);
	return -1;
	}

	args->backward = fftw_plan_dft_1d(sample_size, args->fourier_transform, args->signal_out, FFTW_BACKWARD, FFTW_ESTIMATE);
	if (!args->backward) {
	teardown((void**)&args);
	return -1;
	}

	*state = args;
    return 0;
}


/**
 * \fn jack_port_t *__wrap_jack_port_register(jack_client_t *client, const char *port_name, const char *port_type,
                                unsigned long flags, unsigned long buffer_size)
 * \brief Mock de la fonction jack_port_register
 *
 *
 * \param client Client JACK 
 * \param port_name Nom du port 
 * \param port_type Type de port 
 * \param flags Indicateurs de port 
 * \param buffer_size Taille du tampon 
 *
 * \return Pointeur simulé
 */
jack_port_t *__wrap_jack_port_register(jack_client_t *client, const char *port_name, const char *port_type,
                                unsigned long flags, unsigned long buffer_size) {

	(void)client;
	(void)port_name;
	(void)port_type;
	(void)flags;
	(void)buffer_size;
    return mock_type(jack_port_t *);
}

//jack_nframes_t jack_get_buffer_size(jack_client_t *client);

/**
 * \fn jack_nframes_t __wrap_jack_get_buffer_size(jack_client_t *client
 * \brief Mock de la fonction jack_get_buffer_size.
 *
 * \param client Client JACK 
 *
 * \return taille de tampon simulee
 */
jack_nframes_t __wrap_jack_get_buffer_size(jack_client_t *client){
 (void)client;
return mock_type (jack_nframes_t);
}




/**
 * \fn static int teardown_ifft(void **state)
 * \brief liberation de l'espace alloue par le setup_ifft
 * \param[in] state pointeur vers un pointeur de donnee 
 * \return 0 
 *
 */
static void test_jack_control(void **state) {
    process_callback_args *args = (process_callback_args*)(*state);


  
    will_return(__wrap_jack_port_register, (jack_port_t*)1); // input
    will_return(__wrap_jack_port_register, (jack_port_t*)2); // output
    will_return(__wrap_jack_get_buffer_size, 8);             // buffer size

    int ret = jack_control(NULL, args);

    assert_int_equal(ret, 0);

 
}
/**
 * \fn static int teardown_jack(void **state)
 * \brief liberation de l'espace alloue par le setup_ifft
 * \param[in] state pointeur vers un pointeur de donnee 
 * \return 0 
 *
 */

static int teardown_jack(void **state) {
    process_callback_args *args = (process_callback_args*)(*state);

    if (!args) return 0;

    fftw_free(args->signal_in);
    fftw_free(args->signal_out);
    fftw_free(args->fourier_transform);
    fftw_free(args->output_overlap);

    free(args->in);
    free(args->out);

    if (args->slider_values) {
        for (int i = 0; i < args->num_sliders; i++) {
            free(args->slider_values[i]);
        }
        free(args->slider_values);
    }

    free(args->gain);

    if (args->forward) fftw_destroy_plan(args->forward);
    if (args->backward) fftw_destroy_plan(args->backward);
fftw_cleanup();
    free(args);
    *state = NULL;

    return 0;
}

/******** MAIN************/


int main(void) {
    const struct CMUnitTest tests[] = {
   
    	cmocka_unit_test(test_init_hann_window), //fft.c
	cmocka_unit_test_setup_teardown(test_callback_process,setup,teardown), //a corriger
	cmocka_unit_test(test_declaration_process_callback_args),
	cmocka_unit_test(test_free_process_callback_args),
            cmocka_unit_test(test_power_of_two), //fft_self.c
            cmocka_unit_test_setup_teardown(test_fft,setup_fft,teardown_fft),
            cmocka_unit_test_setup_teardown(test_ifft,setup_ifft,teardown_ifft),
            cmocka_unit_test_setup_teardown(test_bluestein_fft,setup_bluestein_fft,teardown_bluestein_fft),
            cmocka_unit_test_setup_teardown(test_jack_control,setup_jack,teardown_jack),     //jack_control
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}


