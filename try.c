#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_STR 50
#define MAX_LINE 256

typedef struct PhoneNode {
    char number[MAX_STR];
    struct PhoneNode *next;
} PhoneNode;

typedef struct ContactNode {
    char nom[MAX_STR];
    char prenom[MAX_STR];
    char lien[MAX_STR];      // amis, famille, collègues, etc.
    PhoneNode *phones;       // liste chaînée de numéros
    struct ContactNode *next;
} ContactNode;

typedef ContactNode* Annuaire;

/* ---------- Fonctions utilitaires mémoire ---------- */

PhoneNode* createPhoneNode(const char *number) {
    PhoneNode *n = (PhoneNode*)malloc(sizeof(PhoneNode));
    if (!n) {
        printf("Erreur d'allocation mémoire (PhoneNode)\n");
        exit(1);
    }
    strncpy(n->number, number, MAX_STR - 1);
    n->number[MAX_STR - 1] = '\0';
    n->next = NULL;
    return n;
}

ContactNode* createContactNode(const char *nom,
                               const char *prenom,
                               const char *lien) {
    ContactNode *c = (ContactNode*)malloc(sizeof(ContactNode));
    if (!c) {
        printf("Erreur d'allocation mémoire (ContactNode)\n");
        exit(1);
    }
    strncpy(c->nom, nom, MAX_STR - 1);
    c->nom[MAX_STR - 1] = '\0';
    strncpy(c->prenom, prenom, MAX_STR - 1);
    c->prenom[MAX_STR - 1] = '\0';
    strncpy(c->lien, lien, MAX_STR - 1);
    c->lien[MAX_STR - 1] = '\0';
    c->phones = NULL;
    c->next = NULL;
    return c;
}

/* ---------- Gestion des numéros ---------- */

void ajouterNumero(PhoneNode **phones, const char *number) {
    PhoneNode *n = createPhoneNode(number);
    n->next = *phones;
    *phones = n;
}

void afficherNumeros(PhoneNode *phones) {
    PhoneNode *p = phones;
    while (p != NULL) {
        printf("%s ", p->number);
        p = p->next;
    }
}

void libererNumeros(PhoneNode **phones) {
    PhoneNode *p = *phones;
    while (p != NULL) {
        PhoneNode *tmp = p;
        p = p->next;
        free(tmp);
    }
    *phones = NULL;
}

/* ---------- Affichage contacts / annuaire ---------- */

void afficherContact(ContactNode *c) {
    if (!c) return;
    printf("Nom: %s, Prenom: %s, Lien: %s, Numeros: ",
           c->nom, c->prenom, c->lien);
    afficherNumeros(c->phones);
    printf("\n");
}

void afficherAnnuaire(Annuaire A) {
    if (!A) {
        printf("Annuaire vide.\n");
        return;
    }
    ContactNode *curr = A;
    while (curr != NULL) {
        afficherContact(curr);
        curr = curr->next;
    }
}

/* ---------- 1. Rechercher un contact ---------- */

ContactNode* rechercherContact(Annuaire A,
                               const char *nom,
                               const char *prenom) {
    ContactNode *curr = A;
    while (curr != NULL) {
        if (strcmp(curr->nom, nom) == 0 &&
            strcmp(curr->prenom, prenom) == 0) {
            return curr;
        }
        curr = curr->next;
    }
    return NULL;
}

/* ---------- 2. Ajouter un contact ---------- */

void ajouterContact(Annuaire *A,
                    const char *nom,
                    const char *prenom,
                    const char *lien,
                    PhoneNode *phones) {
    ContactNode *c = createContactNode(nom, prenom, lien);
    c->phones = phones; // on suppose que la liste de numéros est déjà construite
    c->next = *A;
    *A = c;
}

/* ---------- 3. Supprimer un contact ---------- */

