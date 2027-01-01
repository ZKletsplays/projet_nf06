#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct {
  char nom[50];
  char categorie[50];
  float prix;
  int stock;
} Produit;

typedef struct {
  Produit *produit;
  int quantite;
} ArticlePanier;

typedef struct Commande {
  int id;
  char adresse[100];
  float total;
  int priorite;
  struct Commande *next;
} Commande;

typedef struct {
  Commande *head;
  Commande *tail;
} FileAttenteCommande;

typedef struct HistoriqueLivraison {
  int id;
  char adresse[100];
  float total;
  int priorite;
  char horodatage[20];
  struct HistoriqueLivraison *next;
} HistoriqueLivraison;

typedef struct {
  int nb_livraisons;
  float chiffre_affaires;
  int consecutive_p1;
} StatsAdmin;

int getProductAmount(const char *filename);
Produit *readFile(const char *filename, int *productamount);
void sauvegarderStocks(const char *filename, const Produit *prodlist,
                       int prodamount);
int recupererProchainIdCommande(const char *counter_file);
void sauvegarderProchainIdCommande(const char *counter_file, int next_id);

void ajouterHistoriqueLivraison(HistoriqueLivraison **head,
                                const Commande *cmd);
void sauvegarderHistoriqueLivraison(const HistoriqueLivraison *head);
void libererHistoriqueLivraison(HistoriqueLivraison *head);

void interfaceClient(Produit *prodlist, int prodamount, int max_categories,
                     int max_items, FileAttenteCommande *q_prio1,
                     FileAttenteCommande *q_prio2, int *next_order_id);
void interfaceAdmin(FileAttenteCommande *q_prio1, FileAttenteCommande *q_prio2,
                    StatsAdmin *stats, HistoriqueLivraison **historique);
void afficherStatistiques(const StatsAdmin *stats,
                          const FileAttenteCommande *q_prio1,
                          const FileAttenteCommande *q_prio2);
void traiterLivraison(FileAttenteCommande *q_prio1,
                      FileAttenteCommande *q_prio2, StatsAdmin *stats,
                      HistoriqueLivraison **historique);
void afficherProchaineLivraison(const FileAttenteCommande *q_prio1,
                                const FileAttenteCommande *q_prio2,
                                int consecutive_p1);

void enqueue(FileAttenteCommande *queue, int id, const char *adresse,
             float total, int priorite);
Commande *dequeue(FileAttenteCommande *queue);

void flush_stdin_line(void);
int lireLigne(char *buf, size_t size, int *eof_reached);
int lireEntierStrict(const char *prompt, int *out_val, int *eof_reached);
void trimFinLigne(char *s);
int estLigneVide(const char *s);

static int estEspace(char c) {
  return c == ' ' || c == '\t' || c == '\n' || c == '\r' ||
         c == '\v' || c == '\f';
}

int main(void) {
  const char *filename = "items.csv";
  const char *counter_file = "order_id.txt";
  int prodamount = 0;
  Produit *prodlist = readFile(filename, &prodamount);

  FileAttenteCommande commandes_prio1 = {NULL, NULL};
  FileAttenteCommande commandes_prio2 = {NULL, NULL};
  HistoriqueLivraison *historique_livraisons = NULL;
  StatsAdmin stats = {0, 0.0f, 0};
  int next_order_id = recupererProchainIdCommande(counter_file);

  int selection = 0;
  int quit = 0;
  int eof_reached = 0;
  const int max_categories = 50;
  const int max_items = 50;

  while (!quit && !eof_reached) {
    printf("\nBienvenue sur l'interface de gestion de e-commerce!\n"
           " 1. Mode client\n"
           " 2. Mode administrateur\n"
           " 3. Quitter.\n\n");

    if (!lireEntierStrict("Selection (1-3): ", &selection, &eof_reached)) {
      if (eof_reached) {
        printf("\nFin de saisie detectee. Fermeture sans sauvegarde...\n");
        break;
      }
      printf("\nSelection invalide, veuillez recommencer la saisie.\n");
      continue;
    }

    switch (selection) {
    case 1:
      interfaceClient(prodlist, prodamount, max_categories, max_items,
                      &commandes_prio1, &commandes_prio2, &next_order_id);
      break;
    case 2:
      interfaceAdmin(&commandes_prio1, &commandes_prio2, &stats,
                     &historique_livraisons);
      break;
    case 3:
      printf("Programme termine!\n");
      quit = 1;
      break;
    default:
      printf("\nSelection invalide, veuillez recommencer la saisie.\n");
    }
  }

  /* Sauvegarde uniquement en fin d'execution (perte intentionnelle sur Ctrl+C) */
  sauvegarderHistoriqueLivraison(historique_livraisons);
  sauvegarderStocks(filename, prodlist, prodamount);
  sauvegarderProchainIdCommande(counter_file, next_order_id);

  Commande *cmd;
  while ((cmd = dequeue(&commandes_prio1)) != NULL) {
    free(cmd);
  }
  while ((cmd = dequeue(&commandes_prio2)) != NULL) {
    free(cmd);
  }
  libererHistoriqueLivraison(historique_livraisons);
  free(prodlist);

  return 0;
}

