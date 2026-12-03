#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <conio.h>
#include <windows.h>

typedef struct {
    float seuil_min, seuil_max;
    int intervalle, mode, nb_consec, fenetre;
    char port[16];
} Config;

typedef struct Mesure {
    float temp;
    time_t horodatage;
    int niveau;
    int actif;
    struct Mesure *prec;
    struct Mesure *suiv;
} Mesure;

typedef struct {
    Mesure *tete;
    Mesure *queue;
    int taille;
    int capacite;
    double somme;
} Liste;

FILE *esp = NULL;

void sauver_config(const Config *c) {
    FILE *f = fopen("config.txt", "w");
    if (!f) return;
    fprintf(f, "seuil_min=%.1f\nseuil_max=%.1f\nintervalle=%d\n"
               "mode=%d\nport=%s\nnb_consec=%d\nfenetre=%d\n",
            c->seuil_min, c->seuil_max, c->intervalle,
            c->mode, c->port, c->nb_consec, c->fenetre);
    fclose(f);
}

void charger_config(Config *c) {
    char cle[32], val[32];
    FILE *f;
    c->seuil_min = 18; c->seuil_max = 28; c->intervalle = 2;
    c->mode = 0; c->nb_consec = 3; c->fenetre = 5;
    strcpy(c->port, "COM3");
    f = fopen("config.txt", "r");
    if (!f) { sauver_config(c); return; }
    while (fscanf(f, " %31[^=]=%31s", cle, val) == 2) {
        if (!strcmp(cle, "seuil_min")) c->seuil_min = atof(val);
        else if (!strcmp(cle, "seuil_max")) c->seuil_max = atof(val);
        else if (!strcmp(cle, "intervalle")) c->intervalle = atoi(val);
        else if (!strcmp(cle, "mode")) c->mode = atoi(val);
        else if (!strcmp(cle, "nb_consec")) c->nb_consec = atoi(val);
        else if (!strcmp(cle, "fenetre")) c->fenetre = atoi(val);
        else if (!strcmp(cle, "port")) {
            strncpy(c->port, val, sizeof c->port - 1);
            c->port[sizeof c->port - 1] = '\0';
        }
    }
    fclose(f);
    if (c->fenetre < 1) c->fenetre = 5;
    if (c->fenetre > 500) c->fenetre = 500;
}

void liste_init(Liste *l, int capacite) {
    l->tete = NULL;
    l->queue = NULL;
    l->taille = 0;
    l->capacite = capacite;
    l->somme = 0;
}

void supprimer_tete(Liste *l) {
    Mesure *m = l->tete;
    if (!m) return;
    l->tete = m->suiv;
    if (l->tete) l->tete->prec = NULL;
    else l->queue = NULL;
    l->taille--;
    l->somme -= m->temp;
    free(m);
}

int ajouter_queue(Liste *l, float t, time_t h, int niv, int actif) {
    Mesure *m = malloc(sizeof *m);
    if (!m) return 0;
    m->temp = t;
    m->horodatage = h;
    m->niveau = niv;
    m->actif = actif;
    m->suiv = NULL;
    m->prec = l->queue;
    if (l->queue) l->queue->suiv = m;
    else l->tete = m;
    l->queue = m;
    l->taille++;
    l->somme += t;
    if (l->capacite > 0 && l->taille > l->capacite) supprimer_tete(l);
    return 1;
}

void liberer(Liste *l) {
    while (l->tete) supprimer_tete(l);
}

double moyenne(const Liste *l) {
    if (l->taille == 0) return 0;
    return l->somme / l->taille;
}

int tendance(const Liste *l) {
    float d;
    if (l->taille < 2) return 0;
    d = l->queue->temp - l->tete->temp;
    if (d > 0.5) return 1;
    if (d < -0.5) return -1;
    return 0;
}

const char *texte_tendance(int t) {
    if (t > 0) return "hausse";
    if (t < 0) return "baisse";
    return "stable";
}

void ligne_mesure(const Mesure *m) {
    char h[16];
    strftime(h, sizeof h, "%H:%M:%S", localtime(&m->horodatage));
    printf("  %s | %.1f C | niveau %d | %s\n",
           h, m->temp, m->niveau, m->actif ? "ALERTE" : "OK");
}

void afficher_historique(const Liste *l) {
    const Mesure *m;
    if (l->taille == 0) {
        printf("Historique vide.\n");
        return;
    }
    printf("--- Historique (%d mesures, du plus ancien au plus recent) ---\n", l->taille);
    for (m = l->tete; m; m = m->suiv) ligne_mesure(m);
    printf("--- Du plus recent au plus ancien ---\n");
    for (m = l->queue; m; m = m->prec) ligne_mesure(m);
    printf("Moyenne glissante : %.1f C | tendance : %s\n",
           moyenne(l), texte_tendance(tendance(l)));
}

int ouvrir_capteur(const Config *c) {
    char cmd[80], chemin[40];
    if (c->mode == 0) { srand(time(NULL)); return 1; }
    sprintf(cmd, "mode %s BAUD=115200 PARITY=n DATA=8 >nul", c->port);
    system(cmd);
    sprintf(chemin, "\\\\.\\%s", c->port);
    esp = fopen(chemin, "r");
    return esp != NULL;
}

int lire_capteur(const Config *c, float *t) {
    char ligne[32];
    static float v = 24.0;
    if (c->mode == 0) {
        v += (rand() % 31 - 15) / 10.0;
        if (v < 10) v = 10;
        if (v > 45) v = 45;
        *t = v;
        return 1;
    }
    if (!fgets(ligne, sizeof ligne, esp)) return 0;
    return sscanf(ligne, "%f", t) == 1;
}