void supprimerContact(Annuaire *A,
                      const char *nom,
                      const char *prenom) {
    if (*A == NULL) {
        printf("Annuaire vide.\n");
        return;
    }

    ContactNode *curr = *A;
    ContactNode *prev = NULL;

    while (curr != NULL &&
           (strcmp(curr->nom, nom) != 0 ||
            strcmp(curr->prenom, prenom) != 0)) {
        prev = curr;
        curr = curr->next;
    }

    if (curr == NULL) {
        printf("Contact non trouve.\n");
        return;
    }

    if (prev == NULL) {
        // suppression en tete
        *A = curr->next;
    } else {
        prev->next = curr->next;
    }

    libererNumeros(&curr->phones);
    free(curr);
}

/* ---------- 4. Modifier un contact ---------- */

void modifierContact(Annuaire A,
                     const char *nom,
                     const char *prenom,
                     const char *nouvNom,
                     const char *nouvPrenom,
                     const char *nouvLien) {
    ContactNode *c = rechercherContact(A, nom, prenom);
    if (!c) {
        printf("Contact non trouve, modification impossible.\n");
        return;
    }

    strncpy(c->nom, nouvNom, MAX_STR - 1);
    c->nom[MAX_STR - 1] = '\0';
    strncpy(c->prenom, nouvPrenom, MAX_STR - 1);
    c->prenom[MAX_STR - 1] = '\0';
    strncpy(c->lien, nouvLien, MAX_STR - 1);
    c->lien[MAX_STR - 1] = '\0';
}

/* ---------- 5. Sauvegarder l'annuaire dans un fichier ---------- */
/*
   Format texte simple, par contact:
   NOM;PRENOM;LIEN;nbNum;num1;num2;...;numN

   Exemple:
   BENSALAH;Abdeslam;amis;2;0550000000;0770112233
*/

void sauvegarderAnnuaire(Annuaire A,
                         const char *nomFichier) {
    FILE *f = fopen(nomFichier, "w");
    if (!f) {
        printf("Impossible d'ouvrir le fichier pour ecriture.\n");
        return;
    }

    ContactNode *c = A;
    while (c != NULL) {
        // compter les numéros
        int count = 0;
        PhoneNode *p = c->phones;
        while (p != NULL) {
            count++;
            p = p->next;
        }

        fprintf(f, "%s;%s;%s;%d",
                c->nom, c->prenom, c->lien, count);

        p = c->phones;
        while (p != NULL) {
            fprintf(f, ";%s", p->number);
            p = p->next;
        }
        fprintf(f, "\n");

        c = c->next;
    }

    fclose(f);
}

/* ---------- 6. Charger l'annuaire depuis un fichier ---------- */

void chargerAnnuaire(Annuaire *A,
                     const char *nomFichier) {
    FILE *f = fopen(nomFichier, "r");
    if (!f) {
        printf("Impossible d'ouvrir le fichier pour lecture.\n");
        return;
    }

    // vider l'annuaire existant
    ContactNode *curr = *A;
    while (curr != NULL) {
        ContactNode *tmp = curr;
        curr = curr->next;
        libererNumeros(&tmp->phones);
        free(tmp);
    }
    *A = NULL;

    char line[MAX_LINE];
    while (fgets(line, sizeof(line), f) != NULL) {
        // enlever \n
        line[strcspn(line, "\n")] = '\0';

        char *token;
        char nom[MAX_STR], prenom[MAX_STR], lien[MAX_STR];
        int nbNum = 0;

        token = strtok(line, ";");
        if (!token) continue;
        strncpy(nom, token, MAX_STR - 1);
        nom[MAX_STR - 1] = '\0';

        token = strtok(NULL, ";");
        if (!token) continue;
        strncpy(prenom, token, MAX_STR - 1);
        prenom[MAX_STR - 1] = '\0';

        token = strtok(NULL, ";");
        if (!token) continue;
        strncpy(lien, token, MAX_STR - 1);
        lien[MAX_STR - 1] = '\0';

        token = strtok(NULL, ";");
        if (!token) continue;
        nbNum = atoi(token);

        PhoneNode *phones = NULL;
        for (int i = 0; i < nbNum; i++) {
            token = strtok(NULL, ";");
            if (!token) break;
            ajouterNumero(&phones, token);
        }

        // ajouter contact (en tete)
        ajouterContact(A, nom, prenom, lien, phones);
    }

    fclose(f);
}

