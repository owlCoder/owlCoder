#ifndef STRUCT_DEFINITIONS_H
#define STRUCT_DEFINITIONS_H

#define FBLOKIRANJA 3
#define OZNAKA_KRAJA_DATOTEKE -1

typedef struct Slog {
    int sifraPozajmice;
    char imePrezimeClana[50+1];
    int brojClanskeKarte;
    char nazivKnjige[50+1];
    char autorKnjige[50+1];
    int sifraKnjige;
    char datumPozajmice[10+1];    // DD/MM/YYYY
    int trajanjePozajmice;        // u danima, -1 ako nije vracena
    int deleted;
} SLOG;

typedef struct Blok {
    SLOG slogovi[FBLOKIRANJA];
} BLOK;

// Slog za izvestaj o clanovima sa dugim pozajmicama
typedef struct SlogIzvestaj {
    int brojClanskeKarte;
    char imePrezimeClana[50+1];
} SLOG_IZVESTAJ;

typedef struct BlokIzvestaj {
    SLOG_IZVESTAJ slogovi[FBLOKIRANJA];
} BLOK_IZVESTAJ;

#endif

//////////////////////////////
#ifndef OPERACIJE_NAD_DATOTEKOM_H
#define OPERACIJE_NAD_DATOTEKOM_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>

#include "definicije_struktura_podataka.h"

FILE *otvoriDatoteku(char *filename);
void kreirajDatoteku(char *filename);
void ispisiSveSlogove(FILE *fajl);
void ispisiSlog(SLOG *slog);

// Zadatak 1: Logicko brisanje pozajmica sa clanskim brojem 0
void obrisiPozajmiceSaClanskimBrojem0(FILE *fajl);

// Zadatak 2: Kreiranje izvestaja o clanovima sa dugim pozajmicama
void kreirajIzvestajDugihPozajmica(FILE *fajlPozajmice, char *fajlIzvestajaNaziv);

// Zadatak 3: Prikaz slogova iz datoteke izvestaja
void ispisiSveSlogoveIzvestaj(FILE *fajl);

// Zadatak 4: Broj pozajmljivanja odredjene knjige
void prikaziBrojPozajmljivanjaKnjige(FILE *fajl, char *nazivKnjige);

#endif
//////////////////////////////////////////
#include "operacije_nad_datotekom.h"

FILE *otvoriDatoteku(char *filename) {
    FILE *fajl = fopen(filename, "rb+");
    if (fajl == NULL) {
        printf("Doslo je do greske pri otvaranju datoteke \"%s\"! Moguce da datoteka ne postoji.\n", filename);
    } else {
        printf("Datoteka \"%s\" uspesno otvorena!\n", filename);
    }
    return fajl;
}

void kreirajDatoteku(char *filename) {
    FILE *fajl = fopen(filename, "wb");
    if (fajl == NULL) {
        printf("Doslo je do greske prilikom kreiranja datoteke \"%s\"!\n", filename);
    } else {
        // Upisi pocetni blok sa oznakom kraja
        BLOK blok;
        blok.slogovi[0].sifraPozajmice = OZNAKA_KRAJA_DATOTEKE;
        fwrite(&blok, sizeof(BLOK), 1, fajl);
        printf("Datoteka \"%s\" uspesno kreirana.\n", filename);
        fclose(fajl);
    }
}

void ispisiSveSlogove(FILE *fajl) {
    if (fajl == NULL) {
        printf("Datoteka nije otvorena!\n");
        return;
    }

    fseek(fajl, 0, SEEK_SET);
    BLOK blok;
    int rbBloka = 0;
    printf("\nBL SL Sifra Poz  Ime i prezime clana              Br.clanske  Naziv knjige                  Autor knjige                       Sifra Knj    Datum poz      Trajanje\n");
    printf("====================================================================================================================================================================\n");

    while (fread(&blok, sizeof(BLOK), 1, fajl)) {
        for (int i = 0; i < FBLOKIRANJA; i++) {
            if (blok.slogovi[i].sifraPozajmice == OZNAKA_KRAJA_DATOTEKE) {
                printf("B%d S%d *\n", rbBloka, i);
                return;
            } else if (!blok.slogovi[i].deleted) {
                printf("B%d S%d ", rbBloka, i);
                ispisiSlog(&blok.slogovi[i]);
                printf("\n");
            }
        }
        rbBloka++;
    }
}

