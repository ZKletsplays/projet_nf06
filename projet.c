#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  char nom[50];
  char categorie[50];
  float prix;
  int stock;
} Produit;

int getProductAmount(char filename[]);
void readFile(Produit *prod, int productamount, char filename[]);
void printProd(Produit *prod);

int main() {
  Produit prod;
  char filename[50] = "items.csv";
  int productamount = getProductAmount(filename);
  Produit prodlist[productamount];
  readFile(prodlist, productamount, filename);
  for (int i = 0; i < 10; i++) {
    printf("cat = %s ; name = %s ; prix = %f ; stock = %d\n",
           prodlist[i].categorie, prodlist[i].nom, prodlist[i].prix,
           prodlist[i].stock);
  }
}

void printProd(Produit *prod) {
  printf("Cat: %s ; Nom: %s ; Prix: %f ; Quantite: %d", prod->categorie,
         prod->nom, prod->prix, prod->stock);
}

int getProductAmount(char filename[]) {
  FILE *file = fopen(filename, "r");
  if (file == NULL) {
    printf("Echec de l'ouverture du fichier.\n");
    exit(1);
  }

  int i = 0;
  char linecur[50];
  char lineprev[50];
  fscanf(file, "%s", linecur);
  while (!(strcmp(linecur, lineprev) == 0)) {
    strcpy(lineprev, linecur);
    i++;
    fscanf(file, "%s", linecur);
  }
  return i - 1;
}

void readFile(Produit prodlist[], int productamount, char filename[]) {
  FILE *file = fopen(filename, "r");
  char line[50];
  fscanf(file, "%s", line); // Header
  int j;
  int prod_string_index;
  for (int i = 0; i < productamount; i++) {
    fscanf(file, "%s", line);
    printf("%s", line);
    j = 0;
    prod_string_index = 0;
    while (!(line[j] == ',')) {
      prodlist[i].categorie[prod_string_index] = line[j];
      prod_string_index++;
      j++;
    }
    prodlist[i].categorie[prod_string_index] = '\0';
    j++;
    printf("%d %s", i, prodlist[i].categorie);
    prod_string_index = 0;
    while (!(line[j] == ',')) {
      prodlist[i].nom[prod_string_index] = line[j];
      prod_string_index++;
      j++;
    }
    prodlist[i].nom[prod_string_index] = '\0';
    j++;
    printf("%d %s", i, prodlist[i].nom);
    prod_string_index = 0;
    char num[50] = "";
    while (!(line[j] == ',')) {
      num[prod_string_index] = line[j];
      prod_string_index++;
      j++;
    }
    num[prod_string_index] = '\0';
    prodlist[i].prix = atof(num);
    printf("%d %f", i, prodlist[i].prix);
    j++;
    prod_string_index = 0;
    strcpy(num, "");
    while (!(line[j] == '\0')) {
      char num[50];
      num[prod_string_index] = line[j];
      prod_string_index++;
      j++;
    }
    num[prod_string_index] = '\0';
    prodlist[i].stock = atoi(num);
    printf("%d %d", i, prodlist[i].stock);
  }
}
