# INF3135 - Construction et maintenance de logiciels

## Tp2 - Hiver 2026 : Synchronisation de données météorologiques distribuées

### Enseignant : _Serge Dogny_


## Description du problème

Suite au succès du programme `weatherstats` développé dans le TP1, Environnement et Changement climatique Canada (ECCC) vous confie une nouvelle mission critique. Le réseau national de stations météorologiques envoie maintenant ses données en temps réel vers le centre de traitement, mais en raison de problèmes de connectivité réseau et de synchronisation, les observations arrivent fragmentées, dans le désordre, et parfois en doublon.

Chaque station découpe désormais ses observations horaires en **segments de transmission** qui peuvent arriver à des moments différents et par des chemins réseau variés. Certains segments peuvent se chevaucher temporellement (une station peut retransmettre une observation déjà envoyée pour correction), et plusieurs stations peuvent envoyer leurs données simultanément.

Vous devez développer un système de **réassemblage intelligent** qui reconstruit les fichiers de données météorologiques complets à partir de ces fragments désordonnés, puis utilise automatiquement votre programme `weatherstats` du TP1 pour générer les rapports finaux.



## Objectifs

Développer un logiciel en langage C dont l'exécutable est nommé `weather_sync`, qui permet de :

- Lire des segments de transmission météorologique fragmentés
- Réassembler les segments dans le bon ordre chronologique
- Gérer les doublons et les chevauchements de données
- Fusionner les observations concurrentes selon des règles de priorité
- Valider l'intégrité des données avec une somme de contrôle
- Générer des fichiers de données au format attendu par `weatherstats`
- Produire des rapports de synchronisation avec l'option `-S`
- **Intégrer automatiquement avec `weatherstats`** pour générer les analyses finales



## Lien avec le TP1

Ce TP2 est une **extension directe** du TP1 :

1. **Réutilisation du code du TP1** : Votre programme `weather_sync` doit pouvoir appeler `weatherstats` pour générer automatiquement les analyses une fois les données réassemblées.

2. **Format de sortie compatible** : Les fichiers générés par `weather_sync` doivent être au format exact attendu par `weatherstats` :

   ```
   YUL
   2026-01-15
   00 -18.3
   01 -18.7
   ...
   ```

3. **Pipeline de traitement** :
   ```
   Segments fragmentés → weather_sync → Fichiers complets → weatherstats → Rapports
   ```

4. **Base de données commune** : Utilisation de la même base de données des stations (`data/stations_db.txt`) avec plus de stations.


## Types de base

### Le type Segment

```c
typedef struct {
   int     transmission_id;  // Identifiant de la transmission complète
   char    station_code[5];  // Code OACI de la station (ex: "YUL")
   int     segment_num;      // Numéro de séquence du segment
   char    is_final;         // Indicateur de dernier segment (1=oui, 0=non)
   int     year;             // Année de l'observation
   int     month;            // Mois (1-12)
   int     day;              // Jour (1-31)
   int     hour;             // Heure de l'observation (0-23)
   double  temperature;      // Température en Celsius
   int     priority;         // Priorité du segment (1=faible, 5=élevée)
   size_t  checksum;         // Somme de contrôle pour validation
   char   *raw_data;         // Données brutes (allouées dynamiquement)
} Segment;
```

### Le type Transmission

```c
typedef struct {
   int          transmission_id;    // Identifiant unique de la transmission
   char         station_code[5];    // Code de la station
   char         station_name[100];  // Nom complet de la station
   char         province[3];        // Code de province
   int          year;               // Année
   int          month;              // Mois
   int          day;                // Jour
   int          total_segments;     // Nombre total de segments
   int          received_segments;  // Nombre de segments reçus
   char        *complete_data;      // Données complètes reconstituées
   Segment     *segments;           // Pointeur vers les segments
} Transmission;
```

**Note :**

- La liste des transmissions doit être implémentée sous forme de liste chaînée.
- Les segments d'une même transmission doivent être stockés dans une liste chaînée.
- Vous pouvez ajouter d'autres types jugés nécessaires sans modifier ces 2 types de base.
- La seule modification possible sur les types de base est sur le champ `Segment *segments` de la `Transmission` selon votre modélisation de la liste des segments.
- Toutes les allocations de mémoire sont faites dynamiquement.


## Spécifications des segments et transmissions

- Chaque transmission a un identifiant (`transmission_id`) unique
- Les segments qui composent une transmission partagent le même `transmission_id`
- Chaque segment a un numéro de séquence (`segment_num`) qui indique sa position
- Les numéros de séquence commencent à 0 et augmentent de 1
- Il n'y a pas de lacunes dans les numéros de séquence pour une transmission COMPLÈTE
  - Exemple valide : 0, 1, 2, 3, 4, 5 pour `total_segments=6`
  - Exemple invalide : 0, 1, 3, 4, 5 (manque le segment 2)
- Le nombre de segments par transmission n'est pas connu à l'avance
- Le dernier segment est marqué avec `is_final = 1`
- Tous les autres segments ont `is_final = 0`
- En cas de chevauchement horaire (même heure dans plusieurs segments), le segment avec la priorité la plus élevée prévaut
- Si les priorités sont égales, le segment avec le `segment_num` le plus élevé est conservé
- La somme de contrôle (`checksum`) valide l'intégrité des données


## Règles de résolution des conflits

Lorsque plusieurs segments ont la même heure (chevauchement horaire) :

### 1. Comparer les priorités
- Conserver le segment avec la priorité la plus **ÉLEVÉE**

### 2. Si priorités égales : Comparer les segment_num
- Conserver le segment avec le `segment_num` le plus **ÉLEVÉ**

### 3. Si segment_num également égaux : C'est un doublon
- Vérifier si les données sont identiques :
  - **Si identiques** : Ignorer le doublon (incrémenter compteur de doublons)
  - **Si différentes** : ERREUR - Données corrompues (marquer comme CORRUPTED)

### Exemples de résolution

