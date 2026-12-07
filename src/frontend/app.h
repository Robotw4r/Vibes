///@file app.h

// Created by rob on 05/04/25.
//

#ifndef APP_H
#define APP_H

#include <gtk/gtk.h>
#include <stdbool.h>
#include <glib.h>
#include "../model/fft.h"
#include "../model/jack_control.h"

/**
 * @struct CleValeur
 * @brief a structure used to manage files name
 */
typedef struct {
    const char* cle;
    const char* nouvelle_valeur;
} CleValeur;


/**
 * @struct CarouselData
 * @brief a structure to store every image path and theme name
 */
typedef struct
{
    GtkWidget **image;
    GtkWidget **label;
    char **image_paths;
    char **image_labels;
    int current_index;
    int total;
}CarouselData;

/**
 * @struct UserData
 * @brief we need a single structure to use gtk
 */
typedef struct {
    GtkApplication *app;
    GtkWidget *main_window;
    GtkWidget *settings_window;
    int num_sliders;
    GtkWidget **sliders;
    gdouble *gain_values;
    process_callback_args* a;
    GtkWidget *num_sliders_combo;
    GtkWidget *sample_frequency_combo;
    GtkWidget *num_samples_combo;
    GtkWidget *num_per_combo;
    GtkWidget *checkbox;
    jack_control_args* b;
    CarouselData *carousel_data;
}UserData;


static void print_hello (GtkWidget *widget, gpointer data);
static GtkWidget* gtk_set_frame(char* name, int min_width, int min_height);
static GtkWidget* set_box(GtkOrientation orientation, int spacing,int min_width, int min_height);
static GtkWidget* set_widget(GtkWidget *grid, char* name, int left, int top,int width, int height, int spacing_between_widgets, GtkOrientation orientation);
static GtkWidget* set_grid(GtkWidget* box, int columns_spacing, int row_spacing, bool homogeneous);
static GtkWidget* add_button(char* name_of_button, GtkWidget *widget);
static GtkWidget* set_window(GtkApplication *app, char *title, int width, int height, int border_width);
static GtkWidget* create_scale(double min, double max, double step);
void on_settings_button_clicked(GtkWidget *widget, gpointer data);
void on_apply_changes(GtkWidget *widget, gpointer data);
void slider_changed(gpointer data);
static gboolean on_delete_event(GtkWidget *widget, GdkEvent *event, gpointer user_data);
static gboolean on_settigs_delete_event(GtkWidget *widget, GdkEvent *event, gpointer user_data);
char *int_to_string( int i, UserData *data);
int remplace_valeur();
void on_OK_parameters(GtkWidget *widget,gpointer data);
void main_window(GtkApplication *app, gpointer user_data);
void settings_window(GtkApplication *app, gpointer user_data);
void show_image(UserData *data);
void on_next_clicked(GtkButton *button, gpointer user_data);
void on_prev_clicked(GtkButton *button, gpointer user_data);
void apply_theme(const char *theme_name);
void on_theme_clicked(GtkButton *button, gpointer user_data);
GtkWidget* create_carousel( UserData *user_data);
GtkWidget* setup_window(GtkApplication *app, gpointer user_data);
void gtk_activation(int argc, char** argv, process_callback_args* a, jack_control_args* b);
void activate(GtkApplication *app, gpointer user_data);

#endif //APP_H