int estLigneVide(const char *s) {
  if (s == NULL) {
    return 1;
  }
  for (size_t i = 0; s[i] != '\0'; i++) {
    if (!estEspace(s[i])) {
      return 0;
    }
  }
  return 1;
}

void trimFinLigne(char *s) {
  if (s == NULL) {
    return;
  }
  size_t len = strlen(s);
  while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
    s[--len] = '\0';
  }
}

void flush_stdin_line(void) {
  int ch;
  while ((ch = getchar()) != '\n' && ch != EOF) {
    /* discard */
  }
}

int lireLigne(char *buf, size_t size, int *eof_reached) {
  if (eof_reached) {
    *eof_reached = 0;
  }
  if (buf == NULL || size == 0) {
    return 0;
  }

  if (fgets(buf, (int)size, stdin) == NULL) {
    if (feof(stdin) && eof_reached) {
      *eof_reached = 1;
    }
    buf[0] = '\0';
    return 0;
  }

  size_t len = strlen(buf);
  if (len > 0 && buf[len - 1] == '\n') {
    buf[len - 1] = '\0';
  } else {
    flush_stdin_line();
  }
  return 1;
}

int lireEntierStrict(const char *prompt, int *out_val, int *eof_reached) {
  char ligne[128];
  if (prompt) {
    printf("%s", prompt);
    fflush(stdout);
  }
  if (!lireLigne(ligne, sizeof(ligne), eof_reached)) {
    return 0;
  }

  const char *p = ligne;
  while (*p && estEspace(*p)) {
    p++;
  }
  if (*p == '\0') {
    return 0;
  }

  const char *digits = p;
  if (*digits == '+' || *digits == '-') {
    digits++;
  }
  if (*digits == '\0') {
    return 0;
  }

  int nb_chiffres = 0;
  for (const char *c = digits; *c != '\0'; c++) {
    if (estEspace(*c)) {
      for (const char *tail = c; *tail != '\0'; tail++) {
        if (!estEspace(*tail)) {
          return 0;
        }
      }
      break;
    }
    if (*c < '0' || *c > '9') {
      return 0;
    }
    nb_chiffres++;
    if (nb_chiffres > 9) {
      return 0;
    }
  }

  char *endptr = NULL;
  long val = strtol(p, &endptr, 10);
  if (endptr == p || (long)(int)val != val) {
    return 0;
  }

  *out_val = (int)val;
  return 1;
}

int recupererProchainIdCommande(const char *counter_file) {
  FILE *f = fopen(counter_file, "r");
  if (f == NULL) {
    return 1;
  }
  int next_id = 1;
  if (fscanf(f, "%d", &next_id) != 1 || next_id < 1) {
    next_id = 1;
  }
  fclose(f);
  return next_id;
}

void sauvegarderProchainIdCommande(const char *counter_file, int next_id) {
  FILE *f = fopen(counter_file, "w");
  if (f == NULL) {
    printf("Echec de la sauvegarde du compteur d'ID dans %s.\n", counter_file);
    return;
  }
  fprintf(f, "%d\n", next_id);
  fclose(f);
}