```c
// Cas 1 : Priorités différentes
Segment A: hour=6, priority=3, segment_num=2, temp=-20.1
Segment B: hour=6, priority=4, segment_num=3, temp=-20.5
→ Conserver B (priority 4 > 3)

// Cas 2 : Priorités égales, segment_num différents
Segment C: hour=9, priority=3, segment_num=2, temp=-18.7
Segment D: hour=9, priority=3, segment_num=5, temp=-18.9
→ Conserver D (segment_num 5 > 2)

// Cas 3 : Doublon exact
Segment E: hour=12, priority=3, segment_num=4, temp=-16.2
Segment F: hour=12, priority=3, segment_num=4, temp=-16.2
→ Ignorer F (doublon bénin)

// Cas 4 : Doublon avec données différentes (ERREUR)
Segment G: hour=15, priority=3, segment_num=5, temp=-15.8
Segment H: hour=15, priority=3, segment_num=5, temp=-15.3
→ ERREUR : Corruption détectée (status CORRUPTED)
```


## Exemple de transmission et répartition en segments

```c
Transmission complète pour YUL, 2026-02-15 (transmission_id=100):

Fichier final attendu (format weatherstats):
YUL
2026-02-15
00 -18.3
03 -19.5
06 -20.1
09 -18.7
12 -16.2
15 -15.8

                       ↓ Fragmentation en segments

┌──────────────────────────────────────────────────────────────┐
│ Segment 0                                                    │
│ transmission_id=100, station_code=YUL, segment_num=0         │
│ is_final=0, priority=3, checksum=0x4A2B                      │
│ year=2026, month=2, day=15                                   │
│ hour=0, temperature=-18.3                                    │
│ raw_data="00 -18.3"                                          │
└──────────────────────────────────────────────────────────────┘

┌──────────────────────────────────────────────────────────────┐
│ Segment 1                                                    │
│ transmission_id=100, station_code=YUL, segment_num=1         │
│ is_final=0, priority=3, checksum=0x5C3D                      │
│ year=2026, month=2, day=15                                   │
│ hour=3, temperature=-19.5                                    │
│ raw_data="03 -19.5"                                          │
└──────────────────────────────────────────────────────────────┘

┌──────────────────────────────────────────────────────────────┐
│ Segment 2                                                    │
│ transmission_id=100, station_code=YUL, segment_num=2         │
│ is_final=0, priority=3, checksum=0x6D4E                      │
│ year=2026, month=2, day=15                                   │
│ hour=6, temperature=-20.1                                    │
│ raw_data="06 -20.1"                                          │
└──────────────────────────────────────────────────────────────┘

[...segments 3, 4...]

┌──────────────────────────────────────────────────────────────┐
│ Segment 5                                                    │
│ transmission_id=100, station_code=YUL, segment_num=5         │
│ is_final=1, priority=3, checksum=0x8F7A                      │
│ year=2026, month=2, day=15                                   │
│ hour=15, temperature=-15.8                                   │
│ raw_data="15 -15.8"                                          │
└──────────────────────────────────────────────────────────────┘
```

### Transmission

| Champ | Valeur |
|-------|--------|
| transmission_id | 100 |
| station_code | "YUL" |
| station_name | "Montreal/Pierre Elliott Trudeau Intl" |
| province | "QC" |
| year | 2026 |
| month | 2 |
| day | 15 |
| total_segments | 6 |
| received_segments | 6 |
| complete_data | Données reconstituées au format weatherstats |
| segments | [Segment0]→[Segment1]→[Segment2]→...→[Segment5] |

### Exemple de contenu de complete_data

Le champ `complete_data` contient l'intégralité du fichier météorologique reconstruit au format attendu par `weatherstats`. Chaque ligne se termine par `\n`.

```c
complete_data = "YUL\n2026-02-15\n00 -18.3\n03 -19.5\n06 -20.1\n09 -18.7\n12 -16.2\n15 -15.8\n"
```

### Déduction du total_segments

Le nombre total de segments **n'est pas connu à l'avance**, mais il peut être **déduit** lorsqu'on reçoit le dernier segment (celui avec `is_final = 1`).

```
Règle :

Si un segment a is_final=1 et segment_num=N, alors total_segments = N + 1

Exemple:
- Segment avec is_final=1 et segment_num=5
- Donc total_segments = 5 + 1 = 6
- Les segments attendus sont: 0, 1, 2, 3, 4, 5
```


## Fonctions API

### get_segment()

```c
/**
 * Lit le prochain Segment depuis le fichier d'entrée et le place dans le paramètre s.
 * Le champ raw_data du Segment est alloué dynamiquement.
 *
 * @param s: Pointeur vers le segment à remplir
 * @return: Le nombre de segments retournés (0 ou 1).
 *          Une valeur de 0 signifie qu'il n'y a plus de segments.
 */
int get_segment(Segment* s);
```

**Note d'implémentation** : Cette fonction peut être implémentée de différentes manières :
- Lecture depuis un fichier passé en paramètre au `main()`
- Lecture depuis `stdin` si aucun fichier n'est spécifié
- Utilisation d'une variable globale ou statique pour gérer le fichier ouvert

### transmission_verify()

```c
/**
 * Vérifie l'intégrité de la transmission avec les sommes de contrôle.
 * Valide également la cohérence temporelle et la complétude des données.
 *
 * @param t: Transmission à vérifier
 * @return: Zéro (0) si invalide, non nul sinon.
 */
int transmission_verify(const Transmission* t);
```

### transmission_commit()

```c
/**
 * Génère un fichier de données au format weatherstats pour la transmission.
 * Les transmissions doivent être commitées par ordre croissant de transmission_id.
 * Les fichiers générés sont placés dans le dossier data/synced/
 * Format du nom: <station_code>-<YYYYMMDD>.txt (ex: YUL-20260215.txt)
 *
 * @param t: Transmission à committer
 * @return: 1 si fichier créé avec succès, 0 sinon
 */
int transmission_commit(const Transmission* t);
```

### generate_weatherstats_report()

