///@file app.c

#include "app.h"
#include <gtk/gtk.h>
#include <stdbool.h>
#include "../model/fft.h"
#include <glib.h>
#include <stdlib.h>
#include <math.h>
#include "../model/jack_control.h"
#include <dirent.h>

#define MAX_LINE 1024

/**
 * @brief Initialisation of a widget of type GTK_FRAME()
 * @param name
 * @param width
 * @param height
 * @return GtkWidget*
 */
static GtkWidget* set_frame(char* name, int width, int height) {
  GtkWidget* frame = gtk_frame_new(name);
  gtk_widget_set_size_request(frame, width, height);
  return frame;
}

/**
 * @brief Initialisation of a widget of type GTK_BOX()
 * @param orientation
 * @param min_width
 * @param min_height
 * @param spacing
 * @return GtkWidget*
 */
static GtkWidget* set_box(GtkOrientation orientation,int min_width, int min_height, int spacing) {
  GtkWidget *box = gtk_box_new(orientation, spacing); //Orientation pour l'agencement des bouttons soit GTK_ORIENTATION_VERTICAL soit GTK_ORIENTATION_HORIZONTAL
  gtk_widget_set_size_request(box, min_width, min_height);
  return box;
}

/**
 * @brief Function that puts a GtkWidget with a label in a window
 * @param grid
 * @param name
 * @param left
 * @param top
 * @param width
 * @param height
 * @param spacing_between_widgets
 * @param orientation
 * @return GtkWidget* (GTK_BOX)
 */
static GtkWidget* set_widget(GtkWidget *grid, char* name, int left, int top, int width, int height, int spacing_between_widgets, GtkOrientation orientation) {
  GtkWidget *frame = set_frame(name, 0, 0);
  GtkWidget *box = set_box(orientation, spacing_between_widgets, 0, 10);
  gtk_container_add(GTK_CONTAINER(frame), box);
  gtk_grid_attach(GTK_GRID(grid), frame, left, top, width, height);
  return box;
}

/**
 * @brief Function creating a grid for a better organisation of widgets in the window
 * @param box
 * @param columns_spacing
 * @param row_spacing
 * @param homogeneous
 * @return GtkWidget* (GTK_GRID)
 */
static GtkWidget* set_grid(GtkWidget* box, int columns_spacing, int row_spacing, bool homogeneous) {
  GtkWidget *grid = gtk_grid_new();
  gtk_grid_set_column_homogeneous(GTK_GRID(grid), homogeneous);
  gtk_grid_set_row_homogeneous(GTK_GRID(grid), homogeneous);
  gtk_grid_set_column_spacing(GTK_GRID(grid), columns_spacing);
  gtk_grid_set_row_spacing(GTK_GRID(grid), row_spacing);
  gtk_box_pack_start (GTK_BOX(box), grid, TRUE, TRUE, 0);
  return grid;
}

/**
 * @brief Function that creates a button and puts it in a GTK_BOX
 * @param name_of_button
 * @param box
 * @return GtkWidget*
 */
static GtkWidget* add_button(char* name_of_button, GtkWidget *box) {
  GtkWidget *button = gtk_button_new_with_label(name_of_button);
  gtk_box_pack_start(GTK_BOX(box), button, TRUE, TRUE, 0);
  return button;
}

/**
 * @brief Function that creates a window with the right specifications
 * @param app
 * @param title
 * @param min_width
 * @param min_height
 * @param border_width
 * @return GtkWidget* (GTK_WINDOW)
 */
static GtkWidget* set_window(GtkApplication *app, char *title, int min_width, int min_height, int border_width) {

  GtkWidget *window = gtk_application_window_new (app);
  gtk_window_set_title (GTK_WINDOW (window), title);
  gtk_window_set_default_size (GTK_WINDOW (window), min_width, min_height);
  gtk_container_set_border_width(GTK_CONTAINER(window), border_width);

  return window;
}

/**
 * @brief Function that creates sliders
 * @param min
 * @param max
 * @param step
 * @return GtkWidget* (GTK_SCALE)
 */
static GtkWidget* set_scale(double min, double max, double step) {
  GtkWidget *slider = gtk_scale_new_with_range(GTK_ORIENTATION_VERTICAL, min, max, step);
  gtk_range_set_inverted(GTK_RANGE(slider), TRUE);
  gtk_scale_set_draw_value(GTK_SCALE(slider), TRUE);
  gtk_range_set_value(GTK_RANGE(slider), max/2);
  gtk_widget_set_size_request(slider, 50, 200);
  return slider;
}

/**
 * @brief Fonction that activates settings_window() when settings () paramètres button is clicked
 * @param widget
 * @param user_data
 */
void on_settings_button_clicked(GtkWidget *widget, gpointer user_data) {
  UserData *data = (UserData*)user_data;

  if (data->settings_window == NULL) {
    settings_window(data->app, data);
  }

}

/**
 * @brief Function that stores sliders values every time a slider's moved
 * @param widget
 * @param data
 */
void on_apply_changes(GtkWidget *widget, gpointer data) {
  UserData *sliders_data = (UserData *)data;

  for (int i = 0; i < sliders_data->num_sliders; i++) {

    sliders_data->a->slider_values[i][0] = gtk_range_get_value(GTK_RANGE(sliders_data->sliders[i]));

    //g_print("value of slider %d : %lf\n", i, sliders_data->a->slider_values[i][1]);
  }

  //g_print("Changements appliqués\n");
}

/**
 * @brief Function that detects whether a slider changed or not
 * @param data
 */
void slider_changed(gpointer data){
  UserData *sliders_data = (UserData *)data;
  for (int i = 0; i < sliders_data->num_sliders; i++){
    g_signal_connect(sliders_data->sliders[i], "value-changed", G_CALLBACK(on_apply_changes), data);
  }
}