void ispisiSlog(SLOG *slog) {
    printf("%10d  %-30s  %10d  %-30s  %-30s  %10d  %10s  %8d",
        slog->sifraPozajmice,
        slog->imePrezimeClana,
        slog->brojClanskeKarte,
        slog->nazivKnjige,
        slog->autorKnjige,
        slog->sifraKnjige,
        slog->datumPozajmice,
        slog->trajanjePozajmice);
}

// ZADATAK 1: Logicko brisanje pozajmica sa clanskim brojem 0
void obrisiPozajmiceSaClanskimBrojem0(FILE *fajl) {
    if (fajl == NULL) {
        printf("Datoteka nije otvorena!\n");
        return;
    }

    fseek(fajl, 0, SEEK_SET);
    BLOK blok;
    int brojObrisanih = 0;

    while (fread(&blok, sizeof(BLOK), 1, fajl)) {
        int blokIzmenjen = 0;

        for (int i = 0; i < FBLOKIRANJA; i++) {
            if (blok.slogovi[i].sifraPozajmice == OZNAKA_KRAJA_DATOTEKE) {
                break;
            }

            if (blok.slogovi[i].brojClanskeKarte == 0 && !blok.slogovi[i].deleted) {
                blok.slogovi[i].deleted = 1;
                blokIzmenjen = 1;
                brojObrisanih++;
                printf("Logicki obrisan slog sa sifrom pozajmice: %d\n", blok.slogovi[i].sifraPozajmice);
            }
        }

        if (blokIzmenjen) {
            fseek(fajl, -(long)sizeof(BLOK), SEEK_CUR);
            fwrite(&blok, sizeof(BLOK), 1, fajl);
            fseek(fajl, 0, SEEK_CUR);
        }
    }

    printf("\nUkupno logicki obrisano pozajmica: %d\n", brojObrisanih);
}

