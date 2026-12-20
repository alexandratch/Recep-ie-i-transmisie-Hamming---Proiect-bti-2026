#include <stdio.h>

#define MAX_BITI 64         // lungimea maxima a unui vector Hamming (n)
#define MAX_DATE 57         // maximum de biti de date (pentru ca n = d + p <= 64)
#define MARIME_LINIE 256    // dimensiunea buffer-ului de citire

typedef struct {
    int nr_biti_date;               // d (ex: 4)
    int nr_biti_paritate;           // p (ex: 3)
    int lungime_totala;             // n = d + p (ex: 7)

    int mesaj_original[MAX_BITI];       // M (bitii utili)
    int vector_transmis[MAX_BITI];      // v (mesajul final cu bitii de control)
    int vector_receptionat[MAX_BITI];   // v asa cum a sosit, inainte de corectie
    int matrice_H[10][MAX_BITI];        // Matricea de paritate H_(p, d+p)
    int vector_eroare[10];              // e^T = H * v^T
    int pozitie_eroare;                 // Pozitia bitului gresit (0 daca nu exista)
} PachetHamming;

// Verifica daca o pozitie (1, 2, 3...) este putere a lui 2 (1, 2, 4, 8, 16...)
int este_putere_a_lui_2(int pozitie)
{
    if (pozitie <= 0)
        return 0;
    while (pozitie > 1)
    {
        if (pozitie % 2 != 0)
            return 0;
        pozitie = pozitie / 2;
    }
    return 1;
}

// 2 ridicat la exponent
int putere_a_lui_2(int exponent)
{
    int rezultat = 1;
    for (int i = 0; i < exponent; i++)
        rezultat = rezultat * 2;
    return rezultat;
}

// Calculeaza lungimea unui sir de caractere (inlocuieste strlen)
int lungime_text(char sir[])
{
    int i = 0;
    while (sir[i] != '\0' && sir[i] != '\n')
        i++;
    return i;
}

// Arunca restul liniei curente din intrare (dupa un scanf)
void goleste_linia(void)
{
    int c = getchar();
    while (c != '\n' && c != EOF)
        c = getchar();
}

// Text de forma "1011" -> vector de biti (0-indexat), scris de noi.
// Returneaza numarul de biti, sau -1 daca apare alt caracter decat 0/1
// (inclusiv spatii) sau sunt mai multi de max_biti.
int citeste_biti(char sir[], int biti[], int max_biti)
{
    int n = lungime_text(sir);

    if (n > max_biti)
        return -1;
    for (int i = 0; i < n; i++)
    {
        if (sir[i] != '0' && sir[i] != '1')
            return -1;
        biti[i] = sir[i] - '0';
    }
    return n;
}

// Citeste optiunea din meniu. Returneaza -1 daca nu e numar, 0 la sfarsit de intrare.
int citeste_optiune(void)
{
    int optiune;
    int rezultat = scanf("%d", &optiune);

    if (rezultat == EOF)
        return 0;               // sfarsit de intrare (Ctrl+D)
    goleste_linia();
    if (rezultat != 1)
        return -1;              // nu a fost numar
    return optiune;
}

// Mesajul M (biti) -> valoare zecimala, cod 8421:
// la fiecare bit, rezultat = rezultat * 2 + bit.
unsigned long mesaj_in_zecimal(int mesaj[], int d)
{
    unsigned long rezultat = 0;
    for (int i = 0; i < d; i++)
        rezultat = rezultat * 2 + (unsigned long)mesaj[i];
    return rezultat;
}

// Afiseaza un vector de biti pe ecran
void afiseaza_vector(int vector[], int lungime)
{
    for (int i = 0; i < lungime; i++)
        printf("%d", vector[i]);
}

// Eticheta unei pozitii: c<poz> pentru paritate, m<poz> pentru date
void afiseaza_eticheta(int pozitie)
{
    printf("%c%d", este_putere_a_lui_2(pozitie) ? 'c' : 'm', pozitie);
}

// Afiseaza vectorul cu etichete deasupra, aliniat:
//       c1 c2 m3 c4 m5 m6 m7
//   v = 0  1  1  0  0  1  1
// Daca ascunde_paritate = 1, bitii de control apar ca '_' (inca necalculati).
void afiseaza_vector_cu_etichete(int vector[], int n, int ascunde_paritate)
{
    printf("      ");
    for (int poz = 1; poz <= n; poz++)
    {
        afiseaza_eticheta(poz);
        printf(" ");
    }
    printf("\n  v = ");
    for (int poz = 1; poz <= n; poz++)
    {
        int latime = (poz < 10) ? 2 : 3;        // cat ocupa eticheta
        if (ascunde_paritate && este_putere_a_lui_2(poz))
            printf("_%*s", latime, "");
        else
            printf("%d%*s", vector[poz - 1], latime, "");
    }
    printf("\n");
}