/**
 * @brief A function that close properly the app
 * @param widget 
 * @param event 
 * @param user_data 
 * @return gboolean (bool)
 */
static gboolean on_delete_event(GtkWidget *widget, GdkEvent *event, gpointer user_data){
  UserData *data = (UserData *)user_data;

  if (data->settings_window != NULL){
    //if (gtk_widget_get_visible(GTK_WIDGET(data->parameters_window))){
    jack_deactivate(data->b->client);
    free_process_callback_args(data->a);

    gtk_window_close(GTK_WINDOW(data->settings_window));
    //}
  }
  //jack_client_close(client);
  //system("jack_control stop");
  //g_free(data->gain_values);
  //g_free(data);
  return FALSE;
}

/**
 * @brief In case the user closes the settings window without applying chages
 * @param widget
 * @param event
 * @param user_data
 * @return FALSE if quit button clicked
 */
static gboolean on_settings_delete_event(GtkWidget *widget, GdkEvent *event, gpointer user_data){
  UserData *data = (UserData *)user_data;
  data->settings_window = NULL;
  return FALSE;
}

//Cette fonction à pour objectif d'écrire les bons labels aux bons endroits
/**
 * @brief This function puts the right label at the right place
 * @param i 
 * @param data 
 * @return char*
 */
char *int_to_string( int i, UserData *data){
  char *str = (char*)malloc(sizeof(char)*200);

switch (data->num_sliders) {

  case 3:
    if (i == 0){
      snprintf(str, sizeof(str), "%1.2f-%1.2fkHz", 0.02, 0.25);
    }else if (i == 1){
      snprintf(str, sizeof(str), "%1.1f-%dkHz", 0.2, 4);
    }else if (i == 2){
      snprintf(str, sizeof(str), "%d-%dkHz", 4, 20);
    }
  break;

  case 5:
    if (i == 0){
      snprintf(str, sizeof(str), "%1.2f-%1.2fkHz", 0.02, 0.08);
    }else if (i == 1){
      snprintf(str, sizeof(str), "%1.2f-%1.2fkHz", 0.08, 0.25);
    }else if (i == 2){
      snprintf(str, sizeof(str), "%1.2f-%dkHz", 0.25, 1);
    }else if (i == 3){
      snprintf(str, sizeof(str), "%d-%dkHz", 1, 4);
    }else if (i == 4){
      snprintf(str, sizeof(str), "%d-%dkHz", 4, 20);
    }
  break;

  case 10:
    sprintf(str, "%d-%d Hz", (int)round(31.25*pow(2,i)/sqrt(2)), (int)round(31.25*pow(2, i)*sqrt(2)));
    //g_print("%s\n", str);
  break;

  case 15:
    sprintf(str, "%d-%d Hz", (int)round(25*pow(2, i*0.66666)/sqrt(pow(2, 0.66666))), (int)round(25*pow(2, i*0.666666)*sqrt(pow(2, 0.66666))));
    //g_print("%s\n", str);
  break;

  case 31:
    sprintf(str, "%d-%d Hz", (int)round(20*pow(2, 0.33333333*i)/sqrt(pow(2, 0.333333))), (int)round(20*pow(2, 0.33333*i)*sqrt(pow(2, 0.333333))));
  break;

}

  return str;
}

/**
 * @brief Function to replace values in QjackCtl.conf in order to apply changes made by the user
 * @param chemin 
 * @param paires 
 * @param nb_paires 
 * @return 0 if everything went right else 1
 */
int remplace_valeurs(const char* chemin, const CleValeur* paires, size_t nb_paires) {
  FILE *fichier = fopen(chemin, "r");
  if (!fichier) {
    perror("Erreur d'ouverture du fichier original");
    return 1;
  }

  FILE *temp = tmpfile();
  if (!temp) {
    perror("Erreur de création du fichier temporaire");
    fclose(fichier);
    return 1;
  }

  char ligne[MAX_LINE];
  int ligne_modifiee;

  while (fgets(ligne, sizeof(ligne), fichier)) {
    ligne_modifiee = 0;

    for (size_t i = 0; i < nb_paires; i++) {
      size_t len_cle = strlen(paires[i].cle);

      if (strncmp(ligne, paires[i].cle, len_cle) == 0 && ligne[len_cle] == '=') {
        fprintf(temp, "%s=%s\n", paires[i].cle, paires[i].nouvelle_valeur);
        ligne_modifiee = 1;
        break;  // une ligne ne doit correspondre qu'à une seule clé
      }
    }

    if (!ligne_modifiee) {
      fputs(ligne, temp);  // garde la ligne originale
    }
  }

  // Réécriture du fichier original
  freopen(chemin, "w", fichier);
  rewind(temp);

  while (fgets(ligne, sizeof(ligne), temp)) {
    fputs(ligne, fichier);
  }

  fclose(fichier);
  fclose(temp);
  return 0;
}

/**
 * @brief Function to prevent the event when user clicks on OK to apply jack setup
 * @param widget
 * @param user_data
 */
