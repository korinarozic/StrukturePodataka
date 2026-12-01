#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>


typedef struct article {
    char name[100];
    double quantity;
    double price;
    struct article* next;
} Article;

typedef Article* ArticlePosition;


typedef struct bill {
    char date[11];
    Article articlehead;
    struct bill* next;
} Bill;

typedef Bill* BillPosition;


// Uklanjanje razmaka i novog retka s kraja stringa
void trim(char* s) {
    size_t n = strlen(s);   //duljina stringa

    while (n > 0 && isspace((unsigned char)s[n - 1])) { //provjera je li razmak zadnji element stringa
        s[--n] = '\0';
    }
}


// Usporedba naziva bez obzira na velika i mala slova
int CompareNames(char* a, char* b) {  //trenutni znakovi stringa
    while (*a && *b) {
        int x = tolower((unsigned char)*a);
        int y = tolower((unsigned char)*b);

        if (x != y)
            return x - y; //ako je rezultat negativan prvi string je abecedno prije drugog

        a++;
        b++;
    }

    return tolower((unsigned char)*a) -    //ako smo na kraju jednog stringa gledamo jesu li jednaki ili ne
        tolower((unsigned char)*b);
}



int samename(char* a, char* b) {
    return CompareNames(a, b) == 0;        //ako su nazivi jednaki vracam 1
}


// a) Sortirano dodavanje artikala
int InsertArticle(BillPosition bill, char* name,
    double quantity, double price) {

    ArticlePosition new = malloc(sizeof(Article));

    if (new == NULL)
        return -1;

    strcpy(new->name, name);
    new->quantity = quantity;
    new->price = price;

    ArticlePosition p = &bill->articlehead;     //p postavim na adresu glave liste artikala racuna (& - jer je articlehead struktura)

    while (p->next != NULL &&
        CompareNames(p->next->name, name) < 0) {        //sve dok je slijedeci artikl abecedno prije onog koji dodajemo
        p = p->next;
    }

    new->next = p->next;
    p->next = new;

    return 0;
}


// b) Sortirano dodavanje racuna po datumu
void InsertBill(BillPosition head, BillPosition new) {

    BillPosition p = head;

    while (p->next != NULL &&
        strcmp(p->next->date, new->date) <= 0) {        //prolazimo sve dok je datum manji ili jednak
        p = p->next;
    }

    new->next = p->next;
    p->next = new;
}


// Brisanje svih artikala iz racuna
void deleteallart(ArticlePosition head) {

    ArticlePosition p = head->next;

    while (p != NULL) {
        ArticlePosition next = p->next;
        free(p);
        p = next;
    }

    head->next = NULL;
}


// Brisanje svih racuna
void deleteallbills(BillPosition head) {

    BillPosition p = head->next;

    while (p != NULL) {
        BillPosition next = p->next;

        deleteallart(&p->articlehead);

        free(p);
        p = next;
    }

    head->next = NULL;
}

int readbill(char* file, BillPosition Head) {

    FILE* fp = fopen(file, "r");

    if (fp == NULL)
        return -1;

    BillPosition bill = malloc(sizeof(Bill));

    if (bill == NULL) {
        fclose(fp);
        return -1;
    }

    bill->articlehead.next = NULL;      //racun nema artikala ni pokazivac slijedeci racun
    bill->next = NULL;

    char line[250];            //pomocni niz za ucitavanje redaka dat

    // Prvi redak predstavlja datum
    if (fgets(line, sizeof(line), fp) == NULL) {
        fclose(fp);
        free(bill);
        return -1;
    }

    trim(line);         //makni novi red sa datuma

    if (strlen(line) != 10) {
        fclose(fp);
        free(bill);
        return -1;
    }

    strcpy(bill->date, line);       //kopiram datum u strukturu racuna


    // Citanje artikala
    while (fgets(line, sizeof(line), fp) != NULL) {

        char name[100];
        double quantity, price;

        if (sscanf(line, " %99[^,], %lf, %lf",      //naziv citam sve do zareza
            name, &quantity, &price) != 3) {

            deleteallart(&bill->articlehead);       //ako nije dobar format brisi sve
            fclose(fp);
            free(bill);

            return -1;
        }

        trim(name);               //uklanjanje razmaka sa naziva artikla

        if (name[0] == '\0') {
            deleteallart(&bill->articlehead);
            fclose(fp);
            free(bill);
            return -1;
        }

        if (InsertArticle(bill, name, quantity, price) != 0) {
            deleteallart(&bill->articlehead);
            fclose(fp);
            free(bill);

            return -1;
        }
    }

    if (ferror(fp)) {                      //provjera pogreske tijekom citanja
        deleteallart(&bill->articlehead);
        fclose(fp);
        free(bill);

        return -1;
    }

    fclose(fp);

    InsertBill(Head, bill);         //dodati racun tek nakon sto sam sve procitala iz dat

    return 0;
}