// 1. Calculeaza p astfel incat 2^p >= d + p + 1
PachetHamming calculeaza_parametri_din_d(PachetHamming pachet, int d)
{
    pachet.nr_biti_date = d;
    int p = 0;
    int putere_2 = 1; // 2^0

    while (putere_2 < d + p + 1)
    {
        p++;
        putere_2 = putere_2 * 2;
    }

    pachet.nr_biti_paritate = p;
    pachet.lungime_totala = d + p;

    return pachet;
}

// 2. Construieste automat Matricea H_(p, d+p)
PachetHamming construieste_matrice_H(PachetHamming pachet)
{
    int p = pachet.nr_biti_paritate;
    int n = pachet.lungime_totala;

    for (int coloana = 1; coloana <= n; coloana++)
        {
        int valoare = coloana;
        // Scriem numarul coloanei in binar de jos in sus
        for (int rand = p - 1; rand >= 0; rand--)
        {
            pachet.matrice_H[rand][coloana - 1] = valoare % 2;
            valoare = valoare / 2;
        }
    }

    return pachet;
}

// 3. TRANSMISIE: Codeaza mesajul M in vectorul v
PachetHamming executa_transmisie(PachetHamming pachet)
{
    int n = pachet.lungime_totala;
    int p = pachet.nr_biti_paritate;
    int index_mesaj = 0;

    // Pas A: Plasam bitii de date pe pozitiile care NU sunt puteri ale lui 2
    for (int poz = 1; poz <= n; poz++)
    {
        if (este_putere_a_lui_2(poz))
            pachet.vector_transmis[poz - 1] = 0;
        else
        {
            pachet.vector_transmis[poz - 1] = pachet.mesaj_original[index_mesaj];
            index_mesaj++;
        }
    }

    // Pas B: Calculam bitii de paritate c1, c2, c4...
    int pozitie_control = 1;
    for (int rand = p - 1; rand >= 0; rand--)
    {
        int suma_xor = 0;
        for (int col = 0; col < n; col++)
            if ((col + 1) != pozitie_control)
                suma_xor ^= (pachet.matrice_H[rand][col] & pachet.vector_transmis[col]);

        pachet.vector_transmis[pozitie_control - 1] = suma_xor;
        pozitie_control = pozitie_control * 2;
    }

    return pachet;
}

// 4. RECEPTIE: Calculeaza e^T = H * v^T, detecteaza si corecteaza eroarea
PachetHamming executa_receptie(PachetHamming pachet)
{
    int p = pachet.nr_biti_paritate;
    int n = pachet.lungime_totala;

    // Pas A: Calculam vectorul erorii e^T = H * v^T
    for (int rand = 0; rand < p; rand++)
    {
        pachet.vector_eroare[rand] = 0;
        for (int col = 0; col < n; col++)
            pachet.vector_eroare[rand] ^= (pachet.matrice_H[rand][col] & pachet.vector_transmis[col]);
    }

    // Pas B: Transformam vectorul erorii din binar in zecimal
    int pozitie_eroare = 0;
    int putere_2 = 1;
    for (int rand = p - 1; rand >= 0; rand--)
    {
        if (pachet.vector_eroare[rand] == 1)
            pozitie_eroare += putere_2;
        putere_2 = putere_2 * 2;
    }
    pachet.pozitie_eroare = pozitie_eroare;

    // Pas C: Daca exista eroare, inversam bitul de pe pozitia gasita
    // (pozitia trebuie sa existe in vector; altfel sunt mai multe erori)
    if (pozitie_eroare > 0 && pozitie_eroare <= n)
        pachet.vector_transmis[pozitie_eroare - 1] ^= 1;


    // Pas D: Extragem mesajul curat M (pozitiile care nu sunt puteri de 2)
    int index_mesaj = 0;
    for (int poz = 1; poz <= n; poz++)
        if (!este_putere_a_lui_2(poz))
        {
            pachet.mesaj_original[index_mesaj] = pachet.vector_transmis[poz - 1];
            index_mesaj++;
        }
    return pachet;
}

// Afiseaza matricea H pe ecran
void afiseaza_matrice_H(PachetHamming pachet)
{
    printf("  H(%d, %d) =\n", pachet.nr_biti_paritate, pachet.lungime_totala);
    for (int i = 0; i < pachet.nr_biti_paritate; i++)
    {
        printf("      ");
        for (int j = 0; j < pachet.lungime_totala; j++)
            printf("%d ", pachet.matrice_H[i][j]);
        printf("\n");
    }
}