void ajouterHistoriqueLivraison(HistoriqueLivraison **head,
                                const Commande *cmd) {
  if (head == NULL || cmd == NULL) {
    return;
  }

  HistoriqueLivraison *entry = malloc(sizeof(HistoriqueLivraison));
  if (entry == NULL) {
    printf("Erreur d'allocation memoire pour l'historique.\n");
    return;
  }

  time_t now = time(NULL);
  struct tm *tm_info = localtime(&now);
  if (tm_info != NULL) {
    strftime(entry->horodatage, sizeof(entry->horodatage), "%Y-%m-%d %H:%M:%S",
             tm_info);
  } else {
    strcpy(entry->horodatage, "0000-00-00 00:00:00");
  }

  entry->id = cmd->id;
  strncpy(entry->adresse, cmd->adresse, sizeof(entry->adresse) - 1);
  entry->adresse[sizeof(entry->adresse) - 1] = '\0';
  entry->total = cmd->total;
  entry->priorite = cmd->priorite;
  entry->next = NULL;

  if (*head == NULL) {
    *head = entry;
    return;
  }

  HistoriqueLivraison *cur = *head;
  while (cur->next != NULL) {
    cur = cur->next;
  }
  cur->next = entry;
}

void sauvegarderHistoriqueLivraison(const HistoriqueLivraison *head) {
  if (head == NULL) {
    return;
  }

  time_t now = time(NULL);
  struct tm *tm_info = localtime(&now);
  char log_filename[32] = "01-01-1970.txt";
  if (tm_info != NULL) {
    strftime(log_filename, sizeof(log_filename), "%d-%m-%Y.txt", tm_info);
  }

  FILE *file = fopen(log_filename, "a");
  if (file == NULL) {
    printf("Echec de l'ouverture du fichier journal %s.\n", log_filename);
    return;
  }

  const HistoriqueLivraison *cur = head;
  while (cur != NULL) {
    fprintf(file, "[%s] ID: %d | Priorite: %d | Adresse: %s | Total: %.2f\n",
            cur->horodatage, cur->id, cur->priorite, cur->adresse, cur->total);
    cur = cur->next;
  }

  fclose(file);
  printf("Historique des livraisons enregistre dans %s.\n", log_filename);
}

void libererHistoriqueLivraison(HistoriqueLivraison *head) {
  while (head != NULL) {
    HistoriqueLivraison *tmp = head;
    head = head->next;
    free(tmp);
  }
}

void sauvegarderStocks(const char *filename, const Produit *prodlist,
                       int prodamount) {
  FILE *file = fopen(filename, "w");
  if (file == NULL) {
    printf("Echec de la mise a jour du fichier de stock %s.\n", filename);
    return;
  }

  for (int i = 0; i < prodamount; i++) {
    fprintf(file, "%s,%s,%.2f,%d\n", prodlist[i].categorie, prodlist[i].nom,
            prodlist[i].prix, prodlist[i].stock);
  }

  fclose(file);
  printf("Stocks mis a jour dans %s.\n", filename);
}

void afficherStatistiques(const StatsAdmin *stats,
                          const FileAttenteCommande *q_prio1,
                          const FileAttenteCommande *q_prio2) {
  int attente_p1 = 0;
  int attente_p2 = 0;
  for (const Commande *cur = q_prio1->head; cur != NULL; cur = cur->next) {
    attente_p1++;
  }
  for (const Commande *cur = q_prio2->head; cur != NULL; cur = cur->next) {
    attente_p2++;
  }

  printf("\n=====STATISTIQUES (SESSION COURANTE)=====\n");
  printf(" Nombre total de livraisons effectuees : %d\n", stats->nb_livraisons);
  printf(" Chiffre d'affaires total genere        : %.2f\n",
         stats->chiffre_affaires);
  printf(" Commandes en attente (prio 1 / 2)    : %d / %d\n", attente_p1,
         attente_p2);
  printf(" P1 consecutives servies              : %d\n", stats->consecutive_p1);
}