void on_OK_parameters(GtkWidget *widget,gpointer user_data){
  UserData *data = (UserData*)user_data;

  //Il faut arrêter JACK avant de faire des changements
  //system("jack_control stop

  //Récupération de la valeur du champ nombre de sliders
  GtkTreeIter num_sliders_iter;
  GtkTreeModel *num_sliders_model;
  gchar *num_sliders_value;

  gtk_combo_box_get_active_iter(GTK_COMBO_BOX(data->num_sliders_combo), &num_sliders_iter);
  num_sliders_model = gtk_combo_box_get_model(GTK_COMBO_BOX(data->num_sliders_combo));
  gtk_tree_model_get(num_sliders_model, &num_sliders_iter, 0, &num_sliders_value, -1);
  //g_print("%s\n", num_sliders_value);
  data->num_sliders = atoi(num_sliders_value);
  data->a->num_sliders = data->num_sliders;
  //Allocation de data->gain_values
  if (data->gain_values == NULL){
    data->gain_values = (gdouble*)g_malloc(sizeof(gdouble)*data->num_sliders);
  }


  //Récupération de la valeur du champ fréquence d'échantillonnage
  GtkTreeIter sample_frequency_iter;
  GtkTreeModel *sample_frequency_model;
  gchar *sample_frequency_value;

  gtk_combo_box_get_active_iter(GTK_COMBO_BOX(data->sample_frequency_combo), &sample_frequency_iter);
  sample_frequency_model = gtk_combo_box_get_model(GTK_COMBO_BOX(data->sample_frequency_combo));
  gtk_tree_model_get(sample_frequency_model, &sample_frequency_iter, 0, &sample_frequency_value, -1);
  //g_print("%s\n", sample_frequency_value);

  //Récupération de la valeur du champ nombre d'échantillons
  GtkTreeIter num_samples_iter;
  GtkTreeModel *num_samples_model;
  gchar *num_samples_value;

  gtk_combo_box_get_active_iter(GTK_COMBO_BOX(data->num_samples_combo), &num_samples_iter);
  num_samples_model = gtk_combo_box_get_model(GTK_COMBO_BOX(data->num_samples_combo));
  gtk_tree_model_get(num_samples_model, &num_samples_iter, 0, &num_samples_value, -1);
  //g_print("%s\n", num_samples_value);

  //Récupération de la valeur du champ nombre périodes par tampon
  gchar *num_per_value;
  num_per_value = gtk_entry_get_text(GTK_ENTRY(gtk_bin_get_child(GTK_BIN(data->num_per_combo))));

  //g_print("%s\n", num_per_value);

  //Partie redémarrage de JACK

  if (data->b->client != NULL){
    jack_client_close(data->b->client);
  }

  //On arrête JACK afin d'appliquer les changements
  system("jack_control stop > /dev/null");

  //On applique les changements en lançant la commande "jackd -d alsa -r 44100 -p 256 -n 2"
  //Réaliser cette commande "jackd -Rd alsa -d hw:Generic_1 -r 44100 -p 256 -n 2"

  //system("jack_control dps hw:0,1");
  char rate[150];
  snprintf(rate, sizeof(rate), "jack_control dps rate %s > /dev/null", sample_frequency_value);
  system(rate);
  char frames[150];
  snprintf(frames, sizeof(frames), "jack_control dps period %s > /dev/null", num_samples_value);
  system(frames);
  char per[150];
  snprintf(per, sizeof(per), "jack_control dps nperiods %s > /dev/null", num_per_value);
  system(per);

  char realtime[150];
  if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(data->checkbox))){
    snprintf(realtime, sizeof(per), "jack_control eps realtime true > /dev/null");
  }else {
    snprintf(realtime, sizeof(per), "jack_control eps realtime false > /dev/null");
  }
  system(realtime);



/*  int nb_modifications = 3;
  CleValeur *cvaleur = malloc(sizeof(CleValeur)*nb_modifications);

  cvaleur[0].cle = "SampleRate";
  cvaleur[0].nouvelle_valeur = sample_frequency_value;
  cvaleur[1].cle = "Frames";
  cvaleur[1].nouvelle_valeur = num_samples_value;
  cvaleur[2].cle = "Periods";
  cvaleur[2].nouvelle_valeur = num_per_value;

  const char *chemin = "/home/ebaaziz/.config/rncbc.org/QjackCtl.conf";

  remplace_valeurs(chemin, cvaleur, nb_modifications);
*/
  //On relance JACK
  system("jack_control start > /dev/null");

  data->b->client = jack_client_open(data->b->name, data->b->options, &data->b->status);
  if (data->b->client == NULL) {
    fprintf(stderr, "Erreur ouverture client JACK\n");
    return;
  }

  jack_control(data->b->client, data->a);


  //sleep(-1);

  if (data->main_window != NULL && gtk_widget_get_visible(GTK_WIDGET(data->main_window))){
    gtk_window_close(GTK_WINDOW(data->main_window));
  }

  main_window(data->app, data);

  //Libérer la mémoire allouée
  /*
  g_free(num_sliders_value);
  g_free(sample_frequency_value);
  g_free(num_samples_value);
  g_free(num_per_value);
*/

  gtk_window_close(GTK_WINDOW(data->settings_window));
  data->settings_window = NULL;
}

/**
 * @brief Function that creates the main window
 * @param app
 * @param user_data
 */