int readall(BillPosition head) {

    FILE* fp = fopen("racuni.txt", "r");

    if (fp == NULL)
        return -1;

    char filename[200];

    while (fgets(filename, sizeof(filename), fp) != NULL) {

        trim(filename);

        if (filename[0] == '\0')
            continue;

        if (readbill(filename, head) != 0) {
            fclose(fp);
            return -1;
        }
    }

    if (ferror(fp)) {
        fclose(fp);
        return -1;
    }

    fclose(fp);

    return 0;
}

void showcount(BillPosition head, char* name,
    int filter, double minimum) {

    double totalquantity = 0;
    double totalspent = 0;

    int totalbills = 0;

    // Prolazak kroz sve racune
    for (BillPosition b = head->next;
        b != NULL; b = b->next) {

        double billquantity = 0;
        double billspent = 0;
        int found = 0;

        // Prolazak kroz artikle pojedinog racuna
        for (ArticlePosition a = b->articlehead.next;
            a != NULL; a = a->next) {

            if (samename(a->name, name)) {

                billquantity += a->quantity;            //ako je pronaden njegova kolicina na ukupnu kolicinu racuna
                billspent += a->quantity * a->price;    //koliko novaca je potroseno na taj artikl na racunu

                found = 1;
            }
        }

        if (!found)
            continue;

        // Filter prema minimalnom iznosu
        if (filter == 1 && billspent < minimum)  //je li potrošnja na trazeni artikl na tom pojedinom racunu manja od minimalnog iznosa.
            continue;

        totalquantity += billquantity;
        totalspent += billspent;

        totalbills++;
    }


    printf("\nREZULTATI PRETRAGE\n");
    printf("--------------------------\n");

    printf("Artikl: %s\n", name);

    printf("Ukupna kolicina: %.2lf\n",
        totalquantity);

    printf("Ukupno potroseno: %.2lf EUR\n",
        totalspent);

    printf("Broj racuna: %d\n",
        totalbills);

    if (totalbills == 0) {
        printf("Artikl nije pronaden na odabranim racunima.\n");
    }
}

int main() {

    Bill head = { 0 };

    // Citanje svih racuna
    if (readall(&head) != 0) {

        printf("Greska pri citanju racuna!\n");

        deleteallbills(&head);

        return -1;
    }

    char name[100];

    int filter = 0;

    double minimum = 0;


    // Unos naziva artikla
    printf("Unesi naziv artikla: ");

    if (fgets(name, sizeof(name), stdin) == NULL) {
        deleteallbills(&head);
        return -1;
    }

    trim(name);

    if (name[0] == '\0') {
        printf("Naziv artikla ne smije biti prazan!\n");
        deleteallbills(&head);
        return -1;
    }


    // Odabir filtera
    printf("\nOdaberi filter:\n");

    printf("0 - Svi racuni\n");

    printf("1 - Minimalni iznos potrosnje za artikl "
        "na pojedinom racunu\n");

    printf("Odabir: ");

    if (scanf("%d", &filter) != 1 ||
        (filter != 0 && filter != 1)) {

        printf("Neispravan odabir!\n");

        deleteallbills(&head);

        return -1;
    }


    // Ako je odabran filter
    if (filter == 1) {

        printf("Unesi minimalni iznos potrosnje: ");

        if (scanf("%lf", &minimum) != 1 ||
            minimum < 0) {

            printf("Neispravan iznos!\n");

            deleteallbills(&head);

            return -1;
        }
    }


    // Pretraga i racunanje
    showcount(&head, name, filter, minimum);


    // Oslobadanje memorije
    deleteallbills(&head);
    
    return 0;
}