// Arata cautarea lui p: 2^p >= d + p + 1, incercat pentru p = 0, 1, 2, ...
void afiseaza_cautare_p(int d)
{
    printf("\nPASUL 1: numarul de biti de paritate p   (d = %d)\n", d);

    for (int p = 0; ; p++)
    {
        int stanga = putere_a_lui_2(p);
        int dreapta = d + p + 1;

        printf("  2^%d >= %d + %d + 1   ->   %d >= %d", p, d, p, stanga, dreapta);
        if (stanga >= dreapta)
        {
            printf("   adevarat  =>  p = %d\n", p);
            return;
        }
        printf("   fals\n");
    }
}

// Arata ecuatiile H * v^T = 0, cate una pe linie, si valoarea fiecarui bit de control
void afiseaza_ecuatii_transmisie(PachetHamming pachet)
{
    int p = pachet.nr_biti_paritate;
    int n = pachet.lungime_totala;

    for (int rand = 0; rand < p; rand++)
        {
        int pozitie_control = putere_a_lui_2(p - 1 - rand);   // 4, 2, 1, ...
        int primul = 1;

        // forma cu etichete: c4 xor m5 xor m6 xor m7 = 0
        printf("  ");
        for (int col = 1; col <= n; col++)
            if (pachet.matrice_H[rand][col - 1] == 1)
            {
                if (!primul) printf(" xor ");
                afiseaza_eticheta(col);
                primul = 0;
            }
        printf(" = 0\n     =>  ");

        // forma cu valori: bitul de control ramane necunoscut
        primul = 1;
        for (int col = 1; col <= n; col++)
        {
            if (pachet.matrice_H[rand][col - 1] == 1)
            {
                if (!primul) printf(" xor ");
                if (col == pozitie_control)
                    afiseaza_eticheta(col);
                else
                    printf("%d", pachet.vector_transmis[col - 1]);
                primul = 0;
            }
        }
        printf(" = 0   =>   c%d = %d\n", pozitie_control,
               pachet.vector_transmis[pozitie_control - 1]);
    }
}

// Arata calculul vectorului erorii e^T = H * v^T, linie cu linie
void afiseaza_calcul_eroare(PachetHamming pachet)
{
    int p = pachet.nr_biti_paritate;
    int n = pachet.lungime_totala;

    for (int rand = 0; rand < p; rand++)
    {
        int primul = 1;

        printf("  ");
        for (int col = 1; col <= n; col++) // forma cu pozitii
        {
            if (pachet.matrice_H[rand][col - 1] == 1)
            {
                if (!primul) printf(" xor ");
                printf("v%d", col);
                primul = 0;
            }
        }
        printf("  =  ");
        primul = 1;
        for (int col = 1; col <= n; col++)
        {            // forma cu valori
            if (pachet.matrice_H[rand][col - 1] == 1)
            {
                if (!primul) printf(" xor ");
                printf("%d", pachet.vector_receptionat[col - 1]);
                primul = 0;
            }
        printf("  =  %d\n", pachet.vector_eroare[rand]);
        }

    printf("  e = (");
    for (int i = 0; i < p; i++)
        printf("%d%s", pachet.vector_eroare[i], (i < p - 1) ? " " : "");
    }
    printf(")   in zecimal = %d\n", pachet.pozitie_eroare);
}

void problema_transmisie(void)
{
    PachetHamming pachet = {0};
    char sir_intrare[MARIME_LINIE];

    printf("\nIntrodu mesajul binar M (ex: 1011, fara spatii, maxim %d biti): ", MAX_DATE);
    if (scanf(" %255[^\n]", sir_intrare) != 1) {
        return;
    }
    goleste_linia();

    int d = citeste_biti(sir_intrare, pachet.mesaj_original, MAX_DATE);
    if (d < 1)
    {
        printf("[!] Introdu doar cifre 0 si 1, fara spatii (maxim %d biti).\n", MAX_DATE);
        return;
    }

    // Apelam functiile pas cu pas, actualizand obiectul 'pachet'
    pachet = calculeaza_parametri_din_d(pachet, d);
    pachet = construieste_matrice_H(pachet);
    pachet = executa_transmisie(pachet);

    printf("\n--- REZULTATE TRANSMISIE ---\n");
    afiseaza_cautare_p(d);

    printf("\nPASUL 2: forma vectorului, n = d + p = %d   (c = paritate, m = date)\n", pachet.lungime_totala);
    afiseaza_vector_cu_etichete(pachet.vector_transmis, pachet.lungime_totala, 1);

    printf("\nPASUL 3: matricea H (coloana j = numarul j scris in binar)\n");
    afiseaza_matrice_H(pachet);

    printf("\nPASUL 4: ecuatiile H * v^T = 0   (xor = suma modulo 2)\n");
    afiseaza_ecuatii_transmisie(pachet);

    printf("\nVECTORUL FINAL DE TRANSMIS:\n");
    afiseaza_vector_cu_etichete(pachet.vector_transmis, pachet.lungime_totala, 0);
    printf("  v = ");
    afiseaza_vector(pachet.vector_transmis, pachet.lungime_totala);
    printf("\n");
}

