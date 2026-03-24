#ifndef TRANSMISSION_H
#define TRANSMISSION_H

#include "segment.h"

#define MAX_CONFLICTS_PER_TRANS 24

#define ADD_OK            0
#define ADD_CONFLICT      1
#define ADD_DUPLICATE     2
#define ADD_CORRUPTED     3
#define ADD_ERROR        -1

typedef struct {
   int hour;
   int winning_priority;
   int losing_priority;
} ConflictInfo;

typedef struct {
   int          transmission_id;
   char         station_code[5];
   char         station_name[100];
   char         province[3];
   int          year;
   int          month;
   int          day;
   int          total_segments;
   int          received_segments;
   char        *complete_data;
   SegmentNode *segments;
} Transmission;

typedef struct TransmissionNode {
   Transmission data;
   int num_conflicts;
   ConflictInfo conflicts[MAX_CONFLICTS_PER_TRANS];
   int is_corrupted;
   struct TransmissionNode *next;
} TransmissionNode;

/*
 * Trouve la transmission avec l'identifiant donne ou en cree une nouvelle.
 * La liste reste triee par transmission_id.
 */
TransmissionNode *find_or_create(TransmissionNode **tete, int identifiant);

/*
 * Ajoute un segment a la transmission. Gere les conflits d'heure.
 * Retourne ADD_OK, ADD_CONFLICT, ADD_DUPLICATE, ADD_CORRUPTED ou ADD_ERROR.
 */
int add_segment(TransmissionNode *noeud_trans, Segment *segment);

/*
 * Verifie l'integrite de la transmission.
 * Retourne non-zero si la transmission est complete et valide.
 */
int transmission_verify(const Transmission *transmission);

/*
 * Construit la chaine complete_data a partir des segments tries par heure.
 */
int build_complete_data(Transmission *transmission);

/*
 * Ecrit le fichier de donnees dans data/synced/.
 * Retourne 1 si succes, 0 sinon.
 */
int transmission_commit(const Transmission *transmission);

/*
 * Cherche les infos de la station dans data/stations_db.txt.
 * Retourne 0 si trouve, -1 sinon.
 */
int lookup_station_info(Transmission *transmission);

/*
 * Libere toute la memoire d'une liste de transmissions.
 */
void free_transmission_list(TransmissionNode *tete);

#endif
