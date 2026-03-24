#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../include/statistics.h"

void compter_transmissions(TransmissionNode *tete,
                           int *total, int *completes, int *incompletes) {
   *total = 0;
   *completes = 0;
   *incompletes = 0;
   TransmissionNode *courant = tete;
   while (courant) {
      (*total)++;
      if (transmission_verify(&courant->data))
         (*completes)++;
      else
         (*incompletes)++;
      courant = courant->next;
   }
}

void obtenir_date_heure(char *tampon, int taille) {
   time_t maintenant = time(NULL);
   struct tm *temps_local = localtime(&maintenant);
   strftime(tampon, taille, "%Y-%m-%d %H:%M:%S", temps_local);
}

GlobalStatus determine_status(TransmissionNode *tete, SyncStats *statistiques) {
   int total, completes, incompletes;
   compter_transmissions(tete, &total, &completes, &incompletes);

   if (statistiques->corrupted > 0)
      return STATUS_CORRUPTED;

   if (total == 0)
      return STATUS_FAILURE;

   double taux_completude = (double)completes / total * 100.0;
   double taux_checksum = 0;
   if (statistiques->total_segments > 0) {
      taux_checksum = (double)(statistiques->total_segments - statistiques->invalid_checksums)
                      / statistiques->total_segments * 100.0;
   }

   if (taux_checksum < 80.0)
      return STATUS_FAILURE;

   if (taux_completude < 50.0)
      return STATUS_FAILURE;

   if (taux_completude < 80.0 || taux_checksum < 90.0)
      return STATUS_WARNING;

   if (taux_completude < 100.0 || taux_checksum < 95.0)
      return STATUS_PARTIAL_SUCCESS;

   return STATUS_SUCCESS;
}

void print_summary(const char *fichier_entree, int analyser,
                   TransmissionNode *tete, SyncStats *statistiques) {
   char date_heure[64];
   obtenir_date_heure(date_heure, sizeof(date_heure));

   int total, completes, incompletes;
   compter_transmissions(tete, &total, &completes, &incompletes);

   printf("========================================\n");
   printf("WEATHER DATA SYNCHRONIZATION\n");
   printf("========================================\n");
   printf("Date de traitement: %s\n\n", date_heure);
   printf("Input file: %s\n", fichier_entree);

   if (analyser)
      printf("Weatherstats analysis: ENABLED\n\n");
   else
      printf("Weatherstats analysis: DISABLED\n\n");

   printf("Processing segments...\n");
   TransmissionNode *courant = tete;
   while (courant) {
      Transmission *transmission = &courant->data;
      if (transmission_verify(transmission)) {
         printf("  [OK] Transmission %d (%s): %d/%d segments received\n",
            transmission->transmission_id, transmission->station_code,
            transmission->received_segments, transmission->total_segments);
      } else {
         int attendus = transmission->total_segments;
         if (attendus <= 0)
            attendus = transmission->received_segments;
         printf("  [!!] Transmission %d (%s): %d/%d segments received (INCOMPLETE)\n",
            transmission->transmission_id, transmission->station_code,
            transmission->received_segments, attendus);
      }
      courant = courant->next;
   }

   printf("\nGenerating data files...\n");
   courant = tete;
   while (courant) {
      if (transmission_verify(&courant->data)) {
         printf("  [OK] data/synced/%s-%04d%02d%02d.txt\n",
            courant->data.station_code,
            courant->data.year, courant->data.month, courant->data.day);
      }
      courant = courant->next;
   }

   printf("\nSynchronization complete!\n");
   printf("Total transmissions: %d\n", total);
   printf("Total segments processed: %d\n", statistiques->total_segments);
   printf("Duplicates detected: %d\n", statistiques->duplicates);
   printf("Conflicts resolved: %d\n", statistiques->conflicts_resolved);

   if (analyser) {
      int nombre_rapports = completes * 3;
      printf("\nRapports weatherstats generes: %d\n", nombre_rapports);
      printf("  - Summary: %d rapports\n", completes);
      printf("  - Report: %d rapports\n", completes);
      printf("  - Range: %d rapports\n", completes);

      printf("\nDetails des rapports:\n");
      courant = tete;
      while (courant) {
         if (transmission_verify(&courant->data)) {
            Transmission *transmission = &courant->data;
            printf("  - reports/%s-%04d%02d%02d-summary.txt\n",
               transmission->station_code, transmission->year,
               transmission->month, transmission->day);
            printf("  - reports/%s-%04d%02d%02d-report.txt\n",
               transmission->station_code, transmission->year,
               transmission->month, transmission->day);
            printf("  - reports/%s-%04d%02d%02d-range.txt\n",
               transmission->station_code, transmission->year,
               transmission->month, transmission->day);
         }
         courant = courant->next;
      }
   }

   printf("\nReport saved to: sync_report.json\n");
   if (analyser)
      printf("All reports generated successfully!\n");
   printf("========================================\n");
}

