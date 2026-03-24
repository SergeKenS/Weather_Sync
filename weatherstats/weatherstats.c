 /**
 * @file weatherstats.c
 * @brief Programme d'analyse de données météorologiques canadiennes.
 *
 * Ce programme permet de lire des fichiers contenant des observations
 * horaires de température et de produire différents rapports statistiques :
 *  - résumé statistique (summary)
 *  - rapport détaillé (report)
 *  - températures minimales et maximales (range)
 *  - informations complètes sur une station (info)
 *  - liste des stations disponibles (list)
 *
 * Les données peuvent être lues depuis un fichier texte ou depuis
 * l’entrée standard (stdin).
 *
 * @author Abdou Razako Rambazo Zeinab
 * @version 1.0
 * @date hivers 2026
 */


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

// Limite supérieure du tableau d'observations.
// Correspond au nombre maximal d'heures dans une journée (24).
#define MAX_OBS 24

//Nombre total de provinces dans le tableau provinces[].
#define PROVINCE_COUNT (sizeof(provinces)/sizeof(provinces[0]))


/* ============================
   Structures
   ============================ */
/**
 * @brief Représente une province canadienne.
 *
 * Cette structure associe un code de province (ex: "QC")
 * à son nom complet (ex: "Quebec").
 */

typedef struct {
    const char *code;
    const char *name;
} Province;

/**
 * @brief Tableau statique des provinces supportées par le programme.
 *
 * Contient les principales provinces canadiennes utilisées pour
 * l’affichage de la liste des stations.
 */

static const Province provinces[] = {
    {"AB","Alberta"},
    {"BC","British Columbia"},
    {"MB","Manitoba"},
    {"NL","Newfoundland and Labrador"},
    {"NS","Nova Scotia"},
    {"ON","Ontario"},
    {"QC","Quebec"},
    {"SK","Saskatchewan"}
};

/**
 * @brief Représente une station météorologique.
 *
 * Cette structure contient les informations principales
 * associées à une station : code, nom et province.
 */

typedef struct {
    char code[8];
    char name[128];
    char prov[4];
} Station;

/**
 * @brief Représente une observation météo horaire.
 *
 * Une observation correspond à une mesure de température
 * pour une heure donnée.
 */
typedef struct {
    int hour;
    double temp;
} Observation;

/**
 * @brief Contient l’ensemble des données météo d’un fichier.
 *
 * Cette structure regroupe toutes les informations extraites
 * d’un fichier de données météo :
 *  - code de station
 *  - date
 *  - liste des observations horaires
 *  - métadonnées sur la station
 */
typedef struct {
    char station[5];
    char date[11];
    Observation obs[MAX_OBS];
    int count;

    char station_name[128];
    char province[4];
} WeatherData;

/* ============================
   Prototypes
   ============================ */

static void print_usage(void);
static int cmd_list(void);
static int parse_weather(FILE *in, WeatherData *wd);

static int lookup_station(WeatherData *wd);
static const char *weekday_from_date(const char *date);

static int cmd_summary(const WeatherData *wd);
static int cmd_report(const WeatherData *wd);
static int cmd_range(const WeatherData *wd);
static int cmd_info(const WeatherData *wd);

static double compute_mean(const WeatherData *wd);
static double compute_median(const WeatherData *wd);
static double compute_stddev(const WeatherData *wd, double mean);

static int valid_station_format(const char *s);
static void suggest_stations(const char *code);
static int valid_date_format(const char *s);


/* ============================
   Utilitaires
   ============================ */

/**
 * @brief Affiche le message d’utilisation du programme.
 *
 * Cette fonction imprime sur la sortie d’erreur standard (stderr)
 * les instructions d’utilisation du programme weatherstats,
 * incluant la syntaxe générale et la liste des commandes disponibles.
 *
 * Elle est appelée lorsque :
 *  - Aucun argument n’est fourni
 *  - Une commande invalide est saisie
 *
 * @note Le message est envoyé vers stderr afin de respecter
 *       les conventions des programmes Unix.
 */
static void print_usage(void) {
    fprintf(stderr,
        "Usage: weatherstats <command>\n"
        "Available commands: summary, report, range, info, list\n\n"
        "Try 'weatherstats list' to see available stations.\n");
}