int calculer_niveau(const Config *c, float t) {
    float ecart = 0;
    if (t > c->seuil_max) ecart = t - c->seuil_max;
    else if (t < c->seuil_min) ecart = c->seuil_min - t;
    if (ecart == 0) return 0;
    if (ecart <= 2) return 1;
    if (ecart <= 5) return 2;
    return 3;
}

void journaliser(float t, int niv, int actif) {
    FILE *f = fopen("journal.txt", "a");
    time_t now = time(NULL);
    char h[32];
    strftime(h, sizeof h, "%Y-%m-%d %H:%M:%S", localtime(&now));
    if (f) {
        fprintf(f, "%s | %.1f C | niveau %d | %s\n",
                h, t, niv, actif ? "ALERTE" : "OK");
        fclose(f);
    }
}

void rapport(int n, float somme, float tmin, float tmax,
             int al[4], int invalides, double duree,
             const Liste *fen, const Liste *evt) {
    FILE *f;
    time_t now = time(NULL);
    char d[16], h[32];
    const Mesure *m;
    int k;
    if (n == 0) return;
    f = fopen("rapport_journalier.txt", "w");
    if (!f) return;
    strftime(d, sizeof d, "%Y-%m-%d", localtime(&now));
    fprintf(f, "=== Rapport du %s ===\n", d);
    fprintf(f, "Mesures valides : %d (invalides ignorees : %d)\n", n, invalides);
    fprintf(f, "Temperature moy. : %.1f C\n", somme / n);
    fprintf(f, "Temperature min. : %.1f C\n", tmin);
    fprintf(f, "Temperature max. : %.1f C\n", tmax);
    fprintf(f, "Alertes niveau 1 : %d\n", al[1]);
    fprintf(f, "Alertes niveau 2 : %d\n", al[2]);
    fprintf(f, "Alertes niveau 3 : %d\n", al[3]);
    fprintf(f, "Duree en alerte : %.0f s\n", duree);
    fprintf(f, "Moyenne glissante (%d dernieres mesures) : %.1f C\n",
            fen->taille, moyenne(fen));
    fprintf(f, "Tendance recente : %s\n", texte_tendance(tendance(fen)));
    fprintf(f, "Evenements d'alerte enregistres : %d\n", evt->taille);
    if (evt->taille > 0) {
        strftime(h, sizeof h, "%Y-%m-%d %H:%M:%S", localtime(&evt->tete->horodatage));
        fprintf(f, "Premier evenement : %s | %.1f C | niveau %d\n",
                h, evt->tete->temp, evt->tete->niveau);
        fprintf(f, "Derniers evenements (du plus recent au plus ancien, 5 maximum) :\n");
        for (m = evt->queue, k = 0; m && k < 5; m = m->prec, k++) {
            strftime(h, sizeof h, "%Y-%m-%d %H:%M:%S", localtime(&m->horodatage));
            fprintf(f, "  %s | %.1f C | niveau %d\n", h, m->temp, m->niveau);
        }
    }
    fclose(f);
}

int main(void) {
    Config c;
    Liste fen, evt;
    int consec = 0, n = 0, invalides = 0, touche, al[4] = {0, 0, 0, 0};
    float t, somme = 0, tmin = 100, tmax = -100;
    double duree = 0;
    time_t prec = time(NULL), now;

    charger_config(&c);
    if (!ouvrir_capteur(&c)) {
        printf("Capteur introuvable sur %s\n", c.port);
        return 1;
    }
    liste_init(&fen, c.fenetre);
    liste_init(&evt, 0);
    printf("Controleur demarre (min=%.1f max=%.1f). Touche 'q' pour quitter, 'h' pour l'historique.\n",
           c.seuil_min, c.seuil_max);

    while (1) {
        if (_kbhit()) {
            touche = _getch();
            if (touche == 'q') break;
            if (touche == 'h') afficher_historique(&fen);
        }

        if (!lire_capteur(&c, &t) || t < 0 || t > 50) {
            invalides++;
            Sleep(200);
            continue;
        }
        now = time(NULL);
        int niv = calculer_niveau(&c, t);
        consec = (niv > 0) ? consec + 1 : 0;
        int actif = (niv == 3) || (niv > 0 && consec >= c.nb_consec);

        n++; somme += t;
        if (t < tmin) tmin = t;
        if (t > tmax) tmax = t;

        if (!ajouter_queue(&fen, t, now, niv, actif) ||
            (actif && !ajouter_queue(&evt, t, now, niv, actif))) {
            printf("Memoire insuffisante.\n");
            break;
        }

        if (actif) {
            al[niv]++;
            duree += difftime(now, prec);
            printf("[%.1f C] ALERTE niveau %d ! | moy. %.1f C\n",
                   t, niv, moyenne(&fen));
        } else if (niv > 0) {
            printf("[%.1f C] depassement %d/%d (a confirmer) | moy. %.1f C\n",
                   t, consec, c.nb_consec, moyenne(&fen));
        } else {
            printf("[%.1f C] OK | moy. %.1f C\n", t, moyenne(&fen));
        }
        journaliser(t, niv, actif);
        prec = now;
        if (c.mode == 0) Sleep(c.intervalle * 1000);
    }
    rapport(n, somme, tmin, tmax, al, invalides, duree, &fen, &evt);
    liberer(&fen);
    liberer(&evt);
    printf("Rapport genere.\n");
    return 0;
}