int write_statistics(const char *nom_fichier, const char *fichier_entree,
                     int analyser, TransmissionNode *tete, SyncStats *statistiques) {
   FILE *fichier = fopen(nom_fichier, "w");
   if (fichier == NULL)
      return 0;

   char date_heure[64];
   obtenir_date_heure(date_heure, sizeof(date_heure));

   int total, completes, incompletes;
   compter_transmissions(tete, &total, &completes, &incompletes);

   int avec_chevauchements = 0;
   int sans_chevauchements = 0;
   int max_segments = 0;
   int max_identifiant = 0;
   char max_code[5] = "";
   TransmissionNode *courant = tete;

   while (courant) {
      if (courant->num_conflicts > 0)
         avec_chevauchements++;
      else
         sans_chevauchements++;

      if (courant->data.received_segments > max_segments) {
         max_segments = courant->data.received_segments;
         max_identifiant = courant->data.transmission_id;
         strcpy(max_code, courant->data.station_code);
      }
      courant = courant->next;
   }

   fprintf(fichier, "=======================================\n");
   fprintf(fichier, "STATISTIQUES DE SYNCHRONISATION\n");
   fprintf(fichier, "=======================================\n");
   fprintf(fichier, "Date de traitement: %s\n\n", date_heure);
   fprintf(fichier, "Input file: %s\n", fichier_entree);

   if (analyser)
      fprintf(fichier, "Weatherstats analysis: ENABLED\n\n");
   else
      fprintf(fichier, "Weatherstats analysis: DISABLED\n\n");

   fprintf(fichier, "Segments recus: %d\n", statistiques->total_segments);
   fprintf(fichier, "Segments dupliques: %d\n", statistiques->duplicates);
   fprintf(fichier, "Segments invalides (checksum): %d\n\n",
      statistiques->invalid_checksums);

   fprintf(fichier, "Transmissions avec chevauchements: %d\n", avec_chevauchements);
   courant = tete;
   while (courant) {
      if (courant->num_conflicts > 0) {
         fprintf(fichier, "  - Transmission ID %d (%s): %d conflit resolu\n",
            courant->data.transmission_id, courant->data.station_code,
            courant->num_conflicts);
         for (int i = 0; i < courant->num_conflicts; i++) {
            fprintf(fichier, "    - Heure %d: Priorite %d > Priorite %d\n",
               courant->conflicts[i].hour,
               courant->conflicts[i].winning_priority,
               courant->conflicts[i].losing_priority);
         }
      }
      courant = courant->next;
   }

   fprintf(fichier, "\nTransmissions sans chevauchement: %d\n", sans_chevauchements);

   fprintf(fichier, "\nTransmission avec le plus de segments: ID %d (%s) - %d segments\n",
      max_identifiant, max_code, max_segments);

   fprintf(fichier, "\nTransmissions totales: %d\n", total);
   fprintf(fichier, "Transmissions completes: %d\n", completes);
   fprintf(fichier, "Transmissions incompletes: %d\n", incompletes);

   courant = tete;
   while (courant) {
      if (!transmission_verify(&courant->data) && courant->data.total_segments > 0) {
         double pourcentage = (double)courant->data.received_segments /
                              courant->data.total_segments * 100.0;
         fprintf(fichier, "  - Transmission ID %d (%s): %d/%d segments (%.1f%%)\n",
            courant->data.transmission_id, courant->data.station_code,
            courant->data.received_segments, courant->data.total_segments,
            pourcentage);
      }
      courant = courant->next;
   }

   fprintf(fichier, "\nStatistiques par station:\n");
   courant = tete;
   while (courant) {
      Transmission *transmission = &courant->data;
      double priorite_moyenne = 0;
      int nombre_segments = 0;
      SegmentNode *noeud_segment = transmission->segments;
      while (noeud_segment) {
         priorite_moyenne += noeud_segment->data.priority;
         nombre_segments++;
         noeud_segment = noeud_segment->next;
      }
      if (nombre_segments > 0)
         priorite_moyenne = priorite_moyenne / nombre_segments;
      fprintf(fichier, "  - %s (%s, %s): %d segments, priorite moyenne: %.1f\n",
         transmission->station_code, transmission->station_name,
         transmission->province, nombre_segments, priorite_moyenne);
      courant = courant->next;
   }

   int valides = statistiques->total_segments - statistiques->invalid_checksums;
   double pourcentage_valides = 0;
   double pourcentage_invalides = 0;
   if (statistiques->total_segments > 0) {
      pourcentage_valides = (double)valides / statistiques->total_segments * 100.0;
      pourcentage_invalides = (double)statistiques->invalid_checksums
                              / statistiques->total_segments * 100.0;
   }

   fprintf(fichier, "\nValidation checksums:\n");
   fprintf(fichier, "  - Valides: %d (%.1f%%)\n", valides, pourcentage_valides);
   fprintf(fichier, "  - Invalides: %d (%.1f%%)\n",
      statistiques->invalid_checksums, pourcentage_invalides);

   fprintf(fichier, "\nTemps de traitement: %.3f secondes\n",
      statistiques->processing_time);

   fprintf(fichier, "\nFichiers generes: %d\n", completes);
   courant = tete;
   while (courant) {
      if (transmission_verify(&courant->data)) {
         fprintf(fichier, "  - data/synced/%s-%04d%02d%02d.txt\n",
            courant->data.station_code,
            courant->data.year, courant->data.month, courant->data.day);
      }
      courant = courant->next;
   }

   if (analyser) {
      int nombre_rapports = completes * 3;
      fprintf(fichier, "\nRapports weatherstats generes: %d\n", nombre_rapports);
      fprintf(fichier, "  - Summary: %d rapports\n", completes);
      fprintf(fichier, "  - Report: %d rapports\n", completes);
      fprintf(fichier, "  - Range: %d rapports\n", completes);

      fprintf(fichier, "\nDetails des rapports:\n");
      courant = tete;
      while (courant) {
         if (transmission_verify(&courant->data)) {
            Transmission *transmission = &courant->data;
            fprintf(fichier, "  - reports/%s-%04d%02d%02d-summary.txt\n",
               transmission->station_code, transmission->year,
               transmission->month, transmission->day);
            fprintf(fichier, "  - reports/%s-%04d%02d%02d-report.txt\n",
               transmission->station_code, transmission->year,
               transmission->month, transmission->day);
            fprintf(fichier, "  - reports/%s-%04d%02d%02d-range.txt\n",
               transmission->station_code, transmission->year,
               transmission->month, transmission->day);
         }
         courant = courant->next;
      }
   }

   GlobalStatus statut_global = determine_status(tete, statistiques);
   const char *texte_statut;
   char detail_statut[256];

   if (statut_global == STATUS_SUCCESS) {
      texte_statut = "SUCCESS";
      snprintf(detail_statut, sizeof(detail_statut),
         "(Toutes les transmissions completes)");
   } else if (statut_global == STATUS_PARTIAL_SUCCESS) {
      texte_statut = "PARTIAL_SUCCESS";
      snprintf(detail_statut, sizeof(detail_statut),
         "(%d/%d transmissions completes, %.1f%%)",
         completes, total, (double)completes / total * 100.0);
   } else if (statut_global == STATUS_WARNING) {
      texte_statut = "WARNING";
      snprintf(detail_statut, sizeof(detail_statut),
         "(%d/%d transmissions completes, %.0f%%)",
         completes, total, (double)completes / total * 100.0);
   } else if (statut_global == STATUS_FAILURE) {
      texte_statut = "FAILURE";
      double taux = 0;
      if (total > 0)
         taux = (double)completes / total * 100.0;
      snprintf(detail_statut, sizeof(detail_statut),
         "(%d/%d transmissions completes, %.0f%%)",
         completes, total, taux);
   } else {
      texte_statut = "CORRUPTED";
      snprintf(detail_statut, sizeof(detail_statut),
         "(Segments avec donnees conflictuelles detectes)");
   }

   fprintf(fichier, "\nStatus global: %s %s\n", texte_statut, detail_statut);
   fprintf(fichier, "=======================================\n");

   fclose(fichier);
   return 1;
}