static Commande *choisirProchaineCommande(FileAttenteCommande *q_prio1,
                                          FileAttenteCommande *q_prio2,
                                          StatsAdmin *stats) {
  int has_p1 = (q_prio1 != NULL && q_prio1->head != NULL);
  int has_p2 = (q_prio2 != NULL && q_prio2->head != NULL);

  if (!has_p1 && !has_p2) {
    return NULL;
  }

  if (has_p1 && (!has_p2 || stats->consecutive_p1 < 2)) {
    stats->consecutive_p1++;
    return dequeue(q_prio1);
  }

  stats->consecutive_p1 = 0;
  return dequeue(q_prio2);
}

void traiterLivraison(FileAttenteCommande *q_prio1,
                      FileAttenteCommande *q_prio2, StatsAdmin *stats,
                      HistoriqueLivraison **historique) {
  Commande *cmd = choisirProchaineCommande(q_prio1, q_prio2, stats);
  if (cmd == NULL) {
    printf("\nAucune commande en attente de livraison.\n");
    return;
  }

  printf("\nLivraison effectuee :\n");
  printf(" - Commande #%d | Priorite %d | Total : %.2f | Adresse : %s\n",
         cmd->id, cmd->priorite, cmd->total, cmd->adresse);

  stats->nb_livraisons++;
  stats->chiffre_affaires += cmd->total;
  ajouterHistoriqueLivraison(historique, cmd);

  printf("Statistiques mises a jour : %d livraison(s), %.2f de chiffre "
         "d'affaires.\n",
         stats->nb_livraisons, stats->chiffre_affaires);

  free(cmd);
}

void afficherProchaineLivraison(const FileAttenteCommande *q_prio1,
                                const FileAttenteCommande *q_prio2,
                                int consecutive_p1) {
  int has_p1 = (q_prio1 != NULL && q_prio1->head != NULL);
  int has_p2 = (q_prio2 != NULL && q_prio2->head != NULL);
  const Commande *prochaine = NULL;

  if (has_p1 && (!has_p2 || consecutive_p1 < 2)) {
    prochaine = q_prio1->head;
  } else if (has_p2) {
    prochaine = q_prio2->head;
  }

  printf("\nProchaine livraison : ");
  if (prochaine == NULL) {
    printf("aucune commande en attente.\n");
  } else {
    printf("ID #%d | Adresse : %s | Prix : %.2f (Priorite %d)\n", prochaine->id,
           prochaine->adresse, prochaine->total, prochaine->priorite);
  }
}

void interfaceAdmin(FileAttenteCommande *q_prio1, FileAttenteCommande *q_prio2,
                    StatsAdmin *stats, HistoriqueLivraison **historique) {
  int selection = 0;
  int retour = 0;
  int eof_reached = 0;

  while (!retour && !eof_reached) {
    printf("\n=====INTERFACE ADMINISTRATEUR=====\n");
    afficherProchaineLivraison(q_prio1, q_prio2, stats->consecutive_p1);
    printf(" 1. Traiter la prochaine livraison (regle 2 P1 / 1 P2)\n"
           " 2. Consulter les statistiques\n"
           " 3. Retour au menu principal\n\n");

    if (!lireEntierStrict("Selection (1-3): ", &selection, &eof_reached)) {
      if (eof_reached) {
        return;
      }
      printf("\nSelection invalide, veuillez recommencer la saisie.\n");
      continue;
    }

    switch (selection) {
    case 1:
      traiterLivraison(q_prio1, q_prio2, stats, historique);
      break;
    case 2:
      afficherStatistiques(stats, q_prio1, q_prio2);
      break;
    case 3:
      retour = 1;
      break;
    default:
      printf("\nSelection invalide, veuillez recommencer la saisie.\n");
    }
  }
}

void enqueue(FileAttenteCommande *queue, int id, const char *adresse,
             float total, int priorite) {
  if (queue == NULL) {
    return;
  }

  Commande *nouvelle = malloc(sizeof(Commande));
  if (nouvelle == NULL) {
    printf("Erreur d'allocation memoire pour la commande.\n");
    exit(1);
  }

  nouvelle->id = id;
  strncpy(nouvelle->adresse, adresse, sizeof(nouvelle->adresse) - 1);
  nouvelle->adresse[sizeof(nouvelle->adresse) - 1] = '\0';
  nouvelle->total = total;
  nouvelle->priorite = priorite;
  nouvelle->next = NULL;

  if (queue->tail == NULL) {
    queue->head = nouvelle;
    queue->tail = nouvelle;
  } else {
    queue->tail->next = nouvelle;
    queue->tail = nouvelle;
  }
}

