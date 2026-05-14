 #include <gtk/gtk.h>
#include <stdlib.h>
#include <string.h>

#define MAX_USERS 100
#define MAX_ROOMS 10
#define MAX_NAME 50

// -------- Structures --------
typedef struct Reservation {
    char roomName[MAX_NAME];
    char reserverName[MAX_NAME];
    struct Reservation* next;
} Reservation;

typedef struct {
    char name[MAX_NAME];
} Room;

typedef struct StackNode {
    Reservation data;
    struct StackNode* next;
} StackNode;

typedef struct QueueNode {
    Reservation data;
    struct QueueNode* next;
} QueueNode;

Room rooms[MAX_ROOMS] = { {"Salle A"}, {"Salle B"}, {"Salle C"}, {"Salle D"}, {"Salle E"} };
int roomCount = 5;
Reservation* reservationList = NULL;
StackNode* reservationHistory = NULL;
QueueNode* waitingListFront = NULL;
QueueNode* waitingListRear = NULL;

GtkWidget *entry_name, *combo_rooms, *textview_output;

void append_to_output(const char* msg) {
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(textview_output));
    GtkTextIter end;
    gtk_text_buffer_get_end_iter(buffer, &end);
    gtk_text_buffer_insert(buffer, &end, msg, -1);
}

void ajouterReservationGtk(const char* nomSalle, const char* nomUser) {
    Reservation* r = malloc(sizeof(Reservation));
    strcpy(r->roomName, nomSalle);
    strcpy(r->reserverName, nomUser);
    r->next = reservationList;
    reservationList = r;

    StackNode* s = malloc(sizeof(StackNode));
    s->data = *r;
    s->next = reservationHistory;
    reservationHistory = s;

    char buffer[256];
    snprintf(buffer, sizeof(buffer), "✅ Réservation ajoutée pour %s dans %s\n", nomUser, nomSalle);
    append_to_output(buffer);
}

void afficherReservationsGtk() {
    Reservation* tmp = reservationList;
    append_to_output("--- Réservations actuelles ---\n");
    while (tmp != NULL) {
        char line[128];
        snprintf(line, sizeof(line), "- %s a réservé %s\n", tmp->reserverName, tmp->roomName);
        append_to_output(line);
        tmp = tmp->next;
    }
}

void annulerDerniereReservationGtk() {
    if (!reservationHistory) {
        append_to_output("❌ Aucun historique à annuler.\n");
        return;
    }

    Reservation r = reservationHistory->data;
    reservationHistory = reservationHistory->next;

    Reservation** current = &reservationList;
    while (*current != NULL) {
        if (strcmp((*current)->reserverName, r.reserverName) == 0 && strcmp((*current)->roomName, r.roomName) == 0) {
            Reservation* toDelete = *current;
            *current = (*current)->next;
            free(toDelete);
            append_to_output("✅ Dernière réservation annulée.\n");
            return;
        }
        current = &(*current)->next;
    }
}

void ajouterAFileAttenteGtk(const char* nomSalle, const char* nomUser) {
    QueueNode* q = malloc(sizeof(QueueNode));
    strcpy(q->data.roomName, nomSalle);
    strcpy(q->data.reserverName, nomUser);
    q->next = NULL;

    if (!waitingListRear) {
        waitingListFront = waitingListRear = q;
    } else {
        waitingListRear->next = q;
        waitingListRear = q;
    }

    char buffer[256];
    snprintf(buffer, sizeof(buffer), "📥 %s ajouté à la file d'attente pour %s\n", nomUser, nomSalle);
    append_to_output(buffer);
}

void afficherFileAttenteGtk() {
    QueueNode* q = waitingListFront;
    append_to_output("--- File d'attente ---\n");
    while (q) {
        char buffer[128];
        snprintf(buffer, sizeof(buffer), "- %s attend pour %s\n", q->data.reserverName, q->data.roomName);
        append_to_output(buffer);
        q = q->next;
    }
}

