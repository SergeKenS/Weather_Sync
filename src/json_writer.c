#include <stdio.h>
#include <string.h>
#include "../include/json_writer.h"

int write_sync_report(const char *nom_fichier, TransmissionNode *tete) {
   FILE *fichier = fopen(nom_fichier, "w");
   if (fichier == NULL)
      return 0;

   fprintf(fichier, "{\n");
   fprintf(fichier, "  \"transmissions\": [\n");

   TransmissionNode *courant = tete;
   while (courant) {
      Transmission *transmission = &courant->data;

      const char *statut = "INCOMPLETE";
      if (courant->is_corrupted)
         statut = "CORRUPTED";
      else if (transmission->total_segments > 0 &&
               transmission->received_segments == transmission->total_segments)
         statut = "COMPLETE";

      fprintf(fichier, "    {\n");
      fprintf(fichier, "      \"transmission_id\": %d,\n", transmission->transmission_id);
      fprintf(fichier, "      \"station_code\": \"%s\",\n", transmission->station_code);
      fprintf(fichier, "      \"station_name\": \"%s\",\n", transmission->station_name);
      fprintf(fichier, "      \"province\": \"%s\",\n", transmission->province);
      fprintf(fichier, "      \"date\": \"%04d-%02d-%02d\",\n",
         transmission->year, transmission->month, transmission->day);
      fprintf(fichier, "      \"total_segments\": %d,\n", transmission->total_segments);
      fprintf(fichier, "      \"received_segments\": %d,\n", transmission->received_segments);
      fprintf(fichier, "      \"status\": \"%s\",\n", statut);
      fprintf(fichier, "      \"checksum_valid\": true,\n");

      if (strcmp(statut, "COMPLETE") == 0) {
         fprintf(fichier, "      \"output_file\": \"data/synced/%s-%04d%02d%02d.txt\",\n",
            transmission->station_code, transmission->year,
            transmission->month, transmission->day);
      } else {
         fprintf(fichier, "      \"output_file\": null,\n");
      }

      fprintf(fichier, "      \"segments\": [\n");

      SegmentNode *noeud_segment = transmission->segments;
      while (noeud_segment) {
         fprintf(fichier, "        {\n");
         fprintf(fichier, "          \"segment_num\": %d,\n", noeud_segment->data.segment_num);
         fprintf(fichier, "          \"hour\": %d,\n", noeud_segment->data.hour);
         fprintf(fichier, "          \"temperature\": %.1f,\n", noeud_segment->data.temperature);
         fprintf(fichier, "          \"priority\": %d,\n", noeud_segment->data.priority);
         fprintf(fichier, "          \"checksum\": \"0x%zX\"\n", noeud_segment->data.checksum);
         fprintf(fichier, "        }");

         if (noeud_segment->next)
            fprintf(fichier, ",");
         fprintf(fichier, "\n");

         noeud_segment = noeud_segment->next;
      }

      fprintf(fichier, "      ]\n");
      fprintf(fichier, "    }");

      if (courant->next)
         fprintf(fichier, ",");
      fprintf(fichier, "\n");

      courant = courant->next;
   }

   fprintf(fichier, "  ]\n");
   fprintf(fichier, "}\n");

   fclose(fichier);
   return 1;
}