// ZADATAK 2: Kreiranje izvestaja o clanovima sa dugim pozajmicama
void kreirajIzvestajDugihPozajmica(FILE *fajlPozajmice, char *fajlIzvestajaNaziv) {
    if (fajlPozajmice == NULL) {
        printf("Datoteka pozajmica nije otvorena!\n");
        return;
    }

    // Privremeni niz za cuvanje clanova i brojaca
    typedef struct {
        int brojClanskeKarte;
        char imePrezimeClana[50+1];
        int brojDugihPozajmica;
    } ClanInfo;

    ClanInfo clanovi[1000];
    int brojClanova = 0;

    // Prodjemo kroz sve pozajmice
    fseek(fajlPozajmice, 0, SEEK_SET);
    BLOK blok;

    while (fread(&blok, sizeof(BLOK), 1, fajlPozajmice)) {
        for (int i = 0; i < FBLOKIRANJA; i++) {
            if (blok.slogovi[i].sifraPozajmice == OZNAKA_KRAJA_DATOTEKE) {
                goto kraj_citanja;
            }

            if (blok.slogovi[i].deleted) {
                continue;
            }

            // Proveravamo da li je trajanje preko 30 dana
            if (blok.slogovi[i].trajanjePozajmice > 30) {
                int pronadjen = 0;

                // Proveravamo da li vec imamo ovog clana
                for (int j = 0; j < brojClanova; j++) {
                    if (clanovi[j].brojClanskeKarte == blok.slogovi[i].brojClanskeKarte) {
                        clanovi[j].brojDugihPozajmica++;
                        pronadjen = 1;
                        break;
                    }
                }

                // Ako nismo nasli clana, dodajemo ga
                if (!pronadjen) {
                    clanovi[brojClanova].brojClanskeKarte = blok.slogovi[i].brojClanskeKarte;
                    strcpy(clanovi[brojClanova].imePrezimeClana, blok.slogovi[i].imePrezimeClana);
                    clanovi[brojClanova].brojDugihPozajmica = 1;
                    brojClanova++;
                }
            }
        }
    }

kraj_citanja:

    // Kreiramo novu datoteku za izvestaj
    FILE *fajlIzvestaj = fopen(fajlIzvestajaNaziv, "wb");
    if (fajlIzvestaj == NULL) {
        printf("Greska pri kreiranju datoteke izvestaja!\n");
        return;
    }

    // Upisujemo clanove koji imaju vise od jedne duge pozajmice
    BLOK_IZVESTAJ blokIzvestaj;
    int indeksUBloku = 0;
    int brojUpisanih = 0;

    for (int i = 0; i < brojClanova; i++) {
        if (clanovi[i].brojDugihPozajmica > 1) {
            blokIzvestaj.slogovi[indeksUBloku].brojClanskeKarte = clanovi[i].brojClanskeKarte;
            strcpy(blokIzvestaj.slogovi[indeksUBloku].imePrezimeClana, clanovi[i].imePrezimeClana);
            indeksUBloku++;
            brojUpisanih++;

            if (indeksUBloku == FBLOKIRANJA) {
                fwrite(&blokIzvestaj, sizeof(BLOK_IZVESTAJ), 1, fajlIzvestaj);
                indeksUBloku = 0;
            }
        }
    }

    // Upisujemo oznaku kraja
    if (indeksUBloku < FBLOKIRANJA) {
        blokIzvestaj.slogovi[indeksUBloku].brojClanskeKarte = OZNAKA_KRAJA_DATOTEKE;
        fwrite(&blokIzvestaj, sizeof(BLOK_IZVESTAJ), 1, fajlIzvestaj);
    } else {
        BLOK_IZVESTAJ poslednji;
        poslednji.slogovi[0].brojClanskeKarte = OZNAKA_KRAJA_DATOTEKE;
        fwrite(&poslednji, sizeof(BLOK_IZVESTAJ), 1, fajlIzvestaj);
    }

    fclose(fajlIzvestaj);
    printf("\nIzvestaj kreiran. Ukupno clanova sa vise od jedne pozajmice preko 30 dana: %d\n", brojUpisanih);
}

// ZADATAK 3: Prikaz slogova iz datoteke izvestaja
void ispisiSveSlogoveIzvestaj(FILE *fajl) {
    if (fajl == NULL) {
        printf("Datoteka nije otvorena!\n");
        return;
    }

    fseek(fajl, 0, SEEK_SET);
    BLOK_IZVESTAJ blok;
    int rbBloka = 0;

    printf("\nBL SL Broj clanske karte  Ime i prezime clana\n");
    printf("=================================================================\n");

    while (fread(&blok, sizeof(BLOK_IZVESTAJ), 1, fajl)) {
        for (int i = 0; i < FBLOKIRANJA; i++) {
            if (blok.slogovi[i].brojClanskeKarte == OZNAKA_KRAJA_DATOTEKE) {
                printf("B%d S%d *\n", rbBloka, i);
                return;
            } else {
                printf("B%d S%d %18d  %-40s\n",
                    rbBloka, i,
                    blok.slogovi[i].brojClanskeKarte,
                    blok.slogovi[i].imePrezimeClana);
            }
        }
        rbBloka++;
    }
}