void problema_receptie(void)
{
    PachetHamming pachet = {0};
    char sir_receptionat[MARIME_LINIE];

    printf("\nIntrodu vectorul receptionat v (ex: 0110010, fara spatii, maxim %d biti): ", MAX_BITI);
    if (scanf(" %255[^\n]", sir_receptionat) != 1)
        return;
    goleste_linia();

    int n = citeste_biti(sir_receptionat, pachet.vector_transmis, MAX_BITI);
    if (n < 3)
    {
        printf("[!] Introdu doar cifre 0 si 1, fara spatii (minim 3, maxim %d biti).\n", MAX_BITI);
        return;
    }
    pachet.lungime_totala = n;

    // Deducem p: numaram pozitiile care sunt puteri ale lui 2 (1, 2, 4, 8...)
    int p = 0;
    for (int poz = 1; poz <= n; poz++)
        if (este_putere_a_lui_2(poz))
            p++;
    pachet.nr_biti_paritate = p;
    pachet.nr_biti_date = n - p;

    // Pastram o copie a lui v inainte de corectie (pentru afisarea calculelor)
    for (int i = 0; i < n; i++)
        pachet.vector_receptionat[i] = pachet.vector_transmis[i];


    // Apelam functiile pas cu pas, actualizand obiectul 'pachet'
    pachet = construieste_matrice_H(pachet);
    pachet = executa_receptie(pachet);

    printf("\n--- REZULTATE RECEPTIE ---\n");
    printf("\nPASUL 1: din n = %d deducem p = %d biti de paritate si d = %d biti de date.\n", n, pachet.nr_biti_paritate, pachet.nr_biti_date);
    afiseaza_vector_cu_etichete(pachet.vector_receptionat, n, 0);

    printf("\nPASUL 2: matricea H\n");
    afiseaza_matrice_H(pachet);

    printf("\nPASUL 3: vectorul erorii  e^T = H * v^T\n");
    afiseaza_calcul_eroare(pachet);

    printf("\nPASUL 4: corectia\n");
    if (pachet.pozitie_eroare == 0) {
        printf("  e = 0  =>  vectorul a fost receptionat CORECT.\n");
    }
    else if (pachet.pozitie_eroare > n) {
        printf("  e indica pozitia %d, care nu exista (n = %d).\n", pachet.pozitie_eroare, n);
        printf("  Vectorul are mai multe erori si nu poate fi corectat.\n");
        return;
    }
    else {
        printf("  Bitul de pe pozitia %d este ERONAT; il inversez (0 <-> 1).\n", pachet.pozitie_eroare);
        printf("  inainte: ");
        afiseaza_vector(pachet.vector_receptionat, n);
        printf("\n  dupa   : ");
        afiseaza_vector(pachet.vector_transmis, n);
        printf("\n");
    }

    printf("\nPASUL 5: mesajul util (bitii de pe pozitiile care nu sunt puteri de 2)\n  M = ");
    afiseaza_vector(pachet.mesaj_original, pachet.nr_biti_date);
    printf("   adica zecimal %lu (cod 8421)\n", mesaj_in_zecimal(pachet.mesaj_original, pachet.nr_biti_date));
}

int main(void)
{
    int optiune;

    do {
        printf("\n======================================================\n");
        printf("   GENERATOR & VERIFICATOR HAMMING GENERAL (CLI)\n");
        printf("======================================================\n");
        printf("1. Problema de TRANSMISIE (dau mesajul M -> aflu v)\n");
        printf("2. Problema de RECEPTIE (dau vectorul v -> verific/corectez)\n");
        printf("0. Iesire\n");
        printf("Alege tipul problemei: ");

        optiune = citeste_optiune();

        if (optiune == 1)
            problema_transmisie();
        else if (optiune == 2)
            problema_receptie();
        else if (optiune != 0)
            printf("[!] Optiune invalida.\n");

    } while (optiune != 0);

    printf("\nLa revedere!\n");
    return 0;
}
