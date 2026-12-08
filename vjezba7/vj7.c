
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct directory* dirPosition;

struct directory {
    char name[20];
    dirPosition subDir;  //prvi poddirektorij
    dirPosition next;    //slijedeci direktorij iste razine
};

typedef struct Stack* stackPosition;

struct Stack {
    dirPosition dirLevel;   //adresa direktorija
    stackPosition next;
};


//spremanje trenutnog direktorija
int push(stackPosition head, dirPosition current) {

    stackPosition newElement = (stackPosition)malloc(sizeof(struct Stack));

    if (newElement == NULL)
        return -1;

    newElement->dirLevel = current;  //adresa trenutnog direktorija (pamtimo direk. na kojem smo)
    newElement->next = head->next;
    head->next = newElement;

    return 0;
}


//uklanjanje direktorija sa stoga
dirPosition pop(stackPosition head) {

    stackPosition temp = head->next;
    dirPosition previous;

    if (temp == NULL)
        return NULL;

    previous = temp->dirLevel;  //sacuvati adresu direktorija 

    head->next = temp->next;
    free(temp);

    return previous;
}


// 1. stvaranje novog direktorija
int md(dirPosition current, char* name) {

    dirPosition newDir = (dirPosition)malloc(sizeof(struct directory));

    if (newDir == NULL)
        return -1;

    strcpy(newDir->name, name);
    newDir->subDir = NULL;
    newDir->next = NULL;

    if (current->subDir == NULL)
        current->subDir = newDir;  //ako nema poddirektorija newDir postaje prvi

    else {
        dirPosition temp = current->subDir;  

        while (temp->next != NULL)   //ako ima poddirekt. idemo kroz listu i dodajemo novi na kraj
            temp = temp->next;

        temp->next = newDir;
    }

    return 0;
}


// 2. ulazak u poddirektorij
int cd(stackPosition head, dirPosition* current, char* name) {  //dirPosition* current jer mijenjam trenutni direkt. izvan funkcije

    dirPosition temp = (*current)->subDir;   //prvi poddirekt. trenutnog direktorija

    while (temp != NULL) {

        if (strcmp(temp->name, name) == 0) {

            if (push(head, *current) == 0) { //spremanje direkt. na stog
                *current = temp;   //ulaz u poddirektorij
                return 0;
            }

            return -1;
        }

        temp = temp->next;
    }

    return 1;
}


// 3. povratak u prethodni direktorij
int cdBack(stackPosition head, dirPosition* current) {

    dirPosition temp = pop(head);  //temp adresa vracenog direktroija

    if (temp == NULL)
        return -1;

    *current = temp;  //promjena trenutnog

    return 0;
}


// 4. ispis sadrzaja direktorija
void dir(dirPosition current, int height) {

    dirPosition currentSubdir = current->subDir;  //spremljena adresa poddirekt. trenutnog direktorija
    int i;

    while (currentSubdir != NULL) {

        for (i = 0; i < height; i++)
            printf("   ");

        printf("%s\n", currentSubdir->name);

        dir(currentSubdir, height + 1);

        currentSubdir = currentSubdir->next;  //prijelaz na slijedece poddirektorije
    }
}


// Oslobadanje memorije
void freeDir(dirPosition current) {

    dirPosition temp;

    while (current != NULL) {

        temp = current;
        current = current->next;

        freeDir(temp->subDir);

        free(temp);
    }
}



int main() {

    dirPosition root = (dirPosition)malloc(sizeof(struct directory));
    dirPosition current;

    stackPosition head = (stackPosition)malloc(sizeof(struct Stack));

    int choice;
    int result;
    char name[20];

    if (root == NULL || head == NULL) {
        printf("Greska pri alokaciji memorije.\n");
        free(root);
        free(head);
        return -1;
    }

    strcpy(root->name, "C:");
    root->subDir = NULL;
    root->next = NULL;

    head->next = NULL;

    current = root;

    do {

        printf("\nTrenutni direktorij: %s\n", current->name);

        printf("\n1 - md (stvaranje novog direktorija)");
        printf("\n2 - cd dir (ulaz u direktorij)");
        printf("\n3 - cd.. (povratak)");
        printf("\n4 - dir (ispis direktorija)");
        printf("\n5 - izlaz");

        printf("\n\nOdabir: ");
        scanf("%d", &choice);

        switch (choice) {

        case 1:

            printf("Unesi ime direktorija: ");
            scanf("%19s", name);

            result = md(current, name);

            if (result == 0)
                printf("Direktorij uspjesno stvoren.\n");
            else
                printf("Greska.\n");

            break;


        case 2:

            printf("Unesi ime direktorija: ");
            scanf("%19s", name);

            result = cd(head, &current, name);

            if (result == 0)
                printf("Ulazak u direktorij uspjesan.\n");
            else if (result == 1)
                printf("Direktorij ne postoji.\n");
            else
                printf("Greska.\n");

            break;


        case 3:

            if (cdBack(head, &current) == 0)
                printf("Povratak uspjesan.\n");
            else
                printf("Vec se nalazis u pocetnom direktoriju.\n");

            break;


        case 4:

            printf("\nSadrzaj direktorija %s:\n", current->name);

            dir(current, 0);

            break;


        case 5:

            printf("Izlaz iz programa.\n");

            break;


        default:

            printf("Neispravan odabir.\n");

        }

    } while (choice != 5);


    // Oslobadanje stoga
    while (head->next != NULL)
        pop(head);

    free(head);

    // Oslobadanje stabla
    freeDir(root);

    return 0;
}
