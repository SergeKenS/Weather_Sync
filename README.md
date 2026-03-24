# Tp2 - Hiver 2026 : Synchronisation de données météorologiques distribuées

## Identification

- Nom : [Votre nom]
- Code permanent : [Votre code permanent]
- Courriel : [Votre courriel UQAM]
- Cours : INF3135 - Construction et maintenance de logiciels
- Session : Hiver 2026

## Description

Ce programme (`weather_sync`) lit des segments de données météorologiques
fragmentées, les réassemble en transmissions complètes, résout les conflits
de priorité et les doublons, puis génère des fichiers de données synchronisées.
Il peut aussi exécuter `weatherstats` (TP1) sur les fichiers générés pour
produire des rapports d'analyse.

## Compilation

### Prérequis

- GCC (C99)
- Make
- libcunit1-dev (pour les tests unitaires)
- bats (inclus dans le dépôt, pour les tests fonctionnels)

Installation de CUnit sur Ubuntu/WSL :

```sh
sudo apt-get install libcunit1-dev
```

### Instructions

```sh
make          # Compile tout le projet (weather_sync + weatherstats)
make clean    # Supprime les fichiers objets et les binaires
```

### Commandes Make disponibles

| Commande              | Description                                |
|-----------------------|--------------------------------------------|
| `make`                | Compile le projet complet                  |
| `make clean`          | Supprime les fichiers objets et binaires   |
| `make test`           | Lance tous les tests                       |
| `make test-unit`      | Lance les tests unitaires (CUnit)          |
| `make test-func`      | Lance les tests fonctionnels (bats)        |
| `make test-integration` | Lance les tests d'intégration (bats)     |
| `make doc`            | Génère la documentation HTML (pandoc)      |

## Utilisation

### Synopsis

```sh
./weather_sync [fichier] [-S fichier_stats] [--analyze]
```

- `fichier` : fichier de segments en entrée (stdin si omis)
- `-S fichier_stats` : génère un fichier de statistiques détaillées
- `--analyze` : exécute weatherstats sur les fichiers synchronisés

### Commandes disponibles

```sh
./weather_sync data/segments/test1_simple.txt
./weather_sync data/segments/test1_simple.txt -S stats.txt
./weather_sync data/segments/test1_simple.txt --analyze
./weather_sync data/segments/test1_simple.txt --analyze -S stats.txt
cat data/segments/test1_simple.txt | ./weather_sync
```

**Exemple de sortie:**

```
========================================
WEATHER DATA SYNCHRONIZATION
========================================
Date de traitement: 2026-03-23 20:43:29

Input file: data/segments/test1_simple.txt
Weatherstats analysis: DISABLED

Processing segments...
  [OK] Transmission 100 (YUL): 6/6 segments received

Generating data files...
  [OK] data/synced/YUL-20260215.txt

Synchronization complete!
Total transmissions: 1
Total segments processed: 6
Duplicates detected: 0
Conflicts resolved: 0

Report saved to: sync_report.json
========================================
```

## Format des données

### Structure des fichiers

Chaque ligne du fichier d'entrée représente un segment au format :

```
Segment: transmission_id=ID, station_code=CODE, segment_num=NUM,
is_final=0|1, year=YYYY, month=MM, day=DD, hour=HH,
temperature=TEMP, priority=PRIO, checksum=0xHEX, raw_data=DONNEES
```

### Exemples

```
Segment: transmission_id=100, station_code=YUL, segment_num=0, is_final=0,
year=2026, month=2, day=15, hour=0, temperature=-18.3, priority=3,
checksum=0xA1C, raw_data=00 -18.3
```

### Règles de validation

- Le checksum est calculé en additionnant les champs numériques, les
  caractères du code station et les caractères des données brutes
- Les segments avec un checksum invalide sont ignorés
- En cas de conflit (même heure), la priorité la plus haute l'emporte
- Si même priorité, le segment_num le plus élevé l'emporte
- Si données identiques, c'est un doublon (ignoré)
- Sinon, la transmission est marquée corrompue

## Codes d'erreur

| Code | Constante                | Description                        |
|------|--------------------------|------------------------------------|
| 0    | SUCCESS                  | Exécution réussie                  |
| 1    | ERROR_MEMORY_ALLOCATION  | Erreur d'allocation mémoire        |
| 2    | ERROR_INVALID_SEGMENT    | Segment invalide                   |
| 3    | ERROR_FILE_ACCESS        | Fichier inaccessible               |
| 4    | ERROR_JSON_FORMAT        | Erreur de format JSON              |
| 5    | ERROR_DUPLICATE_SEGMENT  | Segment dupliqué                   |
| 6    | ERROR_CHECKSUM_FAILED    | Échec de validation du checksum    |
| 7    | ERROR_PRIORITY_CONFLICT  | Conflit de priorité                |
| 8    | ERROR_WEATHERSTATS       | Erreur d'exécution de weatherstats |

## Architecture

Le projet est organisé en 8 modules :

```
src/
  weather_sync.c              Programme principal
  segment.c                   Lecture et gestion des segments
  transmission.c              Réassemblage des transmissions
  checksum.c                  Calcul et validation des checksums
  priority.c                  Résolution des conflits de priorité
  json_writer.c               Génération du rapport JSON
  statistics.c                Statistiques et rapport texte
  weatherstats_integration.c  Intégration avec weatherstats (TP1)

include/
  segment.h                   En-têtes pour segment.c
  transmission.h              En-têtes pour transmission.c
  checksum.h                  En-têtes pour checksum.c
  priority.h                  En-têtes pour priority.c
  json_writer.h               En-têtes pour json_writer.c
  statistics.h                En-têtes pour statistics.c
  weatherstats_integration.h  En-têtes pour weatherstats_integration.c

tests/
  test_unit.c                 Tests unitaires CUnit (41 tests)
  test_fonctionnel.bats       Tests fonctionnels bats (26 tests)
  test_integration.bats       Tests d'intégration bats (12 tests)
```

## Tests

Le projet inclut une suite de tests automatisés (79 tests au total).

### Lancer tous les tests

```sh
make test
```

### Lancer des tests spécifiques

```sh
make test-unit           # 41 tests unitaires CUnit
make test-func           # 26 tests fonctionnels bats
make test-integration    # 12 tests d'intégration bats
```

Les tests unitaires couvrent les modules : checksum, priority, segment,
transmission, statistics et json_writer.

Les tests fonctionnels vérifient le comportement du programme complet :
entrées valides, vides, inexistantes, conflits, doublons, checksums
invalides, transmissions incomplètes.

Les tests d'intégration vérifient l'interaction avec weatherstats via
l'option --analyze.

## Limitations connues

- Le programme ne supporte pas les segments sur plusieurs lignes
- La taille maximale d'une transmission est limitée à 8192 caractères
- Le nombre maximum de conflits par transmission est de 24
- Les températures négatives utilisent une conversion non-standard
  vers size_t pour le calcul du checksum

## Références

- [CUnit](http://cunit.sourceforge.net/) - Framework de tests unitaires en C
- [Bats](https://github.com/bats-core/bats-core) - Framework de tests Bash
- Énoncé du TP2 INF3135 Hiver 2026