```c
/**
 * Exécute automatiquement weatherstats sur le fichier généré.
 * Génère les rapports summary, report et range.
 *
 * @param filename: Nom du fichier de données (ex: "YUL-20260215.txt")
 * @param output_dir: Dossier de sortie pour les rapports
 * @return: 1 si rapports générés avec succès, 0 sinon
 */
int generate_weatherstats_report(const char* filename, const char* output_dir);
```


## Calcul du checksum

Le checksum est calculé comme la somme de toutes les valeurs numériques et des codes ASCII des caractères du segment.

### Algorithme de calcul

```c
size_t calculate_checksum(const Segment *seg) {
   size_t sum = 0;
   
   // Ajouter les valeurs numériques
   sum += (size_t)seg->transmission_id;
   sum += (size_t)seg->segment_num;
   sum += (size_t)seg->year;
   sum += (size_t)seg->month;
   sum += (size_t)seg->day;
   sum += (size_t)seg->hour;
   sum += (size_t)(seg->temperature * 10.0); // Multiplier par 10 pour 1 décimale
   sum += (size_t)seg->priority;
   sum += (size_t)seg->is_final;
   
   // Ajouter les caractères du station_code
   for (int i = 0; seg->station_code[i] != '\0'; i++) {
      sum += (size_t)seg->station_code[i];
   }
   
   // Ajouter les caractères du raw_data
   if (seg->raw_data != NULL) {
      for (int i = 0; seg->raw_data[i] != '\0'; i++) {
         sum += (size_t)seg->raw_data[i];
      }
   }
   
   return sum;
}
```

**Important** : Les checksums dans les fichiers d'entrée sont fournis en **hexadécimal** (ex: `0x4A2B`). Votre programme doit calculer le checksum du segment reçu et le comparer avec la valeur fournie.


## Problèmes à résoudre

En raison des problèmes de connectivité réseau, les segments peuvent :

- Arriver dans le désordre (`segment_num` non séquentiel)
- Arriver en doublon (même `transmission_id`, `station_code` et `segment_num`)
- Avoir des chevauchements horaires (plusieurs segments pour la même heure)
- Plusieurs transmissions peuvent être entremêlées
- Les priorités doivent être respectées lors des fusions
- Les sommes de contrôle doivent être validées

Le logiciel doit :

1. Réassembler les segments en transmissions complètes
2. Utiliser `transmission_verify()` pour valider la reconstruction
3. Générer les fichiers via `transmission_commit()`
4. Appeler automatiquement `weatherstats` pour produire les analyses


## Format des données

### Fichier d'entrée (exemple)

```
Segment: transmission_id=100, station_code=YUL, segment_num=0, is_final=0, year=2026, month=2, day=15, hour=0, temperature=-18.3, priority=3, checksum=0x4A2B, raw_data=00 -18.3
Segment: transmission_id=100, station_code=YUL, segment_num=1, is_final=0, year=2026, month=2, day=15, hour=3, temperature=-19.5, priority=3, checksum=0x5C3D, raw_data=03 -19.5
Segment: transmission_id=100, station_code=YUL, segment_num=2, is_final=0, year=2026, month=2, day=15, hour=6, temperature=-20.1, priority=3, checksum=0x6D4E, raw_data=06 -20.1
Segment: transmission_id=100, station_code=YUL, segment_num=3, is_final=0, year=2026, month=2, day=15, hour=9, temperature=-18.7, priority=3, checksum=0x7E5F, raw_data=09 -18.7
Segment: transmission_id=100, station_code=YUL, segment_num=4, is_final=0, year=2026, month=2, day=15, hour=12, temperature=-16.2, priority=3, checksum=0x8F6A, raw_data=12 -16.2
Segment: transmission_id=100, station_code=YUL, segment_num=5, is_final=1, year=2026, month=2, day=15, hour=15, temperature=-15.8, priority=3, checksum=0x9A7B, raw_data=15 -15.8
```

### Fichier de sortie (data/synced/YUL-20260215.txt)

Ce fichier est au format attendu par `weatherstats` :

```
YUL
2026-02-15
00 -18.3
03 -19.5
06 -20.1
09 -18.7
12 -16.2
15 -15.8
```

### Fichier de synchronisation (sync_report.json)

```json
{
  "transmissions": [
    {
      "transmission_id": 100,
      "station_code": "YUL",
      "station_name": "Montreal/Pierre Elliott Trudeau Intl",
      "province": "QC",
      "date": "2026-02-15",
      "total_segments": 6,
      "received_segments": 6,
      "status": "COMPLETE",
      "checksum_valid": true,
      "output_file": "data/synced/YUL-20260215.txt",
      "segments": [
        {
          "segment_num": 0,
          "hour": 0,
          "temperature": -18.3,
          "priority": 3,
          "checksum": "0x4A2B"
        },
        {
          "segment_num": 1,
          "hour": 3,
          "temperature": -19.5,
          "priority": 3,
          "checksum": "0x5C3D"
        },
        {
          "segment_num": 2,
          "hour": 6,
          "temperature": -20.1,
          "priority": 3,
          "checksum": "0x6D4E"
        },
        {
          "segment_num": 3,
          "hour": 9,
          "temperature": -18.7,
          "priority": 3,
          "checksum": "0x7E5F"
        },
        {
          "segment_num": 4,
          "hour": 12,
          "temperature": -16.2,
          "priority": 3,
          "checksum": "0x8F6A"
        },
        {
          "segment_num": 5,
          "hour": 15,
          "temperature": -15.8,
          "priority": 3,
          "checksum": "0x9A7B"
        }
      ]
    }
  ]
}
```


## Compilation

```sh
make    # Nettoyer les fichiers objets et binaires, compile le projet, 
        # exécute tous les tests et génère la documentation html à partir du README.md
```

Options utiles :

