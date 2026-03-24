#ifndef STATISTICS_H
#define STATISTICS_H

#include "transmission.h"

typedef enum {
   STATUS_SUCCESS,
   STATUS_PARTIAL_SUCCESS,
   STATUS_WARNING,
   STATUS_FAILURE,
   STATUS_CORRUPTED
} GlobalStatus;

typedef enum {
   SUCCESS = 0,
   ERROR_MEMORY_ALLOCATION = 1,
   ERROR_INVALID_SEGMENT = 2,
   ERROR_FILE_ACCESS = 3,
   ERROR_JSON_FORMAT = 4,
   ERROR_DUPLICATE_SEGMENT = 5,
   ERROR_CHECKSUM_FAILED = 6,
   ERROR_PRIORITY_CONFLICT = 7,
   ERROR_WEATHERSTATS = 8
} ReturnCode;

typedef struct {
   int total_segments;
   int duplicates;
   int invalid_checksums;
   int conflicts_resolved;
   int corrupted;
   double processing_time;
} SyncStats;

/*
 * Affiche le resume de synchronisation sur stdout.
 */
void print_summary(const char *fichier_entree, int analyser,
                   TransmissionNode *tete, SyncStats *statistiques);

/*
 * Ecrit les statistiques detaillees dans un fichier.
 * Retourne 1 si succes, 0 sinon.
 */
int write_statistics(const char *nom_fichier, const char *fichier_entree,
                     int analyser, TransmissionNode *tete, SyncStats *statistiques);

/*
 * Determine le status global de la synchronisation.
 */
GlobalStatus determine_status(TransmissionNode *tete, SyncStats *statistiques);

#endif