void main_window(GtkApplication *app, gpointer user_data){
  UserData *data = (UserData *)user_data;


  //Creation d'une fenêtre et mise en place d'une box principale à l'intérieur
  data->main_window = set_window(app, "Vibes", 600, 600, 10);
  GtkWidget *main_box = set_box(GTK_ORIENTATION_VERTICAL, 0, 0, 0);
  gtk_container_add(GTK_CONTAINER(data->main_window), main_box);

  //création d'une grille gtk qu'on place dans la main box
  GtkWidget *grid = set_grid(main_box, 5, 5, TRUE);

  //Création et initialisation des conteneurs de sliders, 2 pour un au-dessus et l'autre en dessous
  GtkWidget *slider_container[2];
  slider_container[0] = set_widget(grid, "Fréquences", 0, 0, 3, 5, 10, GTK_ORIENTATION_HORIZONTAL);
  slider_container[1] = set_widget(grid, " ", 0, 5, 3, 5, 10, GTK_ORIENTATION_HORIZONTAL);

  //Création des box conteneurs de sliders et des sliders eux mêmes. Pour l'instant il y'en â 20
  GtkWidget **slider_box = (GtkWidget**)g_malloc(sizeof(GtkWidget*)*data->num_sliders);
  GtkWidget **slider = (GtkWidget**)g_malloc(sizeof(GtkWidget*)*data->num_sliders);
  int j = 0;
  //char l[10] = "00-01kHz";
  char *l;
  for (int i = 0; i < data->num_sliders; i++){
    slider_box[i] = set_box(GTK_ORIENTATION_VERTICAL, 0, 0, 0);
    slider[i] = set_scale(0, 6, 0.1);

    if (i>=round(data->num_sliders/2)){
      j=1;
    }

    l = int_to_string(i, data);

    GtkWidget *label = gtk_label_new(l);

    gtk_box_pack_start(GTK_BOX(slider_container[j]), slider_box[i], TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(slider_box[i]), slider[i], TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(slider_box[i]), label, TRUE, TRUE, 0);
  }
  data->sliders = slider;

  //Bouton Pour accéder aux paramètres

  GtkWidget *header_bar;
  GtkWidget *toggle_button;

  header_bar = gtk_header_bar_new();
  gtk_header_bar_set_title(GTK_HEADER_BAR(header_bar), "Vibes");
  gtk_header_bar_set_show_close_button(GTK_HEADER_BAR(header_bar), TRUE);

  toggle_button = gtk_button_new_with_label("Paramètres");
  g_signal_connect(toggle_button, "clicked", G_CALLBACK(on_settings_button_clicked), data);

  gtk_header_bar_pack_start(GTK_HEADER_BAR(header_bar), toggle_button);

  gtk_window_set_titlebar(GTK_WINDOW(data->main_window), header_bar);

  slider_changed(data);

  //Programmation d'un évènement lorsqu'on quitte la fenêtre
  g_signal_connect(data->main_window, "delete-event", G_CALLBACK(on_delete_event), data);

  gtk_widget_show_all(data->main_window);
}

/**
 * @brief Function that creates the settings window
 * @param app
 * @param user_data
 */
void settings_window(GtkApplication *app, gpointer user_data){

  UserData *data = (UserData *)user_data;

  data->settings_window = set_window(app, "Paramètres", 0, 0, 10);
  GtkWidget *settings_box = set_box(GTK_ORIENTATION_VERTICAL, 0, 0, 0);
  gtk_container_add(GTK_CONTAINER(data->settings_window), settings_box);

  GtkWidget *grid = set_grid(settings_box, 5, 5, FALSE);

  //Création d'un stack pour contenir toutes les sections de la fenêtre
  GtkWidget *stack = gtk_stack_new();
  gtk_stack_set_transition_type(GTK_STACK(stack), GTK_STACK_TRANSITION_TYPE_SLIDE_LEFT_RIGHT);
  gtk_stack_set_transition_duration(GTK_STACK(stack), 300);

  GtkWidget *setup_label = setup_window(data->app, data);
  gtk_stack_add_titled(GTK_STACK(stack), setup_label, "setup", "Setup");

  // Contenu de la section "Themes"
  //GtkWidget *theme_label = theme_window(data->app, data);
  GtkWidget *theme_label = create_carousel(data);
  gtk_stack_add_titled(GTK_STACK(stack), theme_label, "themes", "Thèmes");

  // StackSwitcher (menu à onglet)
  GtkWidget *switcher = gtk_stack_switcher_new();
  gtk_stack_switcher_set_stack(GTK_STACK_SWITCHER(switcher), GTK_STACK(stack));

  // Disposition dans la grille
  gtk_grid_attach(GTK_GRID(grid), switcher, 0, 0, 1, 1);
  gtk_grid_attach(GTK_GRID(grid), stack, 0, 1, 1, 1);

  // au cas ou l'utilisateur fermerai parametres sans cliquer sur ok
  g_signal_connect(data->settings_window, "delete-event", G_CALLBACK(on_settings_delete_event), data);

  gtk_widget_show_all(data->settings_window);
}

/**
 * @brief Function that shows the right image and label in theme widget
 * @param data
 */
void show_image(UserData *data){
  if (data->carousel_data->current_index > 0){
    gtk_image_set_from_file(GTK_IMAGE(data->carousel_data->image[0]), data->carousel_data->image_paths[data->carousel_data->current_index - 1 ]);
    gtk_label_set_text(GTK_LABEL(data->carousel_data->label[0]), data->carousel_data->image_labels[data->carousel_data->current_index - 1]);
  }else{
    gtk_image_set_from_file(GTK_IMAGE(data->carousel_data->image[0]), data->carousel_data->image_paths[data->carousel_data->total - 1]);
    gtk_label_set_text(GTK_LABEL(data->carousel_data->label[0]), data->carousel_data->image_labels[data->carousel_data->total - 1]);
  }

  gtk_image_set_from_file(GTK_IMAGE(data->carousel_data->image[1]), data->carousel_data->image_paths[data->carousel_data->current_index]);
  gtk_label_set_text(GTK_LABEL(data->carousel_data->label[1]), data->carousel_data->image_labels[data->carousel_data->current_index]);

  if (data->carousel_data->current_index < data->carousel_data->total - 1){
    gtk_image_set_from_file(GTK_IMAGE(data->carousel_data->image[2]), data->carousel_data->image_paths[data->carousel_data->current_index + 1]);
    gtk_label_set_text(GTK_LABEL(data->carousel_data->label[2]), data->carousel_data->image_labels[data->carousel_data->current_index + 1]);
  }else{
    gtk_image_set_from_file(GTK_IMAGE(data->carousel_data->image[2]), data->carousel_data->image_paths[0]);
    gtk_label_set_text(GTK_LABEL(data->carousel_data->label[2]), data->carousel_data->image_labels[0]);
  }
}