Commande *dequeue(FileAttenteCommande *queue) {
  if (queue == NULL || queue->head == NULL) {
    return NULL;
  }

  Commande *retiree = queue->head;
  queue->head = queue->head->next;
  if (queue->head == NULL) {
    queue->tail = NULL;
  }
  retiree->next = NULL;
  return retiree;
}

static int quantiteDansPanier(const ArticlePanier *panier, int nb_articles,
                              const Produit *prod) {
  for (int i = 0; i < nb_articles; i++) {
    if (panier[i].produit == prod) {
      return panier[i].quantite;
    }
  }
  return 0;
}

static float totalPanier(const ArticlePanier *panier, int nb_articles) {
  float total = 0.0f;
  for (int i = 0; i < nb_articles; i++) {
    if (panier[i].produit != NULL && panier[i].quantite > 0) {
      total += (float)panier[i].quantite * panier[i].produit->prix;
    }
  }
  return total;
}

static int ajouterAuPanier(ArticlePanier *panier, int *nb_articles,
                          int max_items, Produit *prod, int quantite) {
  for (int i = 0; i < *nb_articles; i++) {
    if (panier[i].produit == prod) {
      panier[i].quantite += quantite;
      return 1;
    }
  }
  if (*nb_articles >= max_items) {
    return 0;
  }
  panier[*nb_articles].produit = prod;
  panier[*nb_articles].quantite = quantite;
  (*nb_articles)++;
  return 1;
}