```sh
make clean              # Nettoyer les fichiers objets et binaires
make compile            # Compiler à la fois `weather_sync` et `weatherstats` (du TP1)
make link               # Réaliser l'édition des liens de tous les binaires
make test-unit          # Lancer les tests CUnit
make test-func          # Lancer les tests Bats
make test-integration   # Tests d'intégration avec weatherstats
make test               # Lancer tous les tests
make doc                # Génère une documentation html sur le projet
```

**Important** : Vous pouvez ajouter d'autres cibles au besoin.


## Utilisation du logiciel

### Utilisation avec fichier ou stdin

```sh
# Lecture depuis un fichier passé en argument
./weather_sync segments.txt

# Lecture depuis stdin (redirection)
./weather_sync < segments.txt

# Lecture depuis un pipe
cat segments.txt | ./weather_sync
```

**Note** : Lorsqu'aucun argument n'est fourni, le programme lit depuis `stdin`.

### Mode standard (synchronisation)

```sh
./weather_sync segments.txt
```

Le logiciel :

1. Réassemble les segments
2. Génère les fichiers de données dans `data/synced/`
3. Écrit le rapport de synchronisation dans `sync_report.json`
4. Affiche un résumé sur `stdout`

**Exemple de sortie console :**

```
========================================
WEATHER DATA SYNCHRONIZATION
========================================
Date de traitement: 2026-02-21 11:30:22

Input file: segments.txt
Weatherstats analysis: DISABLED

Processing segments...
  ✓ Transmission 100 (YUL): 6/6 segments received
  ✓ Transmission 105 (YYZ): 8/8 segments received
  ✓ Transmission 110 (YVR): 5/5 segments received

Generating data files...
  ✓ data/synced/YUL-20260215.txt
  ✓ data/synced/YYZ-20260215.txt
  ✓ data/synced/YVR-20260215.txt

Synchronization complete!
Total transmissions: 3
Total segments processed: 19
Duplicates detected: 2
Conflicts resolved: 1

Report saved to: sync_report.json
========================================
```

### Mode statistiques

```sh
./weather_sync segments.txt -S stats.txt
```

Génère un fichier de statistiques détaillées (voir section "Statistiques produites").

### Mode intégration avec weatherstats

```sh
./weather_sync segments.txt --analyze
```

Après la synchronisation, exécute automatiquement `weatherstats` sur chaque fichier généré pour produire les rapports complets.

**Exemple d'exécution :**

```
========================================
WEATHER DATA SYNCHRONIZATION
========================================
Date de traitement: 2026-02-21 11:30:22

Input file: segments.txt
Weatherstats analysis: ENABLED

Processing segments...
  ✓ Transmission 100 (YUL): 6/6 segments received
  ✓ Transmission 105 (YYZ): 8/8 segments received
  ✓ Transmission 110 (YVR): 5/5 segments received

Generating data files...
  ✓ data/synced/YUL-20260215.txt
  ✓ data/synced/YYZ-20260215.txt
  ✓ data/synced/YVR-20260215.txt

Synchronization complete!
Total transmissions: 3
Total segments processed: 19
Duplicates detected: 2
Conflicts resolved: 1

Rapports weatherstats générés: 9
  - Summary: 3 rapports
  - Report: 3 rapports
  - Range: 3 rapports
 
Détails des rapports:
  - reports/YUL-20260215-summary.txt
  - reports/YUL-20260215-report.txt
  - reports/YUL-20260215-range.txt
  - reports/YYZ-20260215-summary.txt
  - reports/YYZ-20260215-report.txt
  - reports/YYZ-20260215-range.txt
  - reports/YVR-20260216-summary.txt
  - reports/YVR-20260216-report.txt
  - reports/YVR-20260216-range.txt

Report saved to: sync_report.json
All reports generated successfully!
========================================
``` 


## Modes d'exécution

```
Mode 1 : Standard (reconstruction uniquement)
  ./weather_sync segments.txt
  → Réassemble les segments
  → Génère les fichiers dans data/synced/
  → Génère sync_report.json
  → Affiche résumé sur stdout

Mode 2 : Avec statistiques
  ./weather_sync segments.txt -S stats.txt
  → Fait tout comme Mode 1
  → + Génère le fichier de statistiques détaillées
  → NE génère PAS les rapports weatherstats

Mode 3 : Avec analyse weatherstats
  ./weather_sync segments.txt --analyze
  → Fait tout comme Mode 1
  → + Exécute weatherstats sur chaque fichier généré
  → NE génère PAS le fichier de statistiques

Mode 4 : Complet (statistiques + analyse)
  ./weather_sync segments.txt -S stats.txt --analyze
  → Fait tout : reconstruction + stats + rapports weatherstats
```


## Statistiques produites

Le fichier de statistiques contient :

- Nombre total de segments reçus
- Nombre de segments en doublon
- Nombre de transmissions avec chevauchements horaires
- Pour chaque transmission avec chevauchement : nombre de conflits et résolution
- Nombre de transmissions sans chevauchement
- Transmission avec le plus grand nombre de segments
- Nombre total de transmissions reconstruites
- Statistiques par station (segments reçus, priorité moyenne)
- Temps de traitement
- Taux de succès de validation des checksums
- **(Uniquement si `--analyze`)** Liste des rapports weatherstats générés

### Exemple 1 : SUCCESS (sans --analyze)

```
=======================================
STATISTIQUES DE SYNCHRONISATION 
=======================================
Date de traitement: 2026-02-21 09:45:32

Input file: segments.txt
Weatherstats analysis: DISABLED

Segments reçus: 36
Segments dupliqués: 0
Segments invalides (checksum): 0

Transmissions avec chevauchements: 0

Transmissions sans chevauchement: 5

Transmission avec le plus de segments: ID 115 (YYC) - 10 segments

Transmissions totales: 5
Transmissions complètes: 5
Transmissions incomplètes: 0

Statistiques par station:
  - YUL (Montreal/Pierre Elliott Trudeau Intl, QC): 6 segments, priorité moyenne: 3.0
  - YYZ (Toronto/Lester B. Pearson Intl, ON): 8 segments, priorité moyenne: 3.0
  - YVR (Vancouver Intl, BC): 5 segments, priorité moyenne: 3.0
  - YYC (Calgary Intl, AB): 10 segments, priorité moyenne: 3.0
  - YQB (Quebec/Jean Lesage Intl, QC): 7 segments, priorité moyenne: 3.0

Validation checksums:
  - Valides: 36 (100.0%)
  - Invalides: 0 (0.0%)

Temps de traitement: 0.028 secondes

Fichiers générés: 5
  - data/synced/YUL-20260215.txt
  - data/synced/YYZ-20260215.txt
  - data/synced/YVR-20260216.txt
  - data/synced/YYC-20260216.txt
  - data/synced/YQB-20260217.txt

Status global: SUCCESS (Toutes les transmissions complètes)
=======================================
```