/**
 * @brief Function that goes next in theme choices
 * @param button
 * @param user_data
 */
void on_next_clicked(GtkButton *button, gpointer user_data){
  UserData *data = (UserData *)user_data;

  if (data->carousel_data->current_index < data->carousel_data->total-1){
    data->carousel_data->current_index++;
  }else{
    data->carousel_data->current_index = 0;
  }
  show_image(data);
}

/**
 * @brief Function that goes previous in theme choices
 * @param button
 * @param user_data
 */
void on_prev_clicked(GtkButton *button, gpointer user_data){
  UserData *data = (UserData *)user_data;

  if (data->carousel_data->current_index > 0){
    data->carousel_data->current_index--;
  }else{
    data->carousel_data->current_index = data->carousel_data->total-1;
  }
  show_image(data);
}

/**
 * @brief Function which applies the right theme depending on its name
 * @param theme_name
 */
void apply_theme(const char *theme_name) {
  GtkSettings *settings = gtk_settings_get_default();
  g_object_set(settings, "gtk-theme-name", theme_name, NULL);
}

/**
 * @brief Function preventing the event of choosing a new theme
 * @param button
 * @param user_data
 */
void on_theme_clicked(GtkButton *button, gpointer user_data){
  UserData *data = (UserData *)user_data;

  apply_theme(data->carousel_data->image_labels[data->carousel_data->current_index]);

}

/**
 * @brief Returns the number of folders in /usr/share/themes
 * @param user_data
 * @return number of folders in /usr/share/themes
 */
int count_directories(UserData *user_data){
  UserData *data = (UserData *)user_data;

  const char *path = "/usr/share/themes";
  DIR *dir = opendir(path);

  if (!dir) {
    perror("Impossible d'ouvrir le dossier /usr/share/themes");
    return 1;
  }

  struct dirent *entry;
  int i = 0;
  while ((entry = readdir(dir)) != NULL) {
    // On ignore "." et ".." et ne garde que les dossiers
    if (entry->d_type == DT_DIR && strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0) {
      i++;
    }
  }

  closedir(dir);
  return i;
}

/**
 * @brief Function that puts every folder name in /usr/share/themes in the right image_label in order to use only system installed themes
 * @param user_data
 * @return 0 if everything is right, 1 else
 */
int system_themes_names(UserData *user_data){
  UserData *data = (UserData *)user_data;

  for (int j=0; j < data->carousel_data->total; j++){
    data->carousel_data->image_labels[j] = (char*)malloc(sizeof(char)*50);
  }

  const char *path = "/usr/share/themes";
  DIR *dir = opendir(path);

  if (!dir) {
    perror("Impossible d'ouvrir le dossier /usr/share/themes");
    return 1;
  }

  struct dirent *entry;
  int i = 0;
  while ((entry = readdir(dir)) != NULL) {
    // On ignore "." et ".." et ne garde que les dossiers
    if (entry->d_type == DT_DIR && strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0) {
      snprintf(data->carousel_data->image_labels[i], 50, "%s", entry->d_name);
      //sprintf(data->carousel_data->image_labels[i], "%s", entry->d_name);
      //g_print("%s\n", data->carousel_data->image_labels[i]);
      i++;
    }
}

closedir(dir);
return 0;
}

/**
 * @brief Returns the box containing all theme window in order to use it elsewhere in the code
 * @param user_data
 * @return GtkWidget* (GTK_BOX)
 */