void interfaceClient(Produit *prodlist, int prodamount, int max_categories,
                     int max_items, FileAttenteCommande *q_prio1,
                     FileAttenteCommande *q_prio2, int *next_order_id) {
  if (prodlist == NULL || prodamount <= 0) {
    printf("\nAucun produit disponible dans le catalogue.\n");
    return;
  }

  char (*categories)[50] = calloc((size_t)max_categories, sizeof(*categories));
  ArticlePanier *panier = calloc((size_t)max_items, sizeof(*panier));
  if (categories == NULL || panier == NULL) {
    printf("Erreur d'allocation memoire.\n");
    free(categories);
    free(panier);
    return;
  }

  int nb_categories = 0;
  for (int i = 0; i < prodamount; i++) {
    int existe = 0;
    for (int j = 0; j < nb_categories; j++) {
      if (strcmp(prodlist[i].categorie, categories[j]) == 0) {
        existe = 1;
        break;
      }
    }
    if (!existe) {
      if (nb_categories >= max_categories) {
        break;
      }
      strncpy(categories[nb_categories], prodlist[i].categorie, 49);
      categories[nb_categories][49] = '\0';
      nb_categories++;
    }
  }

  int nb_articles_panier = 0;
  int eof_reached = 0;
  int valider_commande = 0;

  printf("\n=====INTERFACE CLIENT=====\n");

  while (!valider_commande && !eof_reached) {
    int cat_selection = -1;
    while (1) {
      printf("\nCATEGORIES (Total panier actuel: %.2f)\n",
             totalPanier(panier, nb_articles_panier));
      for (int i = 0; i < nb_categories; i++) {
        printf(" %d. %s\n", i + 1, categories[i]);
      }
      printf(" 0. Valider la commande / Quitter\n");

      if (!lireEntierStrict("\nSelection: ", &cat_selection, &eof_reached)) {
        if (eof_reached) {
          break;
        }
        printf("\nSelection invalide, veuillez recommencer la saisie.\n");
        continue;
      }
      if (cat_selection == 0) {
        valider_commande = 1;
        break;
      }
      if (cat_selection < 1 || cat_selection > nb_categories) {
        printf("\nSelection invalide, veuillez recommencer la saisie.\n");
        continue;
      }
      break;
    }

    if (valider_commande || eof_reached) {
      break;
    }

    cat_selection--;
    int retour_categories = 0;

    while (!retour_categories && !valider_commande && !eof_reached) {
      printf("\nPRODUITS (%s) - Total panier: %.2f\n", categories[cat_selection],
             totalPanier(panier, nb_articles_panier));
      for (int i = 0; i < prodamount; i++) {
        if (strcmp(prodlist[i].categorie, categories[cat_selection]) == 0) {
          int qte_panier =
              quantiteDansPanier(panier, nb_articles_panier, &prodlist[i]);
          printf(" Nom: %s - Prix: %.2f - Panier: %d", prodlist[i].nom,
                 prodlist[i].prix, qte_panier);
          if (prodlist[i].stock == -1) {
            printf(" - Stock: illimite\n");
          } else {
            printf(" - Stock: %d\n", prodlist[i].stock - qte_panier);
          }
        }
      }
      printf(" Tapez 'retour' pour revenir aux categories ou 'valider' pour "
             "valider la commande.\n");

      char prod_selection[128];
      printf("\nSelection: ");
      if (!lireLigne(prod_selection, sizeof(prod_selection), &eof_reached)) {
        if (eof_reached) {
          break;
        }
        printf("\nSelection invalide, veuillez recommencer la saisie.\n");
        continue;
      }

      if (strcmp(prod_selection, "retour") == 0) {
        retour_categories = 1;
        break;
      }
      if (strcmp(prod_selection, "valider") == 0) {
        valider_commande = 1;
        break;
      }

      int selected_prod = -1;
      for (int i = 0; i < prodamount; i++) {
        if (strcmp(prod_selection, prodlist[i].nom) == 0 &&
            strcmp(prodlist[i].categorie, categories[cat_selection]) == 0) {
          selected_prod = i;
          break;
        }
      }

      if (selected_prod == -1) {
        printf("\nProduit introuvable dans cette categorie.\n");
        continue;
      }

      int qte_actuelle = quantiteDansPanier(panier, nb_articles_panier,
                                            &prodlist[selected_prod]);
      if (prodlist[selected_prod].stock == 0) {
        printf("\nCe produit est actuellement indisponible (rupture de stock).\n");
        continue;
      }

      int max_ajoutable = prodlist[selected_prod].stock - qte_actuelle;
      if (prodlist[selected_prod].stock != -1 && max_ajoutable <= 0) {
        printf("\nStock maximum deja atteint dans le panier.\n");
        continue;
      }

      int quantite = 0;
      while (1) {
        char prompt[160];
        if (prodlist[selected_prod].stock == -1) {
          snprintf(prompt, sizeof(prompt),
                   "\nQuantite a ajouter (stock illimite, 0 pour annuler): ");
        } else {
          snprintf(prompt, sizeof(prompt),
                   "\nQuantite a ajouter (0-%d): ", max_ajoutable);
        }

        if (!lireEntierStrict(prompt, &quantite, &eof_reached)) {
          if (eof_reached) {
            break;
          }
          printf("\nSelection invalide, veuillez recommencer la saisie.\n");
          continue;
        }
        if (quantite < 0) {
          printf("\nLa quantite doit etre positive.\n");
          continue;
        }
        if (prodlist[selected_prod].stock != -1 && quantite > max_ajoutable) {
          printf("\nQuantite superieure au stock disponible (%d).\n",
                 max_ajoutable);
          continue;
        }
        break;
      }

      if (eof_reached) {
        break;
      }

      if (quantite > 0) {
        if (!ajouterAuPanier(panier, &nb_articles_panier, max_items,
                            &prodlist[selected_prod], quantite)) {
          printf("\nPanier plein (maximum %d articles differents).\n",
                 max_items);
        } else {
          printf("Ajoute: %d x %s (total dans le panier: %d)\n", quantite,
                 prodlist[selected_prod].nom,
                 quantiteDansPanier(panier, nb_articles_panier,
                                    &prodlist[selected_prod]));
        }
      }
    }
  }

  float total_commande = totalPanier(panier, nb_articles_panier);
  if (eof_reached || total_commande <= 0.0f) {
    printf("\nCommande vide ou annulee. Stocks inchanges.\n");
  } else {
    char adresse[100];
    int priorite = 2;
    const float frais_priorite = 10.0f;

    printf("\nTotal actuel de la commande: %.2f\n", total_commande);
    printf("Adresse de livraison: ");
    if (!lireLigne(adresse, sizeof(adresse), &eof_reached) ||
        estLigneVide(adresse)) {
      strcpy(adresse, "Non renseignee");
    }

    printf("Priorite (1 = prioritaire [supplement de %.2f], 2 = standard):\n",
           frais_priorite);
    while (!eof_reached) {
      if (!lireEntierStrict("Selection (1-2): ", &priorite, &eof_reached)) {
        if (eof_reached) {
          break;
        }
        printf("\nPriorite invalide, veuillez saisir 1 ou 2.\n");
        continue;
      }
      if (priorite == 1 || priorite == 2) {
        break;
      }
      printf("\nPriorite invalide, veuillez saisir 1 ou 2.\n");
    }

    if (!eof_reached) {
      if (priorite == 1) {
        printf("Ajout de %.2f au total pour la livraison prioritaire.\n",
               frais_priorite);
        total_commande += frais_priorite;
        printf("Nouveau total de la commande: %.2f\n", total_commande);
      }

      for (int i = 0; i < nb_articles_panier; i++) {
        if (panier[i].produit != NULL && panier[i].produit->stock != -1) {
          panier[i].produit->stock -= panier[i].quantite;
        }
      }

      FileAttenteCommande *target_queue = (priorite == 1) ? q_prio1 : q_prio2;
      enqueue(target_queue, *next_order_id, adresse, total_commande, priorite);
      printf("Commande #%d validee et ajoutee a la file priorite %d!\n",
             *next_order_id, priorite);
      (*next_order_id)++;
    }
  }

  free(categories);
  free(panier);
}