/* ---------- 7. Fusionner les contacts en double ---------- */
/*
   Idée: pour chaque contact c, chercher si d'autres contacts
   avec même nom & prénom existent plus loin; fusionner les numéros
   dans c, supprimer les doublons. [web:72]
*/

int numberExists(PhoneNode *phones, const char *num) {
    PhoneNode *p = phones;
    while (p != NULL) {
        if (strcmp(p->number, num) == 0) return 1;
        p = p->next;
    }
    return 0;
}

void fusionnerContacts(Annuaire *A) {
    if (*A == NULL) return;

    ContactNode *c1 = *A;
    while (c1 != NULL) {
        ContactNode *prev = c1;
        ContactNode *c2 = c1->next;
        while (c2 != NULL) {
            if (strcmp(c1->nom, c2->nom) == 0 &&
                strcmp(c1->prenom, c2->prenom) == 0) {
                // fusionner les numéros de c2 dans c1
                PhoneNode *p = c2->phones;
                while (p != NULL) {
                    if (!numberExists(c1->phones, p->number)) {
                        ajouterNumero(&c1->phones, p->number);
                    }
                    p = p->next;
                }
                // enlever c2 de la liste
                prev->next = c2->next;
                libererNumeros(&c2->phones);
                free(c2);
                c2 = prev->next;
            } else {
                prev = c2;
                c2 = c2->next;
            }
        }
        c1 = c1->next;
    }
}

/* ---------- 8. Sous-carnet selon un critère (lien) ---------- */

Annuaire sousCarnet(Annuaire A,
                    const char *critere) {
    Annuaire B = NULL; // nouveau carnet
    ContactNode *c = A;
    while (c != NULL) {
        if (strcmp(c->lien, critere) == 0) {
            // dupliquer le contact dans B
            ContactNode *copy = createContactNode(c->nom, c->prenom, c->lien);

            // dupliquer la liste de numéros
            PhoneNode *p = c->phones;
            PhoneNode *phonesCopy = NULL;
            while (p != NULL) {
                ajouterNumero(&phonesCopy, p->number);
                p = p->next;
            }
            copy->phones = phonesCopy;

            // insérer en tête de B
            copy->next = B;
            B = copy;
        }
        c = c->next;
    }
    return B;
}

/* ---------- Libérer tout l'annuaire ---------- */

void libererAnnuaire(Annuaire *A) {
    ContactNode *c = *A;
    while (c != NULL) {
        ContactNode *tmp = c;
        c = c->next;
        libererNumeros(&tmp->phones);
        free(tmp);
    }
    *A = NULL;
}

/* ---------- Exemple d'utilisation dans main ---------- */

int main() {
    Annuaire A = NULL;

    // Contact 1
    PhoneNode *nums1 = NULL;
    ajouterNumero(&nums1, "0550000000");
    ajouterNumero(&nums1, "0770112233");
    ajouterContact(&A, "BENSALAH", "Abdeslam", "amis", nums1);

    // Contact 2
    PhoneNode *nums2 = NULL;
    ajouterNumero(&nums2, "021998877");
    ajouterContact(&A, "DOE", "John", "collegues", nums2);

    // Contact 3 (doublon de nom/prénom pour tester fusion)
    PhoneNode *nums3 = NULL;
    ajouterNumero(&nums3, "0661000000");
    ajouterContact(&A, "BENSALAH", "Abdeslam", "amis", nums3);

    printf("Annuaire initial:\n");
    afficherAnnuaire(A);

    // Fusionner les doublons
    fusionnerContacts(&A);
    printf("\nApres fusion des doublons:\n");
    afficherAnnuaire(A);

    // Sous-carnet "amis"
    Annuaire famille = sousCarnet(A, "amis");
    printf("\nSous-carnet (amis):\n");
    afficherAnnuaire(famille);

    // Sauvegarde et rechargement
    sauvegarderAnnuaire(A, "contacts.txt");
    Annuaire B = NULL;
    chargerAnnuaire(&B, "contacts.txt");
    printf("\nAnnuaire charge depuis le fichier:\n");
    afficherAnnuaire(B);

    libererAnnuaire(&A);
    libererAnnuaire(&B);
    libererAnnuaire(&famille);

    return 0;
}