### Exemple 2 : PARTIAL_SUCCESS (sans --analyze)

```
=======================================
STATISTIQUES DE SYNCHRONISATION
=======================================
Date de traitement: 2026-02-21 11:30:22

Input file: segments.txt
Weatherstats analysis: DISABLED

Segments reçus: 68
Segments dupliqués: 3
Segments invalides (checksum): 1
 
Transmissions avec chevauchements: 1
  - Transmission ID 105 (YYZ): 1 conflit résolu
    • Heure 12: Priorité 4 > Priorité 3
 
Transmissions sans chevauchement: 16
 
Transmission avec le plus de segments: ID 115 (YYC) - 10 segments
 
Transmissions totales: 20
Transmissions complètes: 17
Transmissions incomplètes: 3
  - Transmission ID 130 (YHZ): 5/6 segments (83.3%)
  - Transmission ID 135 (YWG): 6/8 segments (75.0%)
  - Transmission ID 140 (YXE): 7/9 segments (77.8%)
 
Statistiques par station:
  - YUL (Montreal/Pierre Elliott Trudeau Intl, QC): 6 segments, priorité moyenne: 3.0
  - YYZ (Toronto/Lester B. Pearson Intl, ON): 8 segments, priorité moyenne: 3.5
  - YVR (Vancouver Intl, BC): 5 segments, priorité moyenne: 3.0
  - YYC (Calgary Intl, AB): 10 segments, priorité moyenne: 3.0
  - YQB (Quebec/Jean Lesage Intl, QC): 7 segments, priorité moyenne: 3.0
  - YOW (Ottawa/Macdonald-Cartier Intl, ON): 9 segments, priorité moyenne: 3.1
  - YEG (Edmonton Intl, AB): 6 segments, priorité moyenne: 2.9
  - YYJ (Victoria Intl, BC): 5 segments, priorité moyenne: 3.2
  - YQR (Regina Intl, SK): 4 segments, priorité moyenne: 2.8
  - YYT (St. John's Intl, NL): 7 segments, priorité moyenne: 3.4
  - YQM (Greater Moncton Intl, NB): 4 segments, priorité moyenne: 3.1
  - YDF (Deer Lake, NL): 3 segments, priorité moyenne: 2.7
  - YHZ (Halifax/Stanfield Intl, NS): 5 segments, priorité moyenne: 2.8
  - YWG (Winnipeg/Richardson Intl, MB): 6 segments, priorité moyenne: 2.9
  - YXE (Saskatoon/John G. Diefenbaker Intl, SK): 7 segments, priorité moyenne: 3.0
  - YLW (Kelowna Intl, BC): 4 segments, priorité moyenne: 3.2
  - YFC (Fredericton Intl, NB): 3 segments, priorité moyenne: 2.9
  - YQG (Windsor Intl, ON): 5 segments, priorité moyenne: 3.3
  - YXU (London Intl, ON): 4 segments, priorité moyenne: 3.1
  - YZF (Yellowknife, NT): 3 segments, priorité moyenne: 2.6
 
Validation checksums:
  - Valides: 67 (98.5%)
  - Invalides: 1 (1.5%)
 
Temps de traitement: 0.053 secondes
 
Fichiers générés: 17
  - data/synced/YUL-20260215.txt
  - data/synced/YYZ-20260215.txt
  - data/synced/YVR-20260216.txt
  - data/synced/YYC-20260216.txt
  - data/synced/YQB-20260217.txt
  - data/synced/YOW-20260218.txt
  - data/synced/YEG-20260219.txt
  - data/synced/YYJ-20260220.txt
  - data/synced/YQR-20260221.txt
  - data/synced/YYT-20260215.txt
  - data/synced/YQM-20260216.txt
  - data/synced/YDF-20260217.txt
  - data/synced/YLW-20260218.txt
  - data/synced/YFC-20260219.txt
  - data/synced/YQG-20260220.txt
  - data/synced/YXU-20260221.txt
  - data/synced/YZF-20260215.txt
 
Status global: PARTIAL_SUCCESS (17/20 transmissions complètes, 85.0%)
=======================================
```

### Exemple 3 : PARTIAL_SUCCESS (avec --analyze)