int getProductAmount(const char *filename) {
  FILE *file = fopen(filename, "r");
  if (file == NULL) {
    return 0;
  }

  int count = 0;
  char line[512];
  while (fgets(line, sizeof(line), file) != NULL) {
    trimFinLigne(line);
    if (!estLigneVide(line)) {
      count++;
    }
  }
  fclose(file);
  return count;
}

Produit *readFile(const char *filename, int *productamount) {
  *productamount = getProductAmount(filename);
  if (*productamount <= 0) {
    return NULL;
  }

  Produit *prodlist = calloc((size_t)(*productamount), sizeof(Produit));
  if (prodlist == NULL) {
    *productamount = 0;
    return NULL;
  }

  FILE *file = fopen(filename, "r");
  if (file == NULL) {
    free(prodlist);
    *productamount = 0;
    return NULL;
  }

  char line[512];
  int idx = 0;
  while (idx < *productamount && fgets(line, sizeof(line), file) != NULL) {
    trimFinLigne(line);
    if (estLigneVide(line)) {
      continue;
    }

    char *p = line;
    char *sep1 = strchr(p, ',');
    if (!sep1) {
      continue;
    }
    size_t cat_len = (size_t)(sep1 - p);
    if (cat_len >= sizeof(prodlist[idx].categorie)) {
      cat_len = sizeof(prodlist[idx].categorie) - 1;
    }
    memcpy(prodlist[idx].categorie, p, cat_len);
    prodlist[idx].categorie[cat_len] = '\0';

    p = sep1 + 1;
    char *sep2 = strchr(p, ',');
    if (!sep2) {
      continue;
    }
    size_t nom_len = (size_t)(sep2 - p);
    if (nom_len >= sizeof(prodlist[idx].nom)) {
      nom_len = sizeof(prodlist[idx].nom) - 1;
    }
    memcpy(prodlist[idx].nom, p, nom_len);
    prodlist[idx].nom[nom_len] = '\0';

    p = sep2 + 1;
    char *sep3 = strchr(p, ',');
    if (!sep3) {
      continue;
    }
    *sep3 = '\0';
    prodlist[idx].prix = strtof(p, NULL);
    prodlist[idx].stock = atoi(sep3 + 1);

    idx++;
  }

  fclose(file);
  *productamount = idx;
  return prodlist;
}
