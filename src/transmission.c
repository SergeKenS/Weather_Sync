#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include "../include/transmission.h"
#include "../include/priority.h"

TransmissionNode *find_or_create(TransmissionNode **tete, int identifiant) {
   TransmissionNode *courant = *tete;
   while (courant) {
      if (courant->data.transmission_id == identifiant)
         return courant;
      courant = courant->next;
   }

   TransmissionNode *noeud = malloc(sizeof(TransmissionNode));
   if (noeud == NULL)
      return NULL;
   memset(noeud, 0, sizeof(TransmissionNode));

   noeud->data.transmission_id = identifiant;

   TransmissionNode *precedent = NULL;
   courant = *tete;
   while (courant && courant->data.transmission_id < identifiant) {
      precedent = courant;
      courant = courant->next;
   }

   if (precedent) {
      noeud->next = precedent->next;
      precedent->next = noeud;
   } else {
      noeud->next = *tete;
      *tete = noeud;
   }

   return noeud;
}

int add_segment(TransmissionNode *noeud_trans, Segment *segment) {
   Transmission *transmission = &noeud_trans->data;
   SegmentNode *courant = transmission->segments;

   while (courant) {
      if (courant->data.hour == segment->hour) {
         int resultat = resolve_conflict(&courant->data, segment);

         if (resultat == CONFLICT_REPLACE) {
            if (noeud_trans->num_conflicts < MAX_CONFLICTS_PER_TRANS) {
               noeud_trans->conflicts[noeud_trans->num_conflicts].hour = segment->hour;
               noeud_trans->conflicts[noeud_trans->num_conflicts].winning_priority = segment->priority;
               noeud_trans->conflicts[noeud_trans->num_conflicts].losing_priority = courant->data.priority;
               noeud_trans->num_conflicts++;
            }
            free(courant->data.raw_data);
            courant->data = *segment;
            courant->data.raw_data = strdup(segment->raw_data);
            if (segment->is_final)
               transmission->total_segments = segment->segment_num + 1;
            return ADD_CONFLICT;
         }

         if (resultat == CONFLICT_KEEP_EXISTING) {
            if (noeud_trans->num_conflicts < MAX_CONFLICTS_PER_TRANS) {
               noeud_trans->conflicts[noeud_trans->num_conflicts].hour = segment->hour;
               noeud_trans->conflicts[noeud_trans->num_conflicts].winning_priority = courant->data.priority;
               noeud_trans->conflicts[noeud_trans->num_conflicts].losing_priority = segment->priority;
               noeud_trans->num_conflicts++;
            }
            return ADD_CONFLICT;
         }

         if (resultat == CONFLICT_DUPLICATE)
            return ADD_DUPLICATE;

         noeud_trans->is_corrupted = 1;
         return ADD_CORRUPTED;
      }
      courant = courant->next;
   }

   SegmentNode *nouveau_noeud = create_segment_node(segment);
   if (nouveau_noeud == NULL)
      return ADD_ERROR;

   SegmentNode *precedent = NULL;
   courant = transmission->segments;
   while (courant && courant->data.hour < segment->hour) {
      precedent = courant;
      courant = courant->next;
   }

   if (precedent) {
      nouveau_noeud->next = precedent->next;
      precedent->next = nouveau_noeud;
   } else {
      nouveau_noeud->next = transmission->segments;
      transmission->segments = nouveau_noeud;
   }

   transmission->received_segments++;
   if (segment->is_final)
      transmission->total_segments = segment->segment_num + 1;

   return ADD_OK;
}

int transmission_verify(const Transmission *transmission) {
   if (transmission->total_segments <= 0)
      return 0;
   if (transmission->received_segments != transmission->total_segments)
      return 0;
   return 1;
}

int build_complete_data(Transmission *transmission) {
   char tampon[8192];
   int position = 0;

   position += snprintf(tampon + position, sizeof(tampon) - position,
      "%s\n%04d-%02d-%02d\n",
      transmission->station_code, transmission->year,
      transmission->month, transmission->day);

   SegmentNode *courant = transmission->segments;
   while (courant) {
      position += snprintf(tampon + position, sizeof(tampon) - position,
         "%s\n", courant->data.raw_data);
      courant = courant->next;
   }

   transmission->complete_data = strdup(tampon);
   if (transmission->complete_data == NULL)
      return 0;
   return 1;
}

int transmission_commit(const Transmission *transmission) {
   mkdir("data", 0755);
   mkdir("data/synced", 0755);

   char nom_fichier[256];
   snprintf(nom_fichier, sizeof(nom_fichier),
      "data/synced/%s-%04d%02d%02d.txt",
      transmission->station_code, transmission->year,
      transmission->month, transmission->day);

   FILE *fichier = fopen(nom_fichier, "w");
   if (fichier == NULL)
      return 0;

   fprintf(fichier, "%s", transmission->complete_data);
   fclose(fichier);
   return 1;
}

int lookup_station_info(Transmission *transmission) {
   FILE *fichier = fopen("data/stations_db.txt", "r");
   if (fichier == NULL)
      return -1;

   char ligne[512];
   fgets(ligne, sizeof(ligne), fichier);

   while (fgets(ligne, sizeof(ligne), fichier)) {
      char *code = strtok(ligne, ",");
      char *nom = strtok(NULL, ",");
      char *province = strtok(NULL, "\r\n");

      if (code == NULL || nom == NULL || province == NULL)
         continue;

      if (strcmp(code, transmission->station_code) == 0) {
         strncpy(transmission->station_name, nom, 99);
         transmission->station_name[99] = '\0';
         strncpy(transmission->province, province, 2);
         transmission->province[2] = '\0';
         fclose(fichier);
         return 0;
      }
   }

   fclose(fichier);
   return -1;
}

void free_transmission_list(TransmissionNode *tete) {
   TransmissionNode *courant = tete;
   while (courant) {
      TransmissionNode *suivant = courant->next;
      free_segment_list(courant->data.segments);
      free(courant->data.complete_data);
      free(courant);
      courant = suivant;
   }
}