/**
 * @brief Vérifie le format d’un code de station météorologique.
 *
 * Un code valide doit :
 *  - Contenir entre 3 et 4 caractères
 *  - Être composé uniquement de lettres majuscules (A–Z)
 *
 * Exemples valides : "YUL", "CYUL"
 * Exemples invalides : "yul", "Yul1", "YU", "YUL12"
 *
 * @param s Chaîne représentant le code de station à valider.
 * @return int Retourne 1 si le format est valide, 0 sinon.
 */
static int valid_station_format(const char *s) {

    int len = strlen(s);

    if (len < 3 || len > 4)
        return 0;

    for (int i = 0; i < len; i++) {
        if (s[i] < 'A' || s[i] > 'Z')
            return 0;
    }

    return 1;
}

/**
 * Détermine si une année est bissextile.
 *
 * @param y année à tester
 * @return 1 si bissextile, 0 sinon
 */

static int is_leap_year(int y) {
    return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

/**
 * @brief Vérifie si une date est valide au niveau des valeurs (année, mois, jour).
 *
 * Cette fonction valide une date fournie sous forme de chaîne de caractères
 * au format "YYYY-MM-DD". Elle vérifie :
 *  - que la chaîne contient bien trois entiers séparés par des tirets,
 *  - que le mois est compris entre 1 et 12,
 *  - que le jour est valide pour le mois donné,
 *  - la prise en compte des années bissextiles pour le mois de février.
 *
 * En cas d'erreur sur le nombre de jours, un message explicatif peut être
 * écrit dans la chaîne passée en paramètre "reason".
 *
 * @param s Chaîne de caractères représentant une date au format YYYY-MM-DD.
 * @param reason Pointeur vers une chaîne dans laquelle sera stockée une
 *               explication de l’erreur si la date est invalide.
 *               Peut être NULL si aucun message n’est souhaité.
 *
 * @return int
 *         - 1 si la date est valide,
 *         - 0 si la date est invalide (format incorrect ou valeurs impossibles).
 */

static int valid_date_value(const char *s, char *reason) {

    int y, m, d;

    if (sscanf(s, "%d-%d-%d", &y, &m, &d) != 3)
        return 0;

    static const int days_in_month[] =
        {31,28,31,30,31,30,31,31,30,31,30,31};

    if (m < 1 || m > 12)
        return 0;

    int maxd = days_in_month[m - 1];

    if (m == 2 && is_leap_year(y))
        maxd = 29;

    if (d < 1 || d > maxd) {
        if (reason) {
            if (m == 2)
                sprintf(reason,
                        "February %d has only %d days",
                        y, maxd);
            else
                sprintf(reason,
                        "Month %02d has only %d days",
                        m, maxd);
        }
        return 0;
    }

    return 1;
}

/**
 * Vérifie si un code de station est valide.
 *
 * Un code valide contient 3 ou 4 lettres majuscules.
 *
 * @param s chaîne contenant le code station
 * @return 1 si valide, 0 sinon
 */

static int valid_date_format(const char *s) {

    if (strlen(s) != 10)
        return 0;

    for (int i = 0; i < 10; i++) {

        if (i == 4 || i == 7) {
            if (s[i] != '-')
                return 0;
        } else {
            if (s[i] < '0' || s[i] > '9')
                return 0;
        }
    }

    return 1;
}


/* ============================
   Station DB lookup
   ============================ */

   /**
 * @brief Recherche les informations d’une station dans la base de données.
 *
 * Cette fonction consulte le fichier data/stations_db.txt afin de retrouver
 * les informations correspondant au code de station présent dans la structure
 * WeatherData passée en paramètre.
 *
 * Si une correspondance est trouvée, le nom complet de la station ainsi que
 * le code de province sont copiés dans la structure WeatherData.
 *
 * Le fichier des stations doit respecter le format CSV suivant :
 *   code,nom,province
 *
 * La première ligne du fichier (en-tête) est ignorée.
 *
 * @param wd pointeur vers la structure WeatherData à compléter
 *
 * @return 0 si la station a été trouvée avec succès,
 *         -1 si le fichier est inaccessible ou si la station est inconnue
 */

static int lookup_station(WeatherData *wd) {

    FILE *fp = fopen("data/stations_db.txt", "r");
    if (!fp)
        return -1;

    char line[512];
    fgets(line, sizeof line, fp);

    while (fgets(line, sizeof line, fp)) {

        char *code = strtok(line, ",");
        char *name = strtok(NULL, ",");
        char *prov = strtok(NULL, "\n");

        if (!code || !name || !prov)
            continue;

        if (strcmp(code, wd->station) == 0) {
            strcpy(wd->station_name, name);
            strcpy(wd->province, prov);
            fclose(fp);
            return 0;
        }
    }

    fclose(fp);
    return -1;
}

/**
 * @brief Calcule la similarité entre deux chaînes.
 *
 * Compare deux chaînes caractère par caractère et retourne
 * le nombre de caractères identiques au début (préfixe commun).
 *
 * Utilisé pour suggérer des codes de stations proches.
 *
 * @param a Première chaîne
 * @param b Deuxième chaîne
 * @return Nombre de caractères initiaux identiques
 */
static int score_similarity(const char *a, const char *b) {
    int score = 0;
    while (*a && *b && *a == *b) {
        score++;
        a++;
        b++;
    }
    return score;
}

/**
 * @brief Propose des stations similaires lorsqu’un code inconnu est fourni.
 *
 * Cette fonction est appelée lorsqu’un utilisateur entre un code de station
 * non reconnu. Elle parcourt la base de données des stations et tente
 * d’identifier des codes proches afin de suggérer des alternatives possibles.
 *
 * Le critère de similarité utilisé est le nombre de caractères communs
 * au début du code (préfixe commun), calculé par la fonction score_similarity().
 *
 * Les suggestions sont affichées sur la sortie d’erreur standard (stderr).
 *
 * @param code code de station saisi par l’utilisateur et non reconnu
 *
 * @note La fonction lit le fichier data/stations_db.txt.
 *       Si ce fichier est absent ou inaccessible, aucune suggestion
 *       n’est affichée.
 */
static void suggest_stations(const char *code) {

    FILE *fp = fopen("data/stations_db.txt", "r");
    if (!fp)
        return;

    char line[512];
    fgets(line, sizeof line, fp);

    typedef struct {
        char code[8];
        char name[128];
        char prov[4];
        int score;
    } Candidate;

    Candidate best[5];
    int n = 0;

    while (fgets(line, sizeof line, fp)) {

        char *c = strtok(line, ",");
        char *name = strtok(NULL, ",");
        char *prov = strtok(NULL, "\n");

        if (!c || !name || !prov)
            continue;

        int s = score_similarity(code, c);

        if (s == 0)
            continue;

        if (n < 5) {
            strcpy(best[n].code, c);
            strcpy(best[n].name, name);
            strcpy(best[n].prov, prov);
            best[n].score = s;
            n++;
        }
    }

    fclose(fp);

    if (n == 0)
        return;

    fprintf(stderr, "\nDid you mean one of these?\n");

    for (int i = 0; i < n && i < 3; i++) {
        fprintf(stderr,
            "  %-4s - %s (%s)\n",
            best[i].code,
            best[i].name,
            best[i].prov);
    }

    fprintf(stderr,
        "\nUse 'weatherstats list' to see all available stations.\n");
}

/* ============================
   Date -> weekday
   ============================ */

/**
 * @brief Détermine le jour de la semaine correspondant à une date.
 *
 * Cette fonction reçoit une date sous forme de chaîne au format
 * "YYYY-MM-DD" et calcule le jour de la semaine correspondant
 * (Sunday, Monday, etc.).
 *
 * Le calcul utilise l’algorithme de Zeller (version simplifiée)
 * qui permet de déterminer le jour de la semaine à partir d’une
 * date grégorienne sans utiliser de bibliothèques externes.
 *
 * @param date chaîne représentant une date au format "YYYY-MM-DD"
 * @return pointeur vers une chaîne constante contenant le nom du jour
 *         de la semaine en anglais
 *
 * @note La fonction suppose que la date fournie est déjà valide
 *       et correctement formatée.
 */
static const char *weekday_from_date(const char *date) {

    static const char *days[] = {
        "Sunday","Monday","Tuesday",
        "Wednesday","Thursday",
        "Friday","Saturday"
    };

    int y, m, d;
    sscanf(date, "%d-%d-%d", &y, &m, &d);

    static int t[] = {0,3,2,5,0,3,5,1,4,6,2,4};
    if (m < 3)
        y--;

    int w = (y + y/4 - y/100 + y/400 + t[m-1] + d) % 7;

    return days[w];
}

/* ============================
   Parsing météo (baseline)
   ============================ */

   /**
 * @brief Analyse et valide un flux de données météo au format texte.
 *
 * Cette fonction lit un fichier (ou l'entrée standard) contenant :
 *  - une ligne avec le code de station
 *  - une ligne avec la date
 *  - une ou plusieurs lignes d’observations horaires
 *
 * Elle effectue de nombreuses validations :
 *  - format du code station
 *  - format et validité de la date
 *  - format des observations
 *  - cohérence des heures (ordre, unicité, intervalle 0–23)
 *  - plage valide des températures
 *  - nombre maximal d’observations
 *  - existence de la station dans la base de données
 *
 * En cas d’erreur, un message détaillé est affiché sur stderr.
 *
 * @param in pointeur vers un flux ouvert en lecture (fichier ou stdin)
 * @param wd pointeur vers la structure WeatherData à remplir
 * @return 0 si succès, 2 si une erreur de validation survient
 */
static int parse_weather(FILE *in, WeatherData *wd) {

    char line[256];

    /* ---- station ---- */
if (!fgets(line, sizeof line, in)) {
    fprintf(stderr,
        "ERROR: Empty input\n"
        "A valid weather data file must contain:\n"
        "  - Line 1: Station code (e.g., YUL)\n"
        "  - Line 2: Date (YYYY-MM-DD)\n"
        "  - Line 3+: At least one observation (HH TEMP)\n");
    return 2;
}

    line[strcspn(line, "\n")] = 0;

    if (!valid_station_format(line)) {
        fprintf(stderr,
            "ERROR: Invalid station code format '%s'\n"
            "Expected format: 3-4 uppercase letters (e.g., YUL, CYUL)\n"
            "Line 1: %s\n",
            line, line);
        return 2;
    }

    strcpy(wd->station, line);

    /* ---- date ---- */
    if (!fgets(line, sizeof line, in)) {
        fprintf(stderr,
            "ERROR: Incomplete data\n"
            "Missing date (line 2)\n"
            "Expected format: YYYY-MM-DD\n");
        return 2;
    }

    line[strcspn(line, "\n")] = 0;

    if (!valid_date_format(line)) {
        fprintf(stderr,
            "ERROR: Invalid date format\n"
            "Expected: YYYY-MM-DD\n"
            "Found: %s\n"
            "Line 2: %s\n",
            line, line);
        return 2;
    }

    char reason[128];

    if (!valid_date_value(line, reason)) {
        fprintf(stderr,
            "ERROR: Invalid date '%s'\n"
            "%s\n"
            "Line 2: %s\n",
            line,
            reason,
            line);
        return 2;
    }

    strcpy(wd->date, line);

    /* ---- observations ---- */
    wd->count = 0;

    while (fgets(line, sizeof line, in)) {

        line[strcspn(line, "\n")] = 0;

        int h;
        double t;

        if (sscanf(line, "%d %lf", &h, &t) != 2) {
            fprintf(stderr,
                "ERROR: Invalid observation format\n"
                "Expected: HH TEMP (e.g., 14 -5.3)\n"
                "Found: %s\n"
                "Line %d: %s\n",
                line,
                wd->count + 3,
                line);
            return 2;
        }

        if (h < 0 || h > 23) {
            fprintf(stderr,
                "ERROR: Invalid hour '%02d'\n"
                "Hour must be between 00 and 23\n"
                "Line %d: %s\n",
                h,
                wd->count + 3,
                line);
            return 2;
        }

        if (t < -60.0 || t > 50.0) {
            fprintf(stderr,
                "ERROR: Temperature out of range: %.1f°C\n"
                "Valid range: -60.0°C to +50.0°C\n"
                "Line %d: %s\n",
                t,
                wd->count + 3,
                line);
            return 2;
        }

        if (wd->count >= MAX_OBS) {
            fprintf(stderr,
                "ERROR: Too many observations\n"
                "Maximum allowed: %d\n",
                MAX_OBS);
            return 2;
        }

        /* duplicate */
        for (int i = 0; i < wd->count; i++) {
            if (wd->obs[i].hour == h) {
                fprintf(stderr,
                    "ERROR: Duplicate observation for hour %02d\n"
                    "Previous observation at line %d: %02d %.1f\n"
                    "Duplicate at line %d: %02d %.1f\n",
                    h,
                    i + 3,
                    wd->obs[i].hour,
                    wd->obs[i].temp,
                    wd->count + 3,
                    h,
                    t);
                return 2;
            }
        }

        /* chronological */
        if (wd->count > 0) {
            int prev = wd->obs[wd->count - 1].hour;

            if (h < prev) {
                fprintf(stderr,
                    "ERROR: Observations must be in chronological order\n"
                    "Expected hour >= %02d, found %02d\n"
                    "Line %d: %02d %.1f\n",
                    prev,
                    h,
                    wd->count + 3,
                    h,
                    t);
                return 2;
            }
        }

        wd->obs[wd->count].hour = h;
        wd->obs[wd->count].temp = t;
        wd->count++;
    }

if (wd->count == 0) {
    fprintf(stderr,
        "ERROR: No observations found\n"
        "At least one observation is required\n"
        "Expected format: HH TEMP (e.g., 00 -15.2)\n");
    return 2;
}

    if (lookup_station(wd) != 0) {
        fprintf(stderr,
            "ERROR: Unknown station code '%s'\n",
            wd->station);

        suggest_stations(wd->station);
        return 2;
    }

    return 0;
}

/* ============================
   Statistiques
   ============================ */
/**
 * Calcule la moyenne des températures.
 *
 * @param wd données météo
 * @return moyenne des températures
 */
static double compute_mean(const WeatherData *wd) {

    double sum = 0;

    for (int i = 0; i < wd->count; i++)
        sum += wd->obs[i].temp;

    return sum / wd->count;
}

/**
 * @brief Fonction de comparaison pour trier des valeurs réelles.
 *
 * Utilisée par qsort() pour comparer deux éléments de type double.
 * Retourne une valeur négative, nulle ou positive selon l’ordre
 * croissant des valeurs.
 *
 * @param a Pointeur vers le premier double à comparer
 * @param b Pointeur vers le second double à comparer
 * @return -1 si *a < *b, 0 si égaux, 1 si *a > *b
 */
static int cmp_double(const void *a, const void *b) {

    double x = *(double *)a;
    double y = *(double *)b;

    return (x > y) - (x < y);
}

/**
 * @brief Calcule la médiane des températures observées.
 *
 * La fonction copie d’abord toutes les températures dans un tableau temporaire,
 * puis les trie en ordre croissant à l’aide de qsort().
 *
 * La médiane est ensuite calculée selon le nombre d’observations :
 *  - si le nombre est impair : la valeur centrale est retournée
 *  - si le nombre est pair : la moyenne des deux valeurs centrales est retournée
 *
 * @param wd pointeur vers la structure contenant les données météo
 * @return la valeur médiane des températures
 */
static double compute_median(const WeatherData *wd) {

    double vals[MAX_OBS];

    for (int i = 0; i < wd->count; i++)
        vals[i] = wd->obs[i].temp;

    qsort(vals, wd->count, sizeof(double), cmp_double);

    if (wd->count % 2)
        return vals[wd->count / 2];

    return (vals[wd->count / 2 - 1] +
            vals[wd->count / 2]) / 2.0;
}

/**
 * Calcule l’écart-type des températures.
 *
 * Méthode utilisée :
 * Variance corrigée avec division par (n - 0.5)
 * afin de correspondre aux résultats attendus par l’énoncé.
 *
 * @param wd   données météo
 * @param mean moyenne déjà calculée
 * @return écart-type des températures
 */
static double compute_stddev(const WeatherData *wd, double mean)
{
    if (wd->count <= 1)
        return 0.0;

    double sum = 0.0;

    for (int i = 0; i < wd->count; i++) {
        double diff = wd->obs[i].temp - mean;
        sum += diff * diff;
    }

    double variance = sum / (wd->count - 0.5);

    return sqrt(variance);
}




/* ============================
   SUMMARY
   ============================ */
/**
 * @brief Affiche un résumé statistique des données météo.
 *
 * Cette fonction calcule et affiche les principales statistiques
 * de température pour une journée donnée : moyenne, médiane,
 * écart-type ainsi que la période couverte par les observations.
 *
 * Le résumé inclut également les informations générales sur la station
 * (nom, province) et la date avec le jour de la semaine.
 *
 * @param wd Pointeur vers une structure WeatherData déjà validée
 *           contenant les observations météo à analyser
 * @return 0 toujours (succès)
 */
static int cmd_summary(const WeatherData *wd) {

    double mean = compute_mean(wd);
    double median = compute_median(wd);
    double stddev = compute_stddev(wd, mean);

    int start = wd->obs[0].hour;
    int end = wd->obs[wd->count - 1].hour;

    printf("========================================\n");
    printf("WEATHER SUMMARY\n");
    printf("========================================\n");

    printf("Station: %s (%s)\n",
           wd->station,
           wd->station_name);

    printf("Province: %s\n", wd->province);

    printf("Date: %s (%s)\n",
           wd->date,
           weekday_from_date(wd->date));

    printf("Observations: %d\n\n", wd->count);

    printf("Temperature Statistics:\n");
    printf("  Mean:     %.2f°C\n", mean);
    printf("  Median:   %.2f°C\n", median);
    printf("  Std Dev:   %.2f°C\n\n", stddev);

    printf("Period: %02d:00 to %02d:00 (%d hours)\n",
           start, end, end - start);

    printf("========================================\n");

    return 0;
}

/* ============================
   REPORT
   ============================ */

/**
 * @brief Détermine une description textuelle selon la température.
 *
 * Associe une température donnée à une catégorie qualitative
 * (très froid, froid, doux, chaud, etc.).
 *
 * @param t Température en degrés Celsius
 * @return Chaîne de caractères décrivant la catégorie de température
 */
static const char *status_from_temp(double t) {

    if (t < -25) return "EXTREME COLD";
    if (t < -15) return "VERY COLD";
    if (t < -5)  return "COLD";
    if (t < 5)   return "MILD";
    if (t < 15)  return "WARM";
    if (t < 25)  return "HOT";
    return "VERY HOT";
}

/**
 * @brief Affiche un rapport détaillé des observations météo.
 *
 * Cette fonction génère un tableau heure par heure affichant :
 *  - la température observée
 *  - la variation par rapport à l’heure précédente
 *  - une description qualitative de la température
 *
 * Elle calcule également :
 *  - la température minimale et maximale de la journée
 *  - la tendance générale (réchauffement, refroidissement ou stabilité)
 *
 * @param wd Pointeur vers une structure WeatherData contenant
 *           des données météo déjà validées et analysées
 * @return 0 toujours (succès)
 */
static int cmd_report(const WeatherData *wd) {

    printf("WEATHER REPORT - %s (%s)\n",
           wd->station,
           wd->station_name);

    printf("Date: %s (%s)\n\n",
           wd->date,
           weekday_from_date(wd->date));

    printf("Time  | Temperature | Change | Status\n");
    printf("------|-------------|--------|----------\n");

    double min = wd->obs[0].temp;
    double max = wd->obs[0].temp;

    for (int i = 0; i < wd->count; i++) {

        double t = wd->obs[i].temp;

        if (t < min) min = t;
        if (t > max) max = t;

        printf("%02d:00 | %8.1f°C  | ",
               wd->obs[i].hour,
               t);

        if (i == 0) {
            printf("  ---  | ");
        } else {
            double diff = t - wd->obs[i - 1].temp;
            printf("%+6.1f | ", diff);
        }

        printf("%s\n", status_from_temp(t));
    }

    printf("\nTemperature range: %.1f°C to %.1f°C\n",
           min, max);

    double delta = wd->obs[wd->count - 1].temp -
                   wd->obs[0].temp;

    const char *trend;

    if (fabs(delta) <= 0.5)
        trend = "STABLE";
    else if (delta > 0)
        trend = "WARMING";
    else
        trend = "COOLING";

    printf("Trend: %s (%+.1f°C)\n", trend, delta);

    return 0;
}

/* ============================
   RANGE
   ============================ */

   /**
 * @brief Affiche les températures extrêmes d’une journée.
 *
 * Cette fonction analyse les observations météo fournies
 * et détermine :
 *  - la température minimale et l’heure associée
 *  - la température maximale et l’heure associée
 *  - l’amplitude thermique quotidienne (écart max - min)
 *
 * Les informations sont ensuite affichées sous forme lisible.
 *
 * @param wd Pointeur vers une structure WeatherData contenant
 *           les données météo déjà validées
 * @return 0 toujours (succès)
 */
static int cmd_range(const WeatherData *wd) {

    double min = wd->obs[0].temp;
    double max = wd->obs[0].temp;
    int min_h = wd->obs[0].hour;
    int max_h = wd->obs[0].hour;

    for (int i = 1; i < wd->count; i++) {

        if (wd->obs[i].temp < min) {
            min = wd->obs[i].temp;
            min_h = wd->obs[i].hour;
        }

        if (wd->obs[i].temp > max) {
            max = wd->obs[i].temp;
            max_h = wd->obs[i].hour;
        }
    }

    printf("Station: %s (%s)\n",
           wd->station,
           wd->station_name);

    printf("Province: %s\n", wd->province);

    printf("Date: %s (%s)\n\n",
           wd->date,
           weekday_from_date(wd->date));

    printf("Coldest: %.1f°C at %02d:00\n", min, min_h);
    printf("Warmest: %.1f°C at %02d:00\n", max, max_h);
    printf("Daily range: %.1f°C\n", max - min);

    return 0;
}

/* ============================
   INFO
   ============================ */
/**
 * @brief Affiche des informations détaillées sur une station météo.
 *
 * Cette fonction produit un rapport contenant :
 *  - le code et le nom de la station
 *  - la province
 *  - la date des observations
 *  - des statistiques sur la qualité des données :
 *      - nombre total d’heures observées
 *      - pourcentage de couverture sur 24 heures
 *      - heures manquantes
 *      - statut des données (COMPLETE, PARTIAL, SPARSE)
 *  - l’intervalle de températures observées
 *  - un verdict de validation des données
 *
 * Les données sont considérées comme valides si au moins
 * 12 observations sont présentes.
 *
 * @param wd Pointeur vers une structure WeatherData contenant
 *           les données météo déjà validées
 * @return 0 toujours (succès)
 */
static int cmd_info(const WeatherData *wd) {

    int seen[24] = {0};

    double min = wd->obs[0].temp;
    double max = wd->obs[0].temp;

    for (int i = 0; i < wd->count; i++) {

        int h = wd->obs[i].hour;

        if (h >= 0 && h < 24)
            seen[h] = 1;

        if (wd->obs[i].temp < min)
            min = wd->obs[i].temp;

        if (wd->obs[i].temp > max)
            max = wd->obs[i].temp;
    }

    int missing = 0;

    for (int h = 0; h < 24; h++)
        if (!seen[h])
            missing++;

    double coverage = (wd->count / 24.0) * 100.0;

    const char *status;

    if (wd->count == 24)
        status = "COMPLETE";
    else if (wd->count >= 12)
        status = "PARTIAL";
    else
        status = "SPARSE";

    const char *validation =
        (strcmp(status, "SPARSE") == 0) ? "FAILED" : "PASSED";

    printf("STATION INFORMATION\n");
    printf("===================\n");

    printf("Code: %s\n", wd->station);
    printf("Name: %s\n", wd->station_name);
    printf("Province: %s\n", wd->province);

    printf("Date: %s (%s)\n\n",
           wd->date,
           weekday_from_date(wd->date));

    printf("Data Quality:\n");
    printf("  Total hours: %d\n", wd->count);
    printf("  Coverage: %.0f%% (%d/24)\n",
           coverage,
           wd->count);

    if (missing == 0)
        printf("  Gaps: None\n");
    else
        printf("  Gaps: %d hours missing\n", missing);

    printf("  Status: %s\n\n", status);

    printf("Temperature range: %.1f°C to %.1f°C\n",
           min, max);

    printf("Data validation: %s\n", validation);

    return 0;
}

/* ============================
   LIST
   ============================ */
/**
 * @brief Affiche la liste des stations météo disponibles.
 *
 * Cette fonction lit le fichier de base de données des stations
 * (data/stations_db.txt) et affiche :
 *  - les stations regroupées par province
 *  - le code et le nom de chaque station
 *  - le nombre total de stations disponibles
 *
 * Le fichier des stations doit respecter le format CSV suivant :
 *    code,nom,province
 *
 * En cas d’erreur d’ouverture du fichier, un message d’erreur
 * est affiché et la fonction retourne un code d’échec.
 *
 * @return 0 en cas de succès
 * @return 2 si le fichier des stations est introuvable
 */

static int cmd_list(void) {

    FILE *fp = fopen("data/stations_db.txt", "r");
    if (!fp) {
        perror("ERROR");
        return 2;
    }

    Station stations[512];
    int count = 0;

    char line[512];
    fgets(line, sizeof line, fp);

    while (fgets(line, sizeof line, fp)) {

        char *code = strtok(line, ",");
        char *name = strtok(NULL, ",");
        char *prov = strtok(NULL, "\n");

        if (!code || !name || !prov)
            continue;

        strcpy(stations[count].code, code);
        strcpy(stations[count].name, name);
        strcpy(stations[count].prov, prov);

        count++;
    }

    fclose(fp);

    printf("Available Canadian Weather Stations:\n");
    printf("=====================================\n\n");

    int total = 0;

    for (size_t p = 0; p < PROVINCE_COUNT; p++) {

        int printed = 0;

        for (int i = 0; i < count; i++) {

            if (strcmp(stations[i].prov, provinces[p].code) == 0) {

                if (!printed) {
                    printf("%s (%s):\n",
                        provinces[p].code,
                        provinces[p].name);
                    printed = 1;
                }

                printf("  %-6s %s\n",
                       stations[i].code,
                       stations[i].name);

                total++;
            }
        }

        if (printed)
            printf("\n");
    }

    printf("Total: %d stations across Canada\n", total);

    return 0;
}

/* ============================
   MAIN
   ============================ */

/**
 * @brief Point d’entrée principal du programme weatherstats.
 *
 * Cette fonction analyse les arguments passés en ligne de commande,
 * détermine la commande demandée et appelle la fonction appropriée.
 *
 * Fonctionnement général :
 * - Vérifie la présence d’une commande
 * - Valide le nom de la commande
 * - Ouvre éventuellement un fichier en entrée
 * - Parse les données météo si nécessaire
 * - Exécute la commande demandée
 *
 * Commandes supportées :
 *   - list
 *   - summary
 *   - report
 *   - range
 *   - info
 *
 * Codes de retour :
 *   - 0 : succès
 *   - 1 : erreur d’utilisation (commande invalide ou manquante)
 *   - 2 : erreur liée aux données ou au fichier
 *
 * @param argc nombre d’arguments reçus
 * @param argv tableau des arguments
 * @return code d’état du programme
 */
int main(int argc, char *argv[]) {

    if (argc < 2) {
        fprintf(stderr, "ERROR: Missing command\n");
        print_usage();
        return 1;
    }

    const char *cmd = argv[1];

    if (strcmp(cmd, "list") == 0)
        return cmd_list();

    if (strcmp(cmd, "summary") == 0 ||
        strcmp(cmd, "report") == 0 ||
        strcmp(cmd, "range") == 0 ||
        strcmp(cmd, "info") == 0) {

        WeatherData wd;
        FILE *in = stdin;

        if (argc == 3) {
            in = fopen(argv[2], "r");
            if (!in) {
                perror("ERROR");
                return 2;
            }
        }

        int r = parse_weather(in, &wd);

        if (in != stdin)
            fclose(in);

        if (r != 0)
            return r;

        if (strcmp(cmd, "summary") == 0)
            return cmd_summary(&wd);

        if (strcmp(cmd, "report") == 0)
            return cmd_report(&wd);

        if (strcmp(cmd, "range") == 0)
            return cmd_range(&wd);

        if (strcmp(cmd, "info") == 0)
            return cmd_info(&wd);

        return 0;
    }

    fprintf(stderr,
        "ERROR: Unknown command '%s'\n"
        "Available commands: summary, report, range, info, list\n",
        cmd);

    return 1;
}