void on_reserve_clicked(GtkButton *button, gpointer user_data) {
    const gchar *user_name = gtk_entry_get_text(GTK_ENTRY(entry_name));
    gchar *selected_room = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(combo_rooms));
    if (strlen(user_name) == 0 || selected_room == NULL) {
        GtkWidget *dialog = gtk_message_dialog_new(NULL, GTK_DIALOG_MODAL, GTK_MESSAGE_WARNING, GTK_BUTTONS_OK,
                                                   "Veuillez remplir tous les champs.");
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        return;
    }
    ajouterReservationGtk(selected_room, user_name);
    g_free(selected_room);
}

void on_cancel_clicked(GtkButton *button, gpointer user_data) {
    annulerDerniereReservationGtk();
}

void on_view_clicked(GtkButton *button, gpointer user_data) {
    afficherReservationsGtk();
}

void on_queue_clicked(GtkButton *button, gpointer user_data) {
    const gchar *user_name = gtk_entry_get_text(GTK_ENTRY(entry_name));
    gchar *selected_room = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(combo_rooms));
    if (strlen(user_name) == 0 || selected_room == NULL) {
        GtkWidget *dialog = gtk_message_dialog_new(NULL, GTK_DIALOG_MODAL, GTK_MESSAGE_WARNING, GTK_BUTTONS_OK,
                                                   "Veuillez remplir tous les champs.");
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        return;
    }
    ajouterAFileAttenteGtk(selected_room, user_name);
    g_free(selected_room);
}

void on_show_queue_clicked(GtkButton *button, gpointer user_data) {
    afficherFileAttenteGtk();
}

int main(int argc, char *argv[]) {
    gtk_init(&argc, &argv);

    GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), "Réservation de Salle");
    gtk_window_set_default_size(GTK_WINDOW(window), 500, 400);
    g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 10);

    entry_name = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry_name), "Votre nom");
    gtk_box_pack_start(GTK_BOX(vbox), entry_name, FALSE, FALSE, 0);

    combo_rooms = gtk_combo_box_text_new();
    for (int i = 0; i < roomCount; i++) {
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo_rooms), rooms[i].name);
    }
    gtk_combo_box_set_active(GTK_COMBO_BOX(combo_rooms), 0);
    gtk_box_pack_start(GTK_BOX(vbox), combo_rooms, FALSE, FALSE, 0);

    GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);

    GtkWidget *btn_reserve = gtk_button_new_with_label("Réserver");
    g_signal_connect(btn_reserve, "clicked", G_CALLBACK(on_reserve_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(hbox), btn_reserve, TRUE, TRUE, 0);

    GtkWidget *btn_cancel = gtk_button_new_with_label("Annuler");
    g_signal_connect(btn_cancel, "clicked", G_CALLBACK(on_cancel_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(hbox), btn_cancel, TRUE, TRUE, 0);

    GtkWidget *btn_view = gtk_button_new_with_label("Voir Réservations");
    g_signal_connect(btn_view, "clicked", G_CALLBACK(on_view_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(hbox), btn_view, TRUE, TRUE, 0);

    GtkWidget *btn_queue = gtk_button_new_with_label("Ajouter à la File");
    g_signal_connect(btn_queue, "clicked", G_CALLBACK(on_queue_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(hbox), btn_queue, TRUE, TRUE, 0);

    GtkWidget *btn_show_queue = gtk_button_new_with_label("Voir la File");
    g_signal_connect(btn_show_queue, "clicked", G_CALLBACK(on_show_queue_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(hbox), btn_show_queue, TRUE, TRUE, 0);

    gtk_box_pack_start(GTK_BOX(vbox), hbox, FALSE, FALSE, 0);

    textview_output = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(textview_output), FALSE);
    gtk_box_pack_start(GTK_BOX(vbox), textview_output, TRUE, TRUE, 0);

    gtk_container_add(GTK_CONTAINER(window), vbox);
    gtk_widget_show_all(window);
    gtk_main();
    return 0;
}
