#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../include/segment.h"
#include "../include/checksum.h"
#include "../include/transmission.h"
#include "../include/json_writer.h"
#include "../include/statistics.h"
#include "../include/weatherstats_integration.h"

int main(int argc, char *argv[]) {
   char *fichier_entree = NULL;
   char *fichier_stats = NULL;
   int analyser = 0;

   for (int i = 1; i < argc; i++) {
      if (strcmp(argv[i], "-S") == 0 && i + 1 < argc) {
         fichier_stats = argv[++i];
      } else if (strcmp(argv[i], "--analyze") == 0) {
         analyser = 1;
      } else {
         fichier_entree = argv[i];
      }
   }

   FILE *fichier = stdin;
   if (fichier_entree != NULL) {
      fichier = fopen(fichier_entree, "r");
      if (fichier == NULL) {
         fprintf(stderr, "ERROR: Cannot open file '%s'\n", fichier_entree);
         return ERROR_FILE_ACCESS;
      }
   }

   clock_t debut = clock();

   TransmissionNode *transmissions = NULL;
   SyncStats statistiques;
   memset(&statistiques, 0, sizeof(SyncStats));
   Segment segment;

   while (get_segment(fichier, &segment)) {
      statistiques.total_segments++;

      if (!verify_checksum(&segment)) {
         statistiques.invalid_checksums++;
         free(segment.raw_data);
         continue;
      }

      TransmissionNode *noeud_trans = find_or_create(&transmissions,
         segment.transmission_id);
      if (noeud_trans == NULL) {
         free(segment.raw_data);
         free_transmission_list(transmissions);
         if (fichier != stdin)
            fclose(fichier);
         return ERROR_MEMORY_ALLOCATION;
      }

      if (noeud_trans->data.received_segments == 0) {
         strcpy(noeud_trans->data.station_code, segment.station_code);
         noeud_trans->data.year = segment.year;
         noeud_trans->data.month = segment.month;
         noeud_trans->data.day = segment.day;
         lookup_station_info(&noeud_trans->data);
      }

      int resultat = add_segment(noeud_trans, &segment);
      free(segment.raw_data);

      if (resultat == ADD_CONFLICT) {
         statistiques.conflicts_resolved++;
      } else if (resultat == ADD_DUPLICATE) {
         statistiques.duplicates++;
      } else if (resultat == ADD_CORRUPTED) {
         statistiques.corrupted++;
      } else if (resultat == ADD_ERROR) {
         free_transmission_list(transmissions);
         if (fichier != stdin)
            fclose(fichier);
         return ERROR_MEMORY_ALLOCATION;
      }
   }

   if (fichier != stdin)
      fclose(fichier);

   TransmissionNode *courant = transmissions;
   while (courant) {
      if (transmission_verify(&courant->data)) {
         build_complete_data(&courant->data);
         transmission_commit(&courant->data);
      }
      courant = courant->next;
   }

   write_sync_report("sync_report.json", transmissions);

   clock_t fin = clock();
   statistiques.processing_time = (double)(fin - debut) / CLOCKS_PER_SEC;

   if (analyser) {
      courant = transmissions;
      while (courant) {
         if (transmission_verify(&courant->data)) {
            char nom_fichier_sortie[256];
            snprintf(nom_fichier_sortie, sizeof(nom_fichier_sortie),
               "%s-%04d%02d%02d.txt",
               courant->data.station_code,
               courant->data.year, courant->data.month, courant->data.day);
            generate_weatherstats_report(nom_fichier_sortie, "reports");
         }
         courant = courant->next;
      }
   }

   const char *nom_entree = "stdin";
   if (fichier_entree != NULL)
      nom_entree = fichier_entree;

   print_summary(nom_entree, analyser, transmissions, &statistiques);

   if (fichier_stats != NULL) {
      write_statistics(fichier_stats, nom_entree,
         analyser, transmissions, &statistiques);
   }

   free_transmission_list(transmissions);
   return SUCCESS;
}
