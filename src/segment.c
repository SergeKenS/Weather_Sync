#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/segment.h"

int get_segment(FILE *fichier, Segment *segment) {
   char ligne[1024];

   while (fgets(ligne, sizeof(ligne), fichier)) {
      ligne[strcspn(ligne, "\r\n")] = '\0';

      if (strlen(ligne) == 0)
         continue;

      int final_flag;
      char donnees_brutes[512];

      int nombre_champs = sscanf(ligne,
         "Segment: transmission_id=%d, station_code=%4[^,], segment_num=%d, "
         "is_final=%d, year=%d, month=%d, day=%d, hour=%d, "
         "temperature=%lf, priority=%d, checksum=0x%zx, raw_data=%[^\n]",
         &segment->transmission_id, segment->station_code, &segment->segment_num,
         &final_flag, &segment->year, &segment->month, &segment->day,
         &segment->hour, &segment->temperature, &segment->priority,
         &segment->checksum, donnees_brutes);

      if (nombre_champs != 12)
         continue;

      int longueur = strlen(donnees_brutes);
      if (longueur > 0 && donnees_brutes[longueur - 1] == '\r')
         donnees_brutes[longueur - 1] = '\0';

      segment->is_final = (char)final_flag;
      segment->raw_data = strdup(donnees_brutes);
      if (segment->raw_data == NULL)
         return 0;

      return 1;
   }

   return 0;
}

SegmentNode *create_segment_node(Segment *segment) {
   SegmentNode *noeud = malloc(sizeof(SegmentNode));
   if (noeud == NULL)
      return NULL;

   noeud->data = *segment;
   noeud->data.raw_data = strdup(segment->raw_data);
   if (noeud->data.raw_data == NULL) {
      free(noeud);
      return NULL;
   }
   noeud->next = NULL;
   return noeud;
}

void free_segment_list(SegmentNode *tete) {
   SegmentNode *courant = tete;
   while (courant) {
      SegmentNode *suivant = courant->next;
      free(courant->data.raw_data);
      free(courant);
      courant = suivant;
   }
}