// ZADATAK 4: Broj pozajmljivanja odredjene knjige
void prikaziBrojPozajmljivanjaKnjige(FILE *fajl, char *nazivKnjige) {
    if (fajl == NULL) {
        printf("Datoteka nije otvorena!\n");
        return;
    }

    fseek(fajl, 0, SEEK_SET);
    BLOK blok;
    int brojPozajmljivanja = 0;

    while (fread(&blok, sizeof(BLOK), 1, fajl)) {
        for (int i = 0; i < FBLOKIRANJA; i++) {
            if (blok.slogovi[i].sifraPozajmice == OZNAKA_KRAJA_DATOTEKE) {
                goto kraj_pretrage;
            }

            if (blok.slogovi[i].deleted) {
                continue;
            }

            if (strcmp(blok.slogovi[i].nazivKnjige, nazivKnjige) == 0) {
                brojPozajmljivanja++;
            }
        }
    }

kraj_pretrage:

    printf("\nKnjiga '%s' je pozajmljena ukupno %d puta.\n", nazivKnjige, brojPozajmljivanja);
}

////////////////////////////////////////////////////
#include <stdio.h>
#include <stdlib.h>

#include "operacije_nad_datotekom.h"

// gcc *.c && ./a.out

int main() {
    int running = 1;
    int userInput;

    FILE *fajlPozajmice = NULL;
    FILE *fajlIzvestaj = NULL;

    while (running) {
        printf("\n=== BIBLIOTECKI INFORMACIONI SISTEM ===\n");
        printf("1 - Otvori datoteku pozajmica\n");
        printf("2 - Prikazi sve pozajmice\n");
        printf("3 - ZADATAK 1: Obrisi pozajmice sa clanskim brojem 0\n");
        printf("4 - ZADATAK 2: Kreiraj izvestaj o clanovima sa dugim pozajmicama\n");
        printf("5 - Otvori datoteku izvestaja\n");
        printf("6 - ZADATAK 3: Prikazi sve slogove iz datoteke izvestaja\n");
        printf("7 - ZADATAK 4: Prikazi broj pozajmljivanja knjige\n");
        printf("0 - Izlaz\n");

        if (fajlPozajmice == NULL) {
            printf("!!! PAZNJA: datoteka pozajmica nije otvorena !!!\n");
        }

        printf("\nOdaberite opciju: ");
        scanf("%d", &userInput);
        getchar();

        switch(userInput) {
            case 1:
                {
                    char filename[50];
                    printf("Unesite ime datoteke pozajmica: ");
                    scanf("%s", filename);
                    fajlPozajmice = otvoriDatoteku(filename);
                    break;
                }
            case 2:
                {
                    ispisiSveSlogove(fajlPozajmice);
                    break;
                }
            case 3:
                {
                    obrisiPozajmiceSaClanskimBrojem0(fajlPozajmice);
                    break;
                }
            case 4:
                {
                    char nazivIzvestaja[50];
                    printf("Unesite naziv datoteke za izvestaj: ");
                    scanf("%s", nazivIzvestaja);
                    kreirajIzvestajDugihPozajmica(fajlPozajmice, nazivIzvestaja);
                    break;
                }
            case 5:
                {
                    char filename[50];
                    printf("Unesite ime datoteke izvestaja: ");
                    scanf("%s", filename);
                    fajlIzvestaj = fopen(filename, "rb");
                    if (fajlIzvestaj == NULL) {
                        printf("Greska pri otvaranju datoteke izvestaja!\n");
                    } else {
                        printf("Datoteka izvestaja otvorena.\n");
                    }
                    break;
                }
            case 6:
                {
                    ispisiSveSlogoveIzvestaj(fajlIzvestaj);
                    break;
                }
            case 7:
                {
                    char nazivKnjige[50+1];
                    printf("Unesite naziv knjige (koristite _ umesto razmaka): ");
                    scanf("%s", nazivKnjige);
                    prikaziBrojPozajmljivanjaKnjige(fajlPozajmice, nazivKnjige);
                    break;
                }
            case 0:
                {
                    if (fajlPozajmice != NULL) {
                        fclose(fajlPozajmice);
                    }
                    if (fajlIzvestaj != NULL) {
                        fclose(fajlIzvestaj);
                    }
                    running = 0;
                    printf("Zavrsavanje programa...\n");
                    break;
                }
            default:
                printf("Nepoznata opcija!\n");
        }
    }

    return 0;
}