```
=======================================
STATISTIQUES DE SYNCHRONISATION 
=======================================
Date de traitement: 2026-02-21 11:30:22

Input file: segments.txt
Weatherstats analysis: ENABLED

Segments reçus: 68
Segments dupliqués: 3
Segments invalides (checksum): 1
 
Transmissions avec chevauchements: 1
  - Transmission ID 105 (YYZ): 1 conflit résolu
    • Heure 12: Priorité 4 > Priorité 3
 
Transmissions sans chevauchement: 16
 
Transmission avec le plus de segments: ID 115 (YYC) - 10 segments
 
Transmissions totales: 20
Transmissions complètes: 17
Transmissions incomplètes: 3
  - Transmission ID 130 (YHZ): 5/6 segments (83.3%)
  - Transmission ID 135 (YWG): 6/8 segments (75.0%)
  - Transmission ID 140 (YXE): 7/9 segments (77.8%)
 
Statistiques par station:
  - YUL (Montreal/Pierre Elliott Trudeau Intl, QC): 6 segments, priorité moyenne: 3.0
  - YYZ (Toronto/Lester B. Pearson Intl, ON): 8 segments, priorité moyenne: 3.5
  - YVR (Vancouver Intl, BC): 5 segments, priorité moyenne: 3.0
  - YYC (Calgary Intl, AB): 10 segments, priorité moyenne: 3.0
  - YQB (Quebec/Jean Lesage Intl, QC): 7 segments, priorité moyenne: 3.0
  - YOW (Ottawa/Macdonald-Cartier Intl, ON): 9 segments, priorité moyenne: 3.1
  - YEG (Edmonton Intl, AB): 6 segments, priorité moyenne: 2.9
  - YYJ (Victoria Intl, BC): 5 segments, priorité moyenne: 3.2
  - YQR (Regina Intl, SK): 4 segments, priorité moyenne: 2.8
  - YYT (St. John's Intl, NL): 7 segments, priorité moyenne: 3.4
  - YQM (Greater Moncton Intl, NB): 4 segments, priorité moyenne: 3.1
  - YDF (Deer Lake, NL): 3 segments, priorité moyenne: 2.7
  - YHZ (Halifax/Stanfield Intl, NS): 5 segments, priorité moyenne: 2.8
  - YWG (Winnipeg/Richardson Intl, MB): 6 segments, priorité moyenne: 2.9
  - YXE (Saskatoon/John G. Diefenbaker Intl, SK): 7 segments, priorité moyenne: 3.0
  - YLW (Kelowna Intl, BC): 4 segments, priorité moyenne: 3.2
  - YFC (Fredericton Intl, NB): 3 segments, priorité moyenne: 2.9
  - YQG (Windsor Intl, ON): 5 segments, priorité moyenne: 3.3
  - YXU (London Intl, ON): 4 segments, priorité moyenne: 3.1
  - YZF (Yellowknife, NT): 3 segments, priorité moyenne: 2.6
 
Validation checksums:
  - Valides: 67 (98.5%)
  - Invalides: 1 (1.5%)
 
Temps de traitement: 0.053 secondes
Débit moyen: 1283 segments/seconde
 
Fichiers générés: 17
  - data/synced/YUL-20260215.txt
  - data/synced/YYZ-20260215.txt
  - data/synced/YVR-20260216.txt
  - data/synced/YYC-20260216.txt
  - data/synced/YQB-20260217.txt
  - data/synced/YOW-20260218.txt
  - data/synced/YEG-20260219.txt
  - data/synced/YYJ-20260220.txt
  - data/synced/YQR-20260221.txt
  - data/synced/YYT-20260215.txt
  - data/synced/YQM-20260216.txt
  - data/synced/YDF-20260217.txt
  - data/synced/YLW-20260218.txt
  - data/synced/YFC-20260219.txt
  - data/synced/YQG-20260220.txt
  - data/synced/YXU-20260221.txt
  - data/synced/YZF-20260215.txt
 
Rapports weatherstats générés: 51
  - Summary: 17 rapports
  - Report: 17 rapports
  - Range: 17 rapports
 
Détails des rapports:
  - reports/YUL-20260215-summary.txt
  - reports/YUL-20260215-report.txt
  - reports/YUL-20260215-range.txt
  - reports/YYZ-20260215-summary.txt
  - reports/YYZ-20260215-report.txt
  - reports/YYZ-20260215-range.txt
  - reports/YVR-20260216-summary.txt
  - reports/YVR-20260216-report.txt
  - reports/YVR-20260216-range.txt
  - reports/YYC-20260216-summary.txt
  - reports/YYC-20260216-report.txt
  - reports/YYC-20260216-range.txt
  - reports/YQB-20260217-summary.txt
  - reports/YQB-20260217-report.txt
  - reports/YQB-20260217-range.txt
  - reports/YOW-20260218-summary.txt
  - reports/YOW-20260218-report.txt
  - reports/YOW-20260218-range.txt
  - reports/YEG-20260219-summary.txt
  - reports/YEG-20260219-report.txt
  - reports/YEG-20260219-range.txt
  - reports/YYJ-20260220-summary.txt
  - reports/YYJ-20260220-report.txt
  - reports/YYJ-20260220-range.txt
  - reports/YQR-20260221-summary.txt
  - reports/YQR-20260221-report.txt
  - reports/YQR-20260221-range.txt
  - reports/YYT-20260215-summary.txt
  - reports/YYT-20260215-report.txt
  - reports/YYT-20260215-range.txt
  - reports/YQM-20260216-summary.txt
  - reports/YQM-20260216-report.txt
  - reports/YQM-20260216-range.txt
  - reports/YDF-20260217-summary.txt
  - reports/YDF-20260217-report.txt
  - reports/YDF-20260217-range.txt
  - reports/YLW-20260218-summary.txt
  - reports/YLW-20260218-report.txt
  - reports/YLW-20260218-range.txt
  - reports/YFC-20260219-summary.txt
  - reports/YFC-20260219-report.txt
  - reports/YFC-20260219-range.txt
  - reports/YQG-20260220-summary.txt
  - reports/YQG-20260220-report.txt
  - reports/YQG-20260220-range.txt
  - reports/YXU-20260221-summary.txt
  - reports/YXU-20260221-report.txt
  - reports/YXU-20260221-range.txt
  - reports/YZF-20260215-summary.txt
  - reports/YZF-20260215-report.txt
  - reports/YZF-20260215-range.txt
 
Status global: PARTIAL_SUCCESS (17/20 transmissions complètes, 85.0%)
=======================================
```

### Status possibles

```c
typedef enum {
   STATUS_SUCCESS,
   STATUS_PARTIAL_SUCCESS,
   STATUS_WARNING,
   STATUS_FAILURE,
   STATUS_CORRUPTED
} GlobalStatus;
```

#### Status global: SUCCESS

**Conditions (TOUTES doivent être vraies):**

1. TOUTES les transmissions reçues sont complètes (100%)
2. Aucune erreur fatale (allocation mémoire, I/O)
3. Taux de validation checksum ≥ 95%
4. Aucune transmission avec données corrompues

