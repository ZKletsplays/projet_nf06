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
} StatsAdmin;

int getProductAmount(char filename[]);
void readFile(Produit *prod, int productamount, char filename[]);
void sauvegarderStocks(const char *filename, const Produit prodlist[],
                       int prodamount);
void interfaceClient(Produit prodlist[], int prodamount, int max_categories,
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
void ajouterHistoriqueLivraison(HistoriqueLivraison **head,
                                const Commande *cmd);
void sauvegarderHistoriqueLivraison(const HistoriqueLivraison *head);
void libererHistoriqueLivraison(HistoriqueLivraison *head);
void enqueue(FileAttenteCommande *queue, int id, const char *adresse,
             float total, int priorite);
Commande *dequeue(FileAttenteCommande *queue);
void flush_stdin_line();

int main() {
  char filename[50] = "items.csv";
  int prodamount = getProductAmount(filename);
  Produit prodlist[prodamount];
  readFile(prodlist, prodamount, filename);

  FileAttenteCommande commandes_prio1 = {NULL, NULL};
  FileAttenteCommande commandes_prio2 = {NULL, NULL};
  HistoriqueLivraison *historique_livraisons = NULL;
  StatsAdmin stats = {0, 0.0f};
  int next_order_id = 1;

  int selection;
  int quit = 0;
  const int max_categories = 50;
  const int max_items = 50;

  while (!quit) {
    printf("Bienvenue sur l'interface de gestion de e-commerce!\n"
           " 1. Mode client\n"
           " 2. Mode administrateur\n"
           " 3. Quitter.\n\n"
           "Selection (1-3): ");
    if (scanf("%d", &selection) != 1) {
      flush_stdin_line();
      printf("\nSelection invalide, veuillez recommencer la saisie.\n");
      continue;
    }
    flush_stdin_line();

    switch (selection) {
    case 1:
      printf("Option 1\n");
      interfaceClient(prodlist, prodamount, max_categories, max_items,
                      &commandes_prio1, &commandes_prio2, &next_order_id);
      break;
    case 2:
      printf("Option 2\n");
      interfaceAdmin(&commandes_prio1, &commandes_prio2, &stats,
                     &historique_livraisons);
      break;
    case 3:
      printf("Programme termine!\n");
      quit++;
      break;
    default:
      printf("\nSelection invalide, veuillez recommencer la saisie.\n");
    }
  }

  sauvegarderHistoriqueLivraison(historique_livraisons);
  sauvegarderStocks(filename, prodlist, prodamount);

  Commande *cmd;
  while ((cmd = dequeue(&commandes_prio1)) != NULL) {
    free(cmd);
  }
  while ((cmd = dequeue(&commandes_prio2)) != NULL) {
    free(cmd);
  }
  libererHistoriqueLivraison(historique_livraisons);

  return 0;
}

void sauvegarderStocks(const char *filename, const Produit prodlist[],
                       int prodamount) {
  FILE *file = fopen(filename, "w");
  if (file == NULL) {
    printf("Echec de la mise a jour du fichier de stock %s.\n", filename);
    return;
  }

  fprintf(file, "categorie,nom,prix,stock\n");
  for (int i = 0; i < prodamount; i++) {
    fprintf(file, "%s,%s,%.2f,%d\n", prodlist[i].categorie, prodlist[i].nom,
            prodlist[i].prix, prodlist[i].stock);
  }

  fclose(file);
  printf("Stocks mis a jour dans %s.\n", filename);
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
    fprintf(file, "ID: %d | Adresse: %s | Total: %.2f\n", cur->id, cur->adresse,
            cur->total);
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

void afficherStatistiques(const StatsAdmin *stats,
                          const FileAttenteCommande *q_prio1,
                          const FileAttenteCommande *q_prio2) {
  int attente_p1 = 0;
  int attente_p2 = 0;
  for (Commande *cur = q_prio1->head; cur != NULL; cur = cur->next) {
    attente_p1++;
  }
  for (Commande *cur = q_prio2->head; cur != NULL; cur = cur->next) {
    attente_p2++;
  }

  printf("\n=====STATISTIQUES (SESSION COURANTE)=====\n");
  printf(" Nombre total de livraisons effectuees : %d\n", stats->nb_livraisons);
  printf(" Chiffre d'affaires total genere        : %.2f\n",
         stats->chiffre_affaires);
  printf(" Commandes en attente (prio 1 / 2)    : %d / %d\n", attente_p1,
         attente_p2);
}

void traiterLivraison(FileAttenteCommande *q_prio1,
                      FileAttenteCommande *q_prio2, StatsAdmin *stats,
                      HistoriqueLivraison **historique) {
  Commande *cmd = NULL;

  if (q_prio1->head != NULL) {
    cmd = dequeue(q_prio1);
  } else if (q_prio2->head != NULL) {
    cmd = dequeue(q_prio2);
  } else {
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
                                const FileAttenteCommande *q_prio2) {
  const Commande *prochaine = NULL;

  if (q_prio1 != NULL && q_prio1->head != NULL) {
    prochaine = q_prio1->head;
  } else if (q_prio2 != NULL && q_prio2->head != NULL) {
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
  int selection;
  int retour = 0;

  while (!retour) {
    printf("\n=====INTERFACE ADMINISTRATEUR=====\n");
    afficherProchaineLivraison(q_prio1, q_prio2);
    printf(" 1. Traiter la prochaine livraison (par priorite)\n"
           " 2. Consulter les statistiques\n"
           " 3. Retour au menu principal\n\n"
           "Selection (1-3): ");

    if (scanf("%d", &selection) != 1) {
      flush_stdin_line();
      printf("\nSelection invalide, veuillez recommencer la saisie.\n");
      continue;
    }
    flush_stdin_line();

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

void interfaceClient(Produit prodlist[], int prodamount, int max_categories,
                     int max_items, FileAttenteCommande *q_prio1,
                     FileAttenteCommande *q_prio2, int *next_order_id) {
  int nb_categories = 0;
  char (*categories[max_categories])[50];

  for (int i = 0; i < max_categories; i++) {
    categories[i] = NULL;
  }

  for (int i = 0; i < prodamount; i++) {
    int existing_categorie = 0;
    for (int j = 0; j < nb_categories; j++) {
      if (strcmp(prodlist[i].categorie, *categories[j]) == 0) {
        existing_categorie = 1;
        break;
      }
    }

    if (!existing_categorie) {
      if (nb_categories >= max_categories) {
        break;
      }

      categories[nb_categories] = malloc(sizeof(*categories[nb_categories]));
      strcpy(*categories[nb_categories], prodlist[i].categorie);
      nb_categories++;
    }
  }

  int quantites_panier[prodamount];
  for (int i = 0; i < prodamount; i++) {
    quantites_panier[i] = 0;
  }

  int nb_articles_distincts = 0;
  printf("\n=====INTERFACE CLIENT=====\n");

  int cat_selection;
  char prod_selection[50];
  int retour_categories = 0;
  int valider_commande = 0;

  while (!valider_commande) {
    retour_categories = 0;

    while (1) {
      printf("\nCATEGORIES\n");
      for (int i = 0; i < nb_categories; i++) {
        printf(" %d. %s\n", i + 1, *categories[i]);
      }
      printf(" 0. Valider la commande / Quitter\n");

      printf("\nSelection: ");
      if (scanf("%d", &cat_selection) != 1) {
        flush_stdin_line();
        printf("\nSelection invalide, veuillez recommencer la saisie.\n");
        continue;
      }
      flush_stdin_line();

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

    if (valider_commande) {
      break;
    }

    cat_selection--;

    while (!retour_categories && !valider_commande) {
      printf("\nPRODUITS (%s)\n", *categories[cat_selection]);
      for (int i = 0; i < prodamount; i++) {
        if (strcmp(prodlist[i].categorie, *categories[cat_selection]) == 0) {
          printf(" Nom: %s - Prix: %.2f - Panier: %d", prodlist[i].nom,
                 prodlist[i].prix, quantites_panier[i]);
          if (prodlist[i].stock == -1) {
            printf(" - Stock: illimite\n");
          } else {
            printf(" - Stock: %d\n", prodlist[i].stock - quantites_panier[i]);
          }
        }
      }
      printf(" Tapez 'retour' pour revenir aux categories ou 'valider' pour "
             "valider la commande.\n");

      printf("\nSelection: ");
      if (scanf("%49s", prod_selection) != 1) {
        flush_stdin_line();
        printf("\nSelection invalide, veuillez recommencer la saisie.\n");
        continue;
      }
      flush_stdin_line();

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
            strcmp(prodlist[i].categorie, *categories[cat_selection]) == 0) {
          selected_prod = i;
          break;
        }
      }

      if (selected_prod == -1) {
        printf("\nProduit introuvable dans cette categorie.\n");
        continue;
      }

      if (prodlist[selected_prod].stock == 0) {
        printf(
            "\nCe produit est actuellement indisponible (rupture de stock).\n"
            "Veuillez reselectionner un produit:\n");
        continue;
      }

      int max_ajoutable =
          prodlist[selected_prod].stock - quantites_panier[selected_prod];
      if (prodlist[selected_prod].stock != -1 && max_ajoutable <= 0) {
        printf("\nVous avez deja atteint le stock maximum disponible pour ce "
               "produit.\n");
        continue;
      }

      int quantite = 0;
      while (1) {
        if (prodlist[selected_prod].stock == -1) {
          printf("\nVous voulez en ajouter combien dans votre panier? (stock "
                 "illimite, 0 pour annuler): ");
        } else {
          printf("\nVous voulez en ajouter combien dans votre panier? (0-%d): ",
                 max_ajoutable);
        }

        if (scanf("%d", &quantite) != 1) {
          flush_stdin_line();
          printf("\nSelection invalide, veuillez recommencer la saisie.\n");
          continue;
        }
        flush_stdin_line();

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

      if (quantite > 0) {
        if (quantites_panier[selected_prod] == 0 &&
            nb_articles_distincts >= max_items) {
          printf("\nPanier plein (maximum %d articles differents).\n",
                 max_items);
        } else {
          if (quantites_panier[selected_prod] == 0) {
            nb_articles_distincts++;
          }
          quantites_panier[selected_prod] += quantite;
          printf("Ajoute: %d x %s (total dans le panier: %d)\n", quantite,
                 prodlist[selected_prod].nom, quantites_panier[selected_prod]);
        }
      }
    }
  }

  float total_commande = 0.0f;
  for (int i = 0; i < prodamount; i++) {
    if (quantites_panier[i] > 0) {
      total_commande += quantites_panier[i] * prodlist[i].prix;
    }
  }

  if (total_commande <= 0.0f) {
    printf("\nCommande vide (prix total = 0). Aucune commande ajoutee et "
           "stocks inchanges.\n");
  } else {
    char adresse[100];
    int priorite = 2;
    const float frais_priorite = 10.0f;

    printf("\nTotal actuel de la commande: %.2f\n", total_commande);
    printf("Adresse de livraison: ");
    if (fgets(adresse, sizeof(adresse), stdin) != NULL) {
      adresse[strcspn(adresse, "\n")] = '\0';
    } else {
      strcpy(adresse, "Non renseignee");
    }

    printf("Priorite (1 = prioritaire [supplement de %.2f], 2 = standard): ",
           frais_priorite);
    while (1) {
      if (scanf("%d", &priorite) != 1) {
        flush_stdin_line();
        printf("\nSelection invalide, veuillez saisir 1 ou 2: ");
        continue;
      }
      flush_stdin_line();

      if (priorite != 1 && priorite != 2) {
        printf("\nPriorite invalide, veuillez saisir 1 ou 2: ");
        continue;
      }
      break;
    }

    if (priorite == 1) {
      printf("Ajout de %.2f au total pour la livraison prioritaire.\n",
             frais_priorite);
      total_commande += frais_priorite;
      printf("Nouveau total de la commande: %.2f\n", total_commande);
    }

    for (int i = 0; i < prodamount; i++) {
      if (quantites_panier[i] > 0 && prodlist[i].stock != -1) {
        prodlist[i].stock -= quantites_panier[i];
      }
    }

    FileAttenteCommande *target_queue = (priorite == 1) ? q_prio1 : q_prio2;
    enqueue(target_queue, *next_order_id, adresse, total_commande, priorite);
    printf("Commande #%d validee et ajoutee a la file priorite %d!\n",
           *next_order_id, priorite);
    (*next_order_id)++;
  }

  for (int i = 0; i < nb_categories; i++) {
    free(categories[i]);
  }
}

void flush_stdin_line() {
  char ch;
  while ((ch = getchar()) != '\n' && ch != EOF) {
    // discard
  }
}

int getProductAmount(char filename[]) {
  FILE *file = fopen(filename, "r");
  if (file == NULL) {
    printf("Echec de l'ouverture du fichier.\n");
    exit(1);
  }

  int i = 0;
  char line[256];
  if (fgets(line, sizeof(line), file) == NULL) {
    fclose(file);
    return 0;
  }
  while (fgets(line, sizeof(line), file) != NULL) {
    if (line[0] != '\n' && line[0] != '\r' && line[0] != '\0') {
      i++;
    }
  }
  fclose(file);
  return i;
}

void readFile(Produit prodlist[], int productamount, char filename[]) {
  FILE *file = fopen(filename, "r");
  if (file == NULL) {
    return;
  }
  char line[256];
  fgets(line, sizeof(line), file); // Header
  int j;
  int prod_string_index;
  for (int i = 0; i < productamount; i++) {
    if (fgets(line, sizeof(line), file) == NULL) {
      break;
    }
    j = 0;
    prod_string_index = 0;
    while (line[j] != ',' && line[j] != '\0') {
      prodlist[i].categorie[prod_string_index++] = line[j++];
    }
    prodlist[i].categorie[prod_string_index] = '\0';
    if (line[j] == ',')
      j++;

    prod_string_index = 0;
    while (line[j] != ',' && line[j] != '\0') {
      prodlist[i].nom[prod_string_index++] = line[j++];
    }
    prodlist[i].nom[prod_string_index] = '\0';
    if (line[j] == ',')
      j++;

    char num[50] = "";
    prod_string_index = 0;
    while (line[j] != ',' && line[j] != '\0') {
      num[prod_string_index++] = line[j++];
    }
    num[prod_string_index] = '\0';
    prodlist[i].prix = (float)atof(num);
    if (line[j] == ',')
      j++;

    prod_string_index = 0;
    while (line[j] != '\n' && line[j] != '\r' && line[j] != '\0') {
      num[prod_string_index++] = line[j++];
    }
    num[prod_string_index] = '\0';
    prodlist[i].stock = atoi(num);
  }
  fclose(file);
}