GtkWidget* create_carousel( UserData *user_data){
  UserData *data = (UserData *)user_data;

  data->carousel_data = malloc(sizeof(CarouselData));

  //declaration des chemins
  data->carousel_data->total = count_directories(data); //Nombre de boutons
  data->carousel_data->current_index = 0;
  data->carousel_data->image_paths = malloc(sizeof(char **) * data->carousel_data->total);

  for (int i = 0; i < data->carousel_data->total; i++){
    data->carousel_data->image_paths[i] = "./src/frontend/images/multicolore.jpeg";
  }

  //declaration des labels sous les boutons
  data->carousel_data->image_labels = malloc(sizeof(char **) * data->carousel_data->total);

/*  data->carousel_data->image_labels[0] = "Par défaut (Yaru)";
  data->carousel_data->image_labels[1] = "Yaru Dark";
  data->carousel_data->image_labels[2] = "Arc";
  data->carousel_data->image_labels[3] = "Arc Dark";
  data->carousel_data->image_labels[4] = "Materia";
  data->carousel_data->image_labels[5] = "Materia Dark";
*/

  system_themes_names(data);

  GtkWidget* box = set_box(GTK_ORIENTATION_HORIZONTAL, 0, 0, 0);
  //gtk_box_pack_start(GTK_BOX(parent_box), box, TRUE, TRUE, 0);

  //Bouton previous
  GtkWidget* prev_button = gtk_button_new_with_label("<");
  g_signal_connect(prev_button, "clicked", G_CALLBACK(on_prev_clicked), data);
  gtk_box_pack_start(GTK_BOX(box), prev_button, FALSE, FALSE, 0);

  data->carousel_data->image = g_malloc(sizeof(GtkWidget **) * 3);
  data->carousel_data->label = g_malloc(sizeof(GtkWidget **) * 3);

  //Le bouton gauche
  GtkWidget* left_button = gtk_button_new();
  GtkWidget* left_box = set_box(GTK_ORIENTATION_VERTICAL, 0, 0, 0);
  data->carousel_data->image[0] = gtk_image_new_from_file(data->carousel_data->image_paths[data->carousel_data->total - 1]);
  data->carousel_data->label[0] = gtk_label_new(data->carousel_data->image_labels[data->carousel_data->total - 1]);

  gtk_box_pack_start(GTK_BOX(left_box), data->carousel_data->image[0], TRUE, TRUE, 0);
  gtk_box_pack_start(GTK_BOX(left_box), data->carousel_data->label[0], FALSE, FALSE, 0);

  gtk_widget_set_size_request(data->carousel_data->image[0], 100, 100);
  gtk_widget_set_size_request(left_box, 150, 200);

  gtk_container_add(GTK_CONTAINER(left_button), left_box);

  g_signal_connect(left_button, "clicked", G_CALLBACK(on_prev_clicked), data);

  gtk_widget_set_halign(left_button, GTK_ALIGN_CENTER);
  gtk_widget_set_valign(left_button, GTK_ALIGN_CENTER);

  gtk_box_pack_start(GTK_BOX(box), left_button, TRUE, FALSE, 0);

//Le bouton central
  GtkWidget* central_button = gtk_button_new();
  GtkWidget* central_box = set_box(GTK_ORIENTATION_VERTICAL, 0, 0, 0);
  data->carousel_data->image[1] = gtk_image_new_from_file(data->carousel_data->image_paths[data->carousel_data->current_index]);
  data->carousel_data->label[1] = gtk_label_new(data->carousel_data->image_labels[data->carousel_data->current_index]);

  gtk_box_pack_start(GTK_BOX(central_box), data->carousel_data->image[1], TRUE, TRUE, 0);
  gtk_box_pack_start(GTK_BOX(central_box), data->carousel_data->label[1], FALSE, FALSE, 0);

  gtk_widget_set_size_request(data->carousel_data->image[1], 100, 100);
  gtk_widget_set_size_request(central_box, 200, 250);

  gtk_container_add(GTK_CONTAINER(central_button), central_box);

  g_signal_connect(central_button, "clicked", G_CALLBACK(on_theme_clicked), data);

  gtk_widget_set_halign(central_button, GTK_ALIGN_CENTER);
  gtk_widget_set_valign(central_button, GTK_ALIGN_CENTER);

  gtk_box_pack_start(GTK_BOX(box), central_button, TRUE, FALSE, 0);

  //Le bouton de droite
  GtkWidget* right_button = gtk_button_new();
  GtkWidget* right_box = set_box(GTK_ORIENTATION_VERTICAL, 0, 0, 0);
  data->carousel_data->image[2] = gtk_image_new_from_file(data->carousel_data->image_paths[data->carousel_data->current_index + 1]);
  data->carousel_data->label[2] = gtk_label_new(data->carousel_data->image_labels[data->carousel_data->current_index + 1]);

  gtk_box_pack_start(GTK_BOX(right_box), data->carousel_data->image[2], TRUE, TRUE, 0);
  gtk_box_pack_start(GTK_BOX(right_box), data->carousel_data->label[2], FALSE, FALSE, 0);

  gtk_widget_set_size_request(data->carousel_data->image[2], 100, 100);
  gtk_widget_set_size_request(right_box, 150, 200);

  gtk_container_add(GTK_CONTAINER(right_button), right_box);

  g_signal_connect(right_button, "clicked", G_CALLBACK(on_next_clicked), data);

  gtk_widget_set_halign(right_button, GTK_ALIGN_CENTER);
  gtk_widget_set_valign(right_button, GTK_ALIGN_CENTER);

  gtk_box_pack_start(GTK_BOX(box), right_button, TRUE, FALSE, 0);


//le bouton next
  GtkWidget* next_button = gtk_button_new_with_label(">");
  g_signal_connect(next_button, "clicked", G_CALLBACK(on_next_clicked), data);
  gtk_box_pack_end(GTK_BOX(box), next_button, FALSE, FALSE, 0);

  return box;

}

/**
 * @brief Returns the setup box in order to use it elsewhere in the code
 * @param app
 * @param user_data
 * @return GtkWidget* (GTK_BOX)
 */