**Exemple:**

```
Status global: SUCCESS (Toutes les transmissions complètes)
```

#### Status global: PARTIAL_SUCCESS

**Conditions:**

1. Au moins 80% des transmissions sont complètes
2. Taux de validation checksum ≥ 90%
3. Aucune erreur fatale

**Exemple:**

```
Status global: PARTIAL_SUCCESS (15/17 transmissions complètes, 88.2%)
```

#### Status global: WARNING

**Conditions:**

1. Entre 50% et 80% des transmissions complètes OU
2. Taux de validation checksum entre 80% et 90% OU
3. Nombreux conflits de priorité (> 20% des segments)

**Exemple:**

```
Status global: WARNING (12/20 transmissions complètes, 60%)
```

#### Status global: FAILURE

**Conditions:**

1. Moins de 50% des transmissions complètes OU
2. Taux de validation checksum < 80% OU
3. Erreur fatale système

**Exemple:**

```
Status global: FAILURE (3/15 transmissions complètes, 20%)
```

#### Status global: CORRUPTED

**Conditions:**

1. Données incohérentes détectées (doublons avec données différentes) OU
2. Checksums systématiquement invalides (> 50% d'échecs)

**Exemple:**

```
Status global: CORRUPTED (Segments avec données conflictuelles détectés)
```

#### Status global: Tableau récapitulatif 

| Taux de complétude | Taux checksum | Status |
|-------------------|---------------|--------|
| 100% | ≥ 95% | **SUCCESS** |
| 80-99% | ≥ 90% | **PARTIAL_SUCCESS** |
| 50-79% | ≥ 80% | **WARNING** |
| < 50% | Quelconque | **FAILURE** |
| Quelconque | < 80% | **FAILURE** |
| Doublons avec données différentes | Quelconque | **CORRUPTED** |



## Exigences techniques et normes de codage

- Langage : C (Standard à partir de C99)
- Indentation : 3 espaces (pas de tabulations)
- Variables et fonctions en `snake_case`
- Fonctions : Bien nommées et commentées (Docstring)
- Code modulaire (header `.h`, fichiers `.c`) : **minimum 8 modules distincts**
- Les erreurs système doivent être gérées correctement
- Serveur de compilation: java.labunix.uqam.ca (CodeMS et mot de passe requis)
- Utilisation de branches avec `merge request`
- Couverture de test ≥ 80%
- CI via `.gitlab-ci.yml`
- La structure de données utilisée pour assembler les segments et les transmissions doit être une liste simplement chaînée (allouée dynamiquement)
- Les champs `raw_data` des segments et `complete_data` des transmissions doivent être alloués dynamiquement
- Fournir un Makefile qui exprime les dépendances de façon complète
- Compilation : Sans erreur et sans avertissement
- Fournir un fichier `.gitignore` en fonction de votre environnement de développement
- **Réutilisation du code TP1** : Le programme `weatherstats` du TP1 doit être intégré au projet
- Complétez le fichier `README.md` en respectant le format Markdown.

### Modules attendus (minimum 8)

Exemples de modules distincts à créer :

1. **segment.c/h** : Gestion des segments (lecture, allocation, libération)
2. **transmission.c/h** : Gestion des transmissions (création, ajout de segments, tri)
3. **checksum.c/h** : Validation des checksums
4. **priority.c/h** : Résolution des conflits de priorité et chevauchements
5. **json_writer.c/h** : Génération des fichiers JSON
6. **weatherstats_integration.c/h** : Intégration avec weatherstats (optionnel mais recommandé)
7. **statistics.c/h** : Génération des statistiques (optionnel mais recommandé)
8. **weather_sync.c** : Programme principal

**Note:** Vous devez avoir au minimum 5 modules distincts (en plus du programme principal). Vous pouvez en créer davantage selon votre conception.


## Gestion des erreurs

Le programme gère les erreurs suivantes :

- Allocation mémoire : Vérification de toutes les allocations dynamiques
- Segments invalides : transmission_id incohérents, numéros de séquence manquants
- Checksum invalide : Données corrompues détectées
- Conflits de priorité non résolus
- Fichiers : Échec d'ouverture/écriture
- Format JSON : Erreurs de génération du fichier de sortie
- Erreurs d'intégration avec weatherstats

### Codes de retour

```c
typedef enum {
   SUCCESS = 0,                    // Opération réussie sans erreur
   ERROR_MEMORY_ALLOCATION = 1,    // Échec d'allocation mémoire (malloc/calloc)
   ERROR_INVALID_SEGMENT = 2,      // Segment invalide ou données corrompues
   ERROR_FILE_ACCESS = 3,          // Problème d'accès aux fichiers (lecture/écriture)
   ERROR_JSON_FORMAT = 4,          // Erreur lors de la génération du format JSON
   ERROR_DUPLICATE_SEGMENT = 5,    // Segment en doublon détecté
   ERROR_CHECKSUM_FAILED = 6,      // Validation checksum échouée
   ERROR_PRIORITY_CONFLICT = 7,    // Conflit de priorité non résolvable
   ERROR_WEATHERSTATS = 8          // Erreur lors de l'exécution de weatherstats
} ReturnCode;
```


## Tests

- Tests unitaires avec `CUnit` dans le dossier `tests/unit/`
- Tests fonctionnels avec `bats` dans `tests/bats/`
- Tests d'intégration avec `weatherstats` dans `tests/integration/`
- Objectif de couverture : 80%
- La qualité du code de test et la pertinence des tests seront évaluées

### Tests unitaires (CUnit)

- Tests des structures de données (listes chaînées)
- Tests d'allocation/libération mémoire
- Tests de reconstruction de transmissions
- Tests de résolution de conflits de priorité
- Tests de validation des checksums
- Tests de gestion des erreurs

### Tests fonctionnels (Bats)

- Tests d'exécution complète
- Tests avec différents formats d'entrée
- Tests de génération de statistiques
- Tests de cas d'erreur
- Tests de génération de fichiers

### Tests d'intégration

Les tests d'intégration vérifient que **le pipeline complet fonctionne correctement** : depuis la lecture des segments fragmentés jusqu'à la génération des rapports weatherstats finaux.

Ces tests vérifient :
1. `weather_sync` lit et réassemble les segments
2. `weather_sync` génère des fichiers au format correct
3. `weatherstats` (du TP1) peut lire ces fichiers
4. `weatherstats` produit les rapports attendus
5. Le contenu des rapports est correct

### Exécution des tests

```sh
make test-unit              # Tests unitaires uniquement
make test-func              # Tests fonctionnels uniquement
make test-integration       # Tests d'intégration avec weatherstats
make test                   # Tous les tests
make coverage               # Couverture de code (objectif: 80%)
```


## Dépôt GitLab

### Configuration du dépôt

- Nom du dépôt : **h26-inf3135-tp2** (exactement)
- URL : `https://gitlab.info.uqam.ca/utilisateur/h26-inf3135-tp2` où `utilisateur` doit être remplacé par votre identifiant
- Visibilité : **Privé** (`Pénalité : -50%`)
- Accès Maintainer : `@senayah.kossiwa_dziwodona` et `@dogny_g` (`Pénalité : -50%`)
- Votre dépôt doit être un `fork` de ce projet
- Ce travail peut être réalisé **individuellement** ou en **équipe de 2 membres**.

### Structure minimale du dépôt

```sh
h26-tp2-inf3135/
├── README.md
├── Makefile
├── .gitignore
├── .gitlab-ci.yml
│
├── src/
│   ├── weather_sync.c          # Programme principal
│   ├── segment.c               # Gestion des segments
│   ├── transmission.c          # Gestion des transmissions
│   ├── checksum.c              # Validation checksums
│   ├── priority.c              # Résolution des conflits
│   ├── json_writer.c           # Génération JSON
│   ├── statistics.c            # Génération des statistiques
│   └── weatherstats_integration.c  # Intégration avec weatherstats
│
├── include/
│   ├── segment.h
│   ├── transmission.h
│   ├── checksum.h
│   ├── priority.h
│   ├── json_writer.h
│   ├── statistics.h
│   └── weatherstats_integration.h
│
├── weatherstats/               # Code du TP1 (submodule ou copie)
│   ├── weatherstats.c
│   ├── Makefile
│   └── ...
│
├── data/
│   ├── stations_db.txt         # Base de données des stations (TP1)
│   ├── segments/               # Fichiers de segments d'exemple
│   │   ├── test1_simple.txt
│   │   ├── test2_overlap.txt
│   │   └── ...
│   └── synced/                 # Fichiers générés (créé automatiquement)
│
├── reports/                    # Rapports weatherstats (créé automatiquement)
│
├── tests/
│   ├── unit/                   # Tests unitaires CUnit
│   │   ├── test_segment.c
│   │   ├── test_transmission.c
│   │   ├── test_checksum.c
│   │   └── test_priority.c
│   │
│   ├── bats/                   # Tests fonctionnels Bats
│   │   ├── test_parsing.bats
│   │   ├── test_reconstruction.bats
│   │   ├── test_validation.bats
│   │   └── test_output.bats
│   │
│   └── integration/            # Tests d'intégration
│       ├── test_weatherstats_integration.bats
│       ├── test_pipeline.bats
│       └── fixtures/
│           ├── segments_simple.txt
│           ├── segments_complex.txt
│           └── expected_outputs/
│
├── examples/                   # Exemples de données
│   ├── valid/
│   │   ├── simple_transmission.txt
│   │   ├── multiple_transmissions.txt
│   │   ├── overlapping_segments.txt
│   │   └── ...
│   │
│   └── invalid/
│       ├── invalid_checksum.txt
│       ├── missing_segments.txt
│       ├── duplicate_segments.txt
│       └── ...
│
└── stats.txt                   # Fichier de statistiques (généré)
```


## Barème (Total: 100 points)

| Critère | Points | Détails |
|---------|--------|-------------|
| **Fonctionnalité** | 50 | Programme compile et affiche les résultats attendus |
| **Utilisation de Git** | 10 | Commits atomiques, branches, merge requests, messages clairs |
| **Tests** | 20 | CUnit, Bats et intégration, pertinence, couverture ≥ 80% |
| **Qualité/Documentation/CI** | 20 | README.md, Makefile, GitLab-CI, qualité du code, modularité |
| **TOTAL** | **100** | **100%** |

### Détails des critères
 
#### Fonctionnalité (50 points)
 
| Sous-critère | Points |
|--------------|--------|
| Lecture et parsing des segments | 10 |
| Réassemblage correct des transmissions | 15 |
| Gestion des conflits et doublons | 10 |
| Génération des fichiers de sortie | 10 |
| Intégration avec weatherstats | 5 |
 
#### Utilisation de Git (10 points)
 
| Sous-critère | Points |
|--------------|--------|
| Commits atomiques et messages clairs | 4 |
| Utilisation de branches et merge requests | 4 |
| Fichier .gitignore approprié | 2 |
 
#### Tests (20 points)
 
| Sous-critère | Points |
|--------------|--------|
| Tests unitaires (CUnit) | 8 |
| Tests fonctionnels (Bats) | 6 |
| Tests d'intégration | 4 |
| Couverture ≥ 80% | 2 |
 
#### Qualité/Documentation/CI (20 points)
 
| Sous-critère | Points |
|--------------|--------|
| README.md complet | 4 |
| Makefile correct avec toutes les cibles | 4 |
| GitLab-CI fonctionnel | 5 |
| Modularité (≥ 8 modules) | 4 |
| Qualité du code (lisibilité, style) | 3 |


## Remise

- Dépôt GitLab : `https://gitlab.info.uqam.ca/<utilisateur>/h26-inf3135-tp2`
- Branche `master` sera celle corrigée
- Remise automatique le **29 mars 2026 à 23h55**
- **Important** : Tous les commits après cette date ne seront pas considérés