GtkWidget* setup_window(GtkApplication *app, gpointer user_data){
  UserData *data = (UserData *)user_data;

  //data->settings_window = set_window(app, "Paramètres", 0, 0, 10);
  GtkWidget *setup_box = set_box(GTK_ORIENTATION_VERTICAL, 0, 0, 0);
  //gtk_container_add(GTK_CONTAINER(data->settings_window), setup_box);

  GtkWidget *grid = set_grid(setup_box, 5, 5, FALSE);

  //Création de la case realtime
  data->checkbox = gtk_check_button_new_with_label("Mode real-time");
  gtk_grid_attach(GTK_GRID(grid), data->checkbox, 1, 0, 3, 1);

  //Entree pour le nombre de Sliders
  //Label pour afficher "Veuillez définir le nombre de sliders : "
  GtkWidget *num_sliders_label = gtk_label_new("Veuillez définir le nombre de sliders : ");
  gtk_grid_attach(GTK_GRID(grid), num_sliders_label, 0, 1, 1, 1);
  //Pour afficher la valeur par defaut
  GtkWidget *default_num_sliders_label = gtk_label_new("Par défaut 10 sliders ");
  gtk_grid_attach(GTK_GRID(grid), default_num_sliders_label, 2, 1, 1, 1);
  // 1. Crée un GtkComboBox avec une entrée éditable
  GtkListStore *num_sliders_value = gtk_list_store_new(1, G_TYPE_STRING);
  data->num_sliders_combo = gtk_combo_box_new_with_model(GTK_TREE_MODEL(num_sliders_value));
  // Création du cell renderer pour afficher le texte
  GtkCellRenderer *num_sliders_renderer = gtk_cell_renderer_text_new();

  // Association du renderer au combo box
  gtk_cell_layout_pack_start(GTK_CELL_LAYOUT(data->num_sliders_combo), num_sliders_renderer, TRUE);
  gtk_cell_layout_add_attribute(GTK_CELL_LAYOUT(data->num_sliders_combo), num_sliders_renderer, "text", 0);

  //gtk_combo_box_set_entry_text_column(GTK_COMBO_BOX(num_sliders_combo), 0);
  //gtk_combo_box_set_active(GTK_COMBO_BOX(combo), 0); // Optionnel : sélectionne le 1er élément

  // 2. Crée le modèle (source de données)
  GtkTreeIter num_sliders_iter;

  gtk_list_store_append(num_sliders_value, &num_sliders_iter);
  gtk_list_store_set(num_sliders_value, &num_sliders_iter, 0, "3", -1);
  gtk_list_store_append(num_sliders_value, &num_sliders_iter);
  gtk_list_store_set(num_sliders_value, &num_sliders_iter, 0, "5", -1);
  gtk_list_store_append(num_sliders_value, &num_sliders_iter);
  gtk_list_store_set(num_sliders_value, &num_sliders_iter, 0, "10", -1);
  gtk_list_store_append(num_sliders_value, &num_sliders_iter);
  gtk_list_store_set(num_sliders_value, &num_sliders_iter, 0, "15", -1);
  gtk_list_store_append(num_sliders_value, &num_sliders_iter);
  gtk_list_store_set(num_sliders_value, &num_sliders_iter, 0, "31", -1);

  //définir l'élément actif par défaut
  gtk_combo_box_set_active(GTK_COMBO_BOX(data->num_sliders_combo), 2);

  gtk_grid_attach(GTK_GRID(grid), data->num_sliders_combo, 1, 1, 1, 1);


  //Entree pour la frequence d'echantillonage
  //Label pour afficher "Veuillez définir la frequend'echantillonage (en hz) : "
  GtkWidget *sample_frequency_label = gtk_label_new("Veuillez définir la fréquence d'échantillonage (en Hz) : ");
  gtk_grid_attach(GTK_GRID(grid), sample_frequency_label, 0, 2, 1, 1);
  //Pour afficher la valeur par defaut
  GtkWidget *default_sample_frequency_label = gtk_label_new("Par défaut 44100 Hz ");
  gtk_grid_attach(GTK_GRID(grid), default_sample_frequency_label, 2, 2, 1, 1);
  // 1. Crée un GtkComboBox avec une entrée éditable
  GtkListStore *sample_frequency_store = gtk_list_store_new(1, G_TYPE_STRING);
  data->sample_frequency_combo = gtk_combo_box_new_with_model(GTK_TREE_MODEL(sample_frequency_store));
  //gtk_combo_box_set_entry_text_column(GTK_COMBO_BOX(sample_frequency_combo), 0);
  //gtk_combo_box_set_active(GTK_COMBO_BOX(combo), 0); // Optionnel : sélectionne le 1er élément

  // Création du cell renderer pour afficher le texte
  GtkCellRenderer *sample_frequency_renderer = gtk_cell_renderer_text_new();

  // Association du renderer au combo box
  gtk_cell_layout_pack_start(GTK_CELL_LAYOUT(data->sample_frequency_combo), sample_frequency_renderer, TRUE);
  gtk_cell_layout_add_attribute(GTK_CELL_LAYOUT(data->sample_frequency_combo), sample_frequency_renderer, "text", 0);

  // 2. Crée le modèle (source de données)
  GtkTreeIter sample_frequency_iter;

  gtk_list_store_append(sample_frequency_store, &sample_frequency_iter);
  gtk_list_store_set(sample_frequency_store, &sample_frequency_iter, 0, "22050", -1);
  gtk_list_store_append(sample_frequency_store, &sample_frequency_iter);
  gtk_list_store_set(sample_frequency_store, &sample_frequency_iter, 0, "44100", -1);
  gtk_list_store_append(sample_frequency_store, &sample_frequency_iter);
  gtk_list_store_set(sample_frequency_store, &sample_frequency_iter, 0, "48000", -1);
  gtk_list_store_append(sample_frequency_store, &sample_frequency_iter);
  gtk_list_store_set(sample_frequency_store, &sample_frequency_iter, 0, "88000", -1);
  gtk_list_store_append(sample_frequency_store, &sample_frequency_iter);
  gtk_list_store_set(sample_frequency_store, &sample_frequency_iter, 0, "96000", -1);
  gtk_list_store_append(sample_frequency_store, &sample_frequency_iter);
  gtk_list_store_set(sample_frequency_store, &sample_frequency_iter, 0, "192000", -1);

  //définir l'élément actif par défaut
  gtk_combo_box_set_active(GTK_COMBO_BOX(data->sample_frequency_combo), 1);

  gtk_grid_attach(GTK_GRID(grid), data->sample_frequency_combo, 1, 2, 1, 1);


  //Entree pour le nombre d'echantillons par periode
  //Label pour afficher "Veuillez définir le nombre d'echantillons par periode : "
  GtkWidget *num_samples_label = gtk_label_new("Veuillez définir le nombre d'échantillons par periode : ");
  gtk_grid_attach(GTK_GRID(grid), num_samples_label, 0, 3, 1, 1);
  //Pour afficher la valeur par defaut
  GtkWidget *default_num_samples_label = gtk_label_new("Par défaut 16 échantillons/Période ");
  gtk_grid_attach(GTK_GRID(grid), default_num_samples_label, 2, 3, 1, 1);

  // 1. Crée un GtkComboBox avec une entrée éditable
  GtkListStore *num_samples_store = gtk_list_store_new(1, G_TYPE_STRING);
  data->num_samples_combo = gtk_combo_box_new_with_model(GTK_TREE_MODEL(num_samples_store));
  //gtk_combo_box_set_entry_text_column(GTK_COMBO_BOX(num_samples_combo), 0);
  //gtk_combo_box_set_active(GTK_COMBO_BOX(combo), 0); // Optionnel : sélectionne le 1er élément

  // Création du cell renderer pour afficher le texte
  GtkCellRenderer *num_samples_renderer = gtk_cell_renderer_text_new();

  // Association du renderer au combo box
  gtk_cell_layout_pack_start(GTK_CELL_LAYOUT(data->num_samples_combo), num_samples_renderer, TRUE);
  gtk_cell_layout_add_attribute(GTK_CELL_LAYOUT(data->num_samples_combo), num_samples_renderer, "text", 0);

  // 2. Crée le modèle (source de données)
  GtkTreeIter num_samples_iter;

  gtk_list_store_append(num_samples_store, &num_samples_iter);
  gtk_list_store_set(num_samples_store, &num_samples_iter, 0, "16", -1);
  gtk_list_store_append(num_samples_store, &num_samples_iter);
  gtk_list_store_set(num_samples_store, &num_samples_iter, 0, "32", -1);
  gtk_list_store_append(num_samples_store, &num_samples_iter);
  gtk_list_store_set(num_samples_store, &num_samples_iter, 0, "64", -1);
  gtk_list_store_append(num_samples_store, &num_samples_iter);
  gtk_list_store_set(num_samples_store, &num_samples_iter, 0, "128", -1);
  gtk_list_store_append(num_samples_store, &num_samples_iter);
  gtk_list_store_set(num_samples_store, &num_samples_iter, 0, "256", -1);
  gtk_list_store_append(num_samples_store, &num_samples_iter);
  gtk_list_store_set(num_samples_store, &num_samples_iter, 0, "512", -1);
  gtk_list_store_append(num_samples_store, &num_samples_iter);
  gtk_list_store_set(num_samples_store, &num_samples_iter, 0, "1024", -1);
  gtk_list_store_append(num_samples_store, &num_samples_iter);
  gtk_list_store_set(num_samples_store, &num_samples_iter, 0, "2048", -1);
  gtk_list_store_append(num_samples_store, &num_samples_iter);
  gtk_list_store_set(num_samples_store, &num_samples_iter, 0, "4096", -1);

  //définir l'élément actif par défaut
  gtk_combo_box_set_active(GTK_COMBO_BOX(data->num_samples_combo), 3);

  gtk_grid_attach(GTK_GRID(grid), data->num_samples_combo, 1, 3, 1, 1);


  //Entree pour le nombre de periodes par tampon
  //Label pour afficher "Veuillez définir le nombre de periodes par tampon : "
  GtkWidget *num_per_label = gtk_label_new("Veuillez définir le nombre de périodes par tampon : ");
  gtk_grid_attach(GTK_GRID(grid), num_per_label, 0, 4, 1, 1);
  //Pour afficher la valeur par defaut
  GtkWidget *default_per_label = gtk_label_new("Par défaut 2 périodes/Tampon ");
  gtk_grid_attach(GTK_GRID(grid), default_per_label, 2, 4, 1, 1);
  // 1. Crée un GtkComboBox avec une entrée éditable
  GtkListStore *num_per_store = gtk_list_store_new(1, G_TYPE_STRING);
  data->num_per_combo = gtk_combo_box_new_with_model_and_entry(GTK_TREE_MODEL(num_per_store));
  gtk_combo_box_set_entry_text_column(GTK_COMBO_BOX(data->num_per_combo), 0);

  // 2. Crée le modèle (source de données)
  GtkTreeIter num_per_iter;

  gtk_list_store_append(num_per_store, &num_per_iter);
  gtk_list_store_set(num_per_store, &num_per_iter, 0, "2", -1);

  gtk_combo_box_set_active(GTK_COMBO_BOX(data->num_per_combo), 0); //sélectionne le 1er élément


  gtk_grid_attach(GTK_GRID(grid), data->num_per_combo, 1, 4, 1, 1);

  //Creation du boutton OK
  GtkWidget *ok_button_box = set_box(GTK_ORIENTATION_VERTICAL, 0, 0, 0);
  GtkWidget *ok_button = add_button("OK", ok_button_box);

  gtk_grid_attach(GTK_GRID(grid), ok_button_box, 3, 5, 1, 1);

  g_signal_connect(ok_button, "clicked", G_CALLBACK(on_OK_parameters), data);

  //gtk_widget_show_all(data->settings_window);

  return setup_box;

}

/**
 * @brief Creates the gtk_application and starts it
 * @param argc
 * @param argv
 * @param a
 * @param b
 */
void gtk_activation(int argc, char** argv, process_callback_args* a, jack_control_args* b){
  UserData *data = (UserData *)malloc(sizeof(UserData));
  //data->a = a;
  data->a = (process_callback_args*)fftw_malloc(sizeof(process_callback_args));

  data->b = (jack_control_args*)fftw_malloc(sizeof(jack_control_args));

  data->b->name = "Vibes";
  data->b->options = JackNullOption;

  b = data->b;

  data->app = gtk_application_new ("org.gtk.example", G_APPLICATION_DEFAULT_FLAGS);


  g_signal_connect (data->app, "activate", G_CALLBACK (activate), data);

  g_application_run (G_APPLICATION (data->app), argc, argv);

  if (data->b->client != NULL) {
    jack_client_close(data->b->client);
  }
  system("jack_control stop > /dev/null");
  g_object_unref (data->app);
}

/**
 * @brief activating function
 * @param app
 * @param user_data
 */
void activate(GtkApplication *app, gpointer user_data) {
  UserData *data = (UserData *)user_data;
  settings_window(app, data);
  //main_window(app, data);
}
