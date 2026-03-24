#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <CUnit/CUnit.h>
#include <CUnit/Basic.h>
#include "../include/segment.h"
#include "../include/checksum.h"
#include "../include/priority.h"
#include "../include/transmission.h"
#include "../include/json_writer.h"
#include "../include/statistics.h"

/* Cree un segment de test avec des valeurs connues */
Segment creer_segment_test(int identifiant, const char *code, int numero,
                           int final, int annee, int mois, int jour,
                           int heure, double temperature, int priorite,
                           const char *donnees) {
   Segment segment;
   segment.transmission_id = identifiant;
   strncpy(segment.station_code, code, 4);
   segment.station_code[4] = '\0';
   segment.segment_num = numero;
   segment.is_final = (char)final;
   segment.year = annee;
   segment.month = mois;
   segment.day = jour;
   segment.hour = heure;
   segment.temperature = temperature;
   segment.priority = priorite;
   segment.raw_data = strdup(donnees);
   segment.checksum = calculate_checksum(&segment);
   return segment;
}


/* ========== Tests checksum ========== */

void test_calculate_checksum_valeurs_connues(void) {
   Segment segment = creer_segment_test(100, "YUL", 0, 0, 2026, 2, 15,
                                        0, -18.3, 3, "00 -18.3");
   size_t resultat = calculate_checksum(&segment);
   CU_ASSERT_EQUAL(resultat, 0xA1C);
   free(segment.raw_data);
}

void test_calculate_checksum_temperature_positive(void) {
   Segment segment = creer_segment_test(200, "YVR", 0, 0, 2026, 3, 10,
                                        6, 5.2, 2, "06 5.2");
   size_t resultat = calculate_checksum(&segment);
   CU_ASSERT_EQUAL(resultat, 0xB17);
   free(segment.raw_data);
}

void test_calculate_checksum_raw_data_null(void) {
   Segment segment;
   segment.transmission_id = 1;
   strncpy(segment.station_code, "YUL", 4);
   segment.station_code[4] = '\0';
   segment.segment_num = 0;
   segment.is_final = 0;
   segment.year = 2026;
   segment.month = 1;
   segment.day = 1;
   segment.hour = 0;
   segment.temperature = 0.0;
   segment.priority = 1;
   segment.raw_data = NULL;

   size_t resultat = calculate_checksum(&segment);
   CU_ASSERT(resultat > 0);
}

void test_verify_checksum_valide(void) {
   Segment segment = creer_segment_test(100, "YUL", 0, 0, 2026, 2, 15,
                                        0, -18.3, 3, "00 -18.3");
   CU_ASSERT_EQUAL(verify_checksum(&segment), 1);
   free(segment.raw_data);
}

void test_verify_checksum_invalide(void) {
   Segment segment = creer_segment_test(100, "YUL", 0, 0, 2026, 2, 15,
                                        0, -18.3, 3, "00 -18.3");
   segment.checksum = 0xFFFF;
   CU_ASSERT_EQUAL(verify_checksum(&segment), 0);
   free(segment.raw_data);
}


/* ========== Tests priority ========== */

void test_conflit_priorite_superieure_remplace(void) {
   Segment existant = creer_segment_test(1, "YUL", 0, 0, 2026, 1, 1,
                                         6, 5.0, 2, "06 5.0");
   Segment nouveau = creer_segment_test(1, "YUL", 0, 0, 2026, 1, 1,
                                        6, 6.0, 5, "06 6.0");
   CU_ASSERT_EQUAL(resolve_conflict(&existant, &nouveau), CONFLICT_REPLACE);
   free(existant.raw_data);
   free(nouveau.raw_data);
}

void test_conflit_priorite_inferieure_garde(void) {
   Segment existant = creer_segment_test(1, "YUL", 0, 0, 2026, 1, 1,
                                         6, 5.0, 5, "06 5.0");
   Segment nouveau = creer_segment_test(1, "YUL", 0, 0, 2026, 1, 1,
                                        6, 6.0, 2, "06 6.0");
   CU_ASSERT_EQUAL(resolve_conflict(&existant, &nouveau), CONFLICT_KEEP_EXISTING);
   free(existant.raw_data);
   free(nouveau.raw_data);
}

void test_conflit_meme_priorite_segment_num_plus_grand(void) {
   Segment existant = creer_segment_test(1, "YUL", 1, 0, 2026, 1, 1,
                                         6, 5.0, 3, "06 5.0");
   Segment nouveau = creer_segment_test(1, "YUL", 5, 0, 2026, 1, 1,
                                        6, 6.0, 3, "06 6.0");
   CU_ASSERT_EQUAL(resolve_conflict(&existant, &nouveau), CONFLICT_REPLACE);
   free(existant.raw_data);
   free(nouveau.raw_data);
}

void test_conflit_meme_priorite_segment_num_plus_petit(void) {
   Segment existant = creer_segment_test(1, "YUL", 5, 0, 2026, 1, 1,
                                         6, 5.0, 3, "06 5.0");
   Segment nouveau = creer_segment_test(1, "YUL", 1, 0, 2026, 1, 1,
                                        6, 6.0, 3, "06 6.0");
   CU_ASSERT_EQUAL(resolve_conflict(&existant, &nouveau), CONFLICT_KEEP_EXISTING);
   free(existant.raw_data);
   free(nouveau.raw_data);
}

void test_conflit_doublon(void) {
   Segment existant = creer_segment_test(1, "YUL", 0, 0, 2026, 1, 1,
                                         6, 5.0, 3, "06 5.0");
   Segment nouveau = creer_segment_test(1, "YUL", 0, 0, 2026, 1, 1,
                                        6, 5.0, 3, "06 5.0");
   CU_ASSERT_EQUAL(resolve_conflict(&existant, &nouveau), CONFLICT_DUPLICATE);
   free(existant.raw_data);
   free(nouveau.raw_data);
}

void test_conflit_corrompu(void) {
   Segment existant = creer_segment_test(1, "YUL", 0, 0, 2026, 1, 1,
                                         6, 2.0, 3, "06 2.0");
   Segment nouveau = creer_segment_test(1, "YUL", 0, 0, 2026, 1, 1,
                                        6, 3.0, 3, "06 3.0");
   CU_ASSERT_EQUAL(resolve_conflict(&existant, &nouveau), CONFLICT_CORRUPTED);
   free(existant.raw_data);
   free(nouveau.raw_data);
}


/* ========== Tests segment ========== */

void test_get_segment_valide(void) {
   const char *ligne = "Segment: transmission_id=100, station_code=YUL, "
      "segment_num=0, is_final=0, year=2026, month=2, day=15, hour=0, "
      "temperature=-18.3, priority=3, checksum=0xA1C, raw_data=00 -18.3\n";

   FILE *fichier = tmpfile();
   fputs(ligne, fichier);
   rewind(fichier);

   Segment segment;
   int resultat = get_segment(fichier, &segment);

   CU_ASSERT_EQUAL(resultat, 1);
   CU_ASSERT_EQUAL(segment.transmission_id, 100);
   CU_ASSERT_STRING_EQUAL(segment.station_code, "YUL");
   CU_ASSERT_EQUAL(segment.segment_num, 0);
   CU_ASSERT_EQUAL(segment.is_final, 0);
   CU_ASSERT_EQUAL(segment.year, 2026);
   CU_ASSERT_EQUAL(segment.hour, 0);
   CU_ASSERT_DOUBLE_EQUAL(segment.temperature, -18.3, 0.01);
   CU_ASSERT_EQUAL(segment.priority, 3);
   CU_ASSERT_STRING_EQUAL(segment.raw_data, "00 -18.3");

   free(segment.raw_data);
   fclose(fichier);
}

void test_get_segment_fichier_vide(void) {
   FILE *fichier = tmpfile();
   Segment segment;
   int resultat = get_segment(fichier, &segment);
   CU_ASSERT_EQUAL(resultat, 0);
   fclose(fichier);
}

void test_get_segment_ligne_invalide(void) {
   FILE *fichier = tmpfile();
   fputs("ceci est une ligne invalide\n", fichier);
   fputs("autre ligne invalide\n", fichier);
   rewind(fichier);

   Segment segment;
   int resultat = get_segment(fichier, &segment);
   CU_ASSERT_EQUAL(resultat, 0);
   fclose(fichier);
}

void test_get_segment_saute_lignes_vides(void) {
   const char *contenu = "\n\n"
      "Segment: transmission_id=100, station_code=YUL, "
      "segment_num=0, is_final=0, year=2026, month=2, day=15, hour=0, "
      "temperature=-18.3, priority=3, checksum=0xA1C, raw_data=00 -18.3\n";

   FILE *fichier = tmpfile();
   fputs(contenu, fichier);
   rewind(fichier);

   Segment segment;
   int resultat = get_segment(fichier, &segment);
   CU_ASSERT_EQUAL(resultat, 1);
   CU_ASSERT_EQUAL(segment.transmission_id, 100);

   free(segment.raw_data);
   fclose(fichier);
}

void test_create_segment_node_valide(void) {
   Segment segment = creer_segment_test(1, "YUL", 0, 0, 2026, 1, 1,
                                        0, 5.0, 3, "00 5.0");
   SegmentNode *noeud = create_segment_node(&segment);

   CU_ASSERT_PTR_NOT_NULL(noeud);
   CU_ASSERT_EQUAL(noeud->data.transmission_id, 1);
   CU_ASSERT_STRING_EQUAL(noeud->data.raw_data, "00 5.0");
   CU_ASSERT_PTR_NULL(noeud->next);
   CU_ASSERT(noeud->data.raw_data != segment.raw_data);

   free(segment.raw_data);
   free(noeud->data.raw_data);
   free(noeud);
}

void test_free_segment_list_null(void) {
   free_segment_list(NULL);
   CU_ASSERT(1);
}

void test_free_segment_list_multiple(void) {
   Segment segment1 = creer_segment_test(1, "YUL", 0, 0, 2026, 1, 1,
                                         0, 5.0, 3, "00 5.0");
   Segment segment2 = creer_segment_test(1, "YUL", 1, 0, 2026, 1, 1,
                                         6, 6.0, 3, "06 6.0");

   SegmentNode *noeud1 = create_segment_node(&segment1);
   SegmentNode *noeud2 = create_segment_node(&segment2);
   noeud1->next = noeud2;

   free_segment_list(noeud1);
   free(segment1.raw_data);
   free(segment2.raw_data);
   CU_ASSERT(1);
}


/* ========== Tests transmission ========== */

void test_find_or_create_nouveau(void) {
   TransmissionNode *liste = NULL;
   TransmissionNode *noeud = find_or_create(&liste, 100);

   CU_ASSERT_PTR_NOT_NULL(noeud);
   CU_ASSERT_EQUAL(noeud->data.transmission_id, 100);
   CU_ASSERT_EQUAL(noeud->data.received_segments, 0);
   CU_ASSERT_PTR_NULL(noeud->next);

   free_transmission_list(liste);
}

void test_find_or_create_existant(void) {
   TransmissionNode *liste = NULL;
   TransmissionNode *noeud1 = find_or_create(&liste, 100);
   TransmissionNode *noeud2 = find_or_create(&liste, 100);

   CU_ASSERT_PTR_EQUAL(noeud1, noeud2);

   free_transmission_list(liste);
}

void test_find_or_create_tri(void) {
   TransmissionNode *liste = NULL;
   find_or_create(&liste, 300);
   find_or_create(&liste, 100);
   find_or_create(&liste, 200);

   CU_ASSERT_EQUAL(liste->data.transmission_id, 100);
   CU_ASSERT_EQUAL(liste->next->data.transmission_id, 200);
   CU_ASSERT_EQUAL(liste->next->next->data.transmission_id, 300);

   free_transmission_list(liste);
}

void test_add_segment_nouveau(void) {
   TransmissionNode *liste = NULL;
   TransmissionNode *noeud = find_or_create(&liste, 100);

   Segment segment = creer_segment_test(100, "YUL", 0, 0, 2026, 1, 1,
                                        6, 5.0, 3, "06 5.0");
   int resultat = add_segment(noeud, &segment);

   CU_ASSERT_EQUAL(resultat, ADD_OK);
   CU_ASSERT_EQUAL(noeud->data.received_segments, 1);
   CU_ASSERT_PTR_NOT_NULL(noeud->data.segments);

   free(segment.raw_data);
   free_transmission_list(liste);
}

void test_add_segment_conflit_remplace(void) {
   TransmissionNode *liste = NULL;
   TransmissionNode *noeud = find_or_create(&liste, 100);

   Segment segment1 = creer_segment_test(100, "YUL", 0, 0, 2026, 1, 1,
                                         6, 5.0, 2, "06 5.0");
   add_segment(noeud, &segment1);

   Segment segment2 = creer_segment_test(100, "YUL", 1, 0, 2026, 1, 1,
                                         6, 8.0, 5, "06 8.0");
   int resultat = add_segment(noeud, &segment2);

   CU_ASSERT_EQUAL(resultat, ADD_CONFLICT);
   CU_ASSERT_EQUAL(noeud->num_conflicts, 1);
   CU_ASSERT_DOUBLE_EQUAL(noeud->data.segments->data.temperature, 8.0, 0.01);

   free(segment1.raw_data);
   free(segment2.raw_data);
   free_transmission_list(liste);
}

void test_add_segment_conflit_garde(void) {
   TransmissionNode *liste = NULL;
   TransmissionNode *noeud = find_or_create(&liste, 100);

   Segment segment1 = creer_segment_test(100, "YUL", 0, 0, 2026, 1, 1,
                                         6, 5.0, 5, "06 5.0");
   add_segment(noeud, &segment1);

   Segment segment2 = creer_segment_test(100, "YUL", 1, 0, 2026, 1, 1,
                                         6, 8.0, 2, "06 8.0");
   int resultat = add_segment(noeud, &segment2);

   CU_ASSERT_EQUAL(resultat, ADD_CONFLICT);
   CU_ASSERT_DOUBLE_EQUAL(noeud->data.segments->data.temperature, 5.0, 0.01);

   free(segment1.raw_data);
   free(segment2.raw_data);
   free_transmission_list(liste);
}

void test_add_segment_doublon(void) {
   TransmissionNode *liste = NULL;
   TransmissionNode *noeud = find_or_create(&liste, 100);

   Segment segment1 = creer_segment_test(100, "YUL", 0, 0, 2026, 1, 1,
                                         6, 5.0, 3, "06 5.0");
   add_segment(noeud, &segment1);

   Segment segment2 = creer_segment_test(100, "YUL", 0, 0, 2026, 1, 1,
                                         6, 5.0, 3, "06 5.0");
   int resultat = add_segment(noeud, &segment2);

   CU_ASSERT_EQUAL(resultat, ADD_DUPLICATE);

   free(segment1.raw_data);
   free(segment2.raw_data);
   free_transmission_list(liste);
}

void test_add_segment_corrompu(void) {
   TransmissionNode *liste = NULL;
   TransmissionNode *noeud = find_or_create(&liste, 100);

   Segment segment1 = creer_segment_test(100, "YUL", 0, 0, 2026, 1, 1,
                                         6, 2.0, 3, "06 2.0");
   add_segment(noeud, &segment1);

   Segment segment2 = creer_segment_test(100, "YUL", 0, 0, 2026, 1, 1,
                                         6, 3.0, 3, "06 3.0");
   int resultat = add_segment(noeud, &segment2);

   CU_ASSERT_EQUAL(resultat, ADD_CORRUPTED);
   CU_ASSERT_EQUAL(noeud->is_corrupted, 1);

   free(segment1.raw_data);
   free(segment2.raw_data);
   free_transmission_list(liste);
}

void test_add_segment_tri_par_heure(void) {
   TransmissionNode *liste = NULL;
   TransmissionNode *noeud = find_or_create(&liste, 100);

   Segment segment_h12 = creer_segment_test(100, "YUL", 2, 0, 2026, 1, 1,
                                            12, 8.0, 3, "12 8.0");
   Segment segment_h0 = creer_segment_test(100, "YUL", 0, 0, 2026, 1, 1,
                                           0, 2.0, 3, "00 2.0");
   Segment segment_h6 = creer_segment_test(100, "YUL", 1, 0, 2026, 1, 1,
                                           6, 5.0, 3, "06 5.0");

   add_segment(noeud, &segment_h12);
   add_segment(noeud, &segment_h0);
   add_segment(noeud, &segment_h6);

   CU_ASSERT_EQUAL(noeud->data.segments->data.hour, 0);
   CU_ASSERT_EQUAL(noeud->data.segments->next->data.hour, 6);
   CU_ASSERT_EQUAL(noeud->data.segments->next->next->data.hour, 12);

   free(segment_h12.raw_data);
   free(segment_h0.raw_data);
   free(segment_h6.raw_data);
   free_transmission_list(liste);
}

void test_transmission_verify_complete(void) {
   Transmission transmission;
   memset(&transmission, 0, sizeof(Transmission));
   transmission.total_segments = 3;
   transmission.received_segments = 3;

   CU_ASSERT_NOT_EQUAL(transmission_verify(&transmission), 0);
}

void test_transmission_verify_incomplete(void) {
   Transmission transmission;
   memset(&transmission, 0, sizeof(Transmission));
   transmission.total_segments = 5;
   transmission.received_segments = 3;

   CU_ASSERT_EQUAL(transmission_verify(&transmission), 0);
}

void test_transmission_verify_sans_total(void) {
   Transmission transmission;
   memset(&transmission, 0, sizeof(Transmission));
   transmission.total_segments = 0;
   transmission.received_segments = 2;

   CU_ASSERT_EQUAL(transmission_verify(&transmission), 0);
}

void test_build_complete_data(void) {
   TransmissionNode *liste = NULL;
   TransmissionNode *noeud = find_or_create(&liste, 100);
   strcpy(noeud->data.station_code, "YUL");
   noeud->data.year = 2026;
   noeud->data.month = 1;
   noeud->data.day = 15;

   Segment segment = creer_segment_test(100, "YUL", 0, 1, 2026, 1, 15,
                                        6, 5.0, 3, "06 5.0");
   add_segment(noeud, &segment);

   int resultat = build_complete_data(&noeud->data);
   CU_ASSERT_EQUAL(resultat, 1);
   CU_ASSERT_PTR_NOT_NULL(noeud->data.complete_data);
   CU_ASSERT(strstr(noeud->data.complete_data, "YUL") != NULL);
   CU_ASSERT(strstr(noeud->data.complete_data, "2026-01-15") != NULL);
   CU_ASSERT(strstr(noeud->data.complete_data, "06 5.0") != NULL);

   free(segment.raw_data);
   free_transmission_list(liste);
}

void test_transmission_commit(void) {
   Transmission transmission;
   memset(&transmission, 0, sizeof(Transmission));
   strcpy(transmission.station_code, "TEST");
   transmission.year = 2026;
   transmission.month = 1;
   transmission.day = 1;
   transmission.complete_data = strdup("TEST\n2026-01-01\n00 5.0\n");

   int resultat = transmission_commit(&transmission);
   CU_ASSERT_EQUAL(resultat, 1);

   FILE *fichier = fopen("data/synced/TEST-20260101.txt", "r");
   CU_ASSERT_PTR_NOT_NULL(fichier);
   if (fichier) {
      char contenu[512];
      fread(contenu, 1, sizeof(contenu), fichier);
      CU_ASSERT(strstr(contenu, "TEST") != NULL);
      fclose(fichier);
   }
   remove("data/synced/TEST-20260101.txt");
   free(transmission.complete_data);
}

void test_lookup_station_info_trouve(void) {
   Transmission transmission;
   memset(&transmission, 0, sizeof(Transmission));
   strcpy(transmission.station_code, "YUL");

   int resultat = lookup_station_info(&transmission);
   CU_ASSERT_EQUAL(resultat, 0);
   CU_ASSERT(strlen(transmission.station_name) > 0);
   CU_ASSERT_STRING_EQUAL(transmission.province, "QC");
}

void test_lookup_station_info_pas_trouve(void) {
   Transmission transmission;
   memset(&transmission, 0, sizeof(Transmission));
   strcpy(transmission.station_code, "ZZZZ");

   int resultat = lookup_station_info(&transmission);
   CU_ASSERT_EQUAL(resultat, -1);
}


/* ========== Tests statistics ========== */

void test_determine_status_succes(void) {
   TransmissionNode *liste = NULL;
   TransmissionNode *noeud = find_or_create(&liste, 100);
   noeud->data.total_segments = 2;
   noeud->data.received_segments = 2;

   SyncStats statistiques;
   memset(&statistiques, 0, sizeof(SyncStats));
   statistiques.total_segments = 5;
   statistiques.invalid_checksums = 0;

   GlobalStatus statut = determine_status(liste, &statistiques);
   CU_ASSERT_EQUAL(statut, STATUS_SUCCESS);

   free_transmission_list(liste);
}

void test_determine_status_corrompu(void) {
   TransmissionNode *liste = NULL;
   find_or_create(&liste, 100);

   SyncStats statistiques;
   memset(&statistiques, 0, sizeof(SyncStats));
   statistiques.corrupted = 1;

   GlobalStatus statut = determine_status(liste, &statistiques);
   CU_ASSERT_EQUAL(statut, STATUS_CORRUPTED);

   free_transmission_list(liste);
}

void test_determine_status_echec_aucune_transmission(void) {
   SyncStats statistiques;
   memset(&statistiques, 0, sizeof(SyncStats));

   GlobalStatus statut = determine_status(NULL, &statistiques);
   CU_ASSERT_EQUAL(statut, STATUS_FAILURE);
}

void test_determine_status_partiel(void) {
   TransmissionNode *liste = NULL;

   TransmissionNode *noeud1 = find_or_create(&liste, 100);
   noeud1->data.total_segments = 2;
   noeud1->data.received_segments = 2;

   TransmissionNode *noeud2 = find_or_create(&liste, 200);
   noeud2->data.total_segments = 2;
   noeud2->data.received_segments = 2;

   TransmissionNode *noeud3 = find_or_create(&liste, 300);
   noeud3->data.total_segments = 5;
   noeud3->data.received_segments = 2;

   SyncStats statistiques;
   memset(&statistiques, 0, sizeof(SyncStats));
   statistiques.total_segments = 10;
   statistiques.invalid_checksums = 0;

   GlobalStatus statut = determine_status(liste, &statistiques);
   CU_ASSERT(statut == STATUS_PARTIAL_SUCCESS || statut == STATUS_WARNING);

   free_transmission_list(liste);
}

void test_determine_status_echec_checksum(void) {
   TransmissionNode *liste = NULL;
   TransmissionNode *noeud = find_or_create(&liste, 100);
   noeud->data.total_segments = 1;
   noeud->data.received_segments = 1;

   SyncStats statistiques;
   memset(&statistiques, 0, sizeof(SyncStats));
   statistiques.total_segments = 10;
   statistiques.invalid_checksums = 5;

   GlobalStatus statut = determine_status(liste, &statistiques);
   CU_ASSERT_EQUAL(statut, STATUS_FAILURE);

   free_transmission_list(liste);
}


/* ========== Tests json_writer ========== */

void test_write_sync_report(void) {
   TransmissionNode *liste = NULL;
   TransmissionNode *noeud = find_or_create(&liste, 100);
   strcpy(noeud->data.station_code, "YUL");
   strcpy(noeud->data.station_name, "Montreal");
   strcpy(noeud->data.province, "QC");
   noeud->data.year = 2026;
   noeud->data.month = 1;
   noeud->data.day = 15;

   Segment segment = creer_segment_test(100, "YUL", 0, 1, 2026, 1, 15,
                                        6, 5.0, 3, "06 5.0");
   add_segment(noeud, &segment);

   const char *nom_fichier = "/tmp/test_report.json";
   int resultat = write_sync_report(nom_fichier, liste);
   CU_ASSERT_EQUAL(resultat, 1);

   FILE *fichier = fopen(nom_fichier, "r");
   CU_ASSERT_PTR_NOT_NULL(fichier);
   if (fichier) {
      char contenu[4096];
      int taille = fread(contenu, 1, sizeof(contenu) - 1, fichier);
      contenu[taille] = '\0';
      CU_ASSERT(strstr(contenu, "\"transmission_id\": 100") != NULL);
      CU_ASSERT(strstr(contenu, "\"station_code\": \"YUL\"") != NULL);
      CU_ASSERT(strstr(contenu, "\"status\": \"COMPLETE\"") != NULL);
      CU_ASSERT(strstr(contenu, "\"transmissions\"") != NULL);
      fclose(fichier);
   }
   remove(nom_fichier);

   free(segment.raw_data);
   free_transmission_list(liste);
}

void test_write_sync_report_liste_vide(void) {
   const char *nom_fichier = "/tmp/test_report_vide.json";
   int resultat = write_sync_report(nom_fichier, NULL);
   CU_ASSERT_EQUAL(resultat, 1);

   FILE *fichier = fopen(nom_fichier, "r");
   CU_ASSERT_PTR_NOT_NULL(fichier);
   if (fichier) {
      char contenu[512];
      int taille = fread(contenu, 1, sizeof(contenu) - 1, fichier);
      contenu[taille] = '\0';
      CU_ASSERT(strstr(contenu, "\"transmissions\": [") != NULL);
      fclose(fichier);
   }
   remove(nom_fichier);
}


/* ========== Main ========== */

int main(void) {
   if (CU_initialize_registry() != CUE_SUCCESS)
      return CU_get_error();

   CU_pSuite suite_checksum = CU_add_suite("Suite_Checksum", NULL, NULL);
   CU_pSuite suite_priority = CU_add_suite("Suite_Priority", NULL, NULL);
   CU_pSuite suite_segment = CU_add_suite("Suite_Segment", NULL, NULL);
   CU_pSuite suite_transmission = CU_add_suite("Suite_Transmission", NULL, NULL);
   CU_pSuite suite_statistics = CU_add_suite("Suite_Statistics", NULL, NULL);
   CU_pSuite suite_json = CU_add_suite("Suite_JSON", NULL, NULL);

   CU_add_test(suite_checksum, "Checksum valeurs connues",
      test_calculate_checksum_valeurs_connues);
   CU_add_test(suite_checksum, "Checksum temperature positive",
      test_calculate_checksum_temperature_positive);
   CU_add_test(suite_checksum, "Checksum raw_data NULL",
      test_calculate_checksum_raw_data_null);
   CU_add_test(suite_checksum, "Verify checksum valide",
      test_verify_checksum_valide);
   CU_add_test(suite_checksum, "Verify checksum invalide",
      test_verify_checksum_invalide);

   CU_add_test(suite_priority, "Priorite superieure remplace",
      test_conflit_priorite_superieure_remplace);
   CU_add_test(suite_priority, "Priorite inferieure garde",
      test_conflit_priorite_inferieure_garde);
   CU_add_test(suite_priority, "Meme priorite segment_num plus grand",
      test_conflit_meme_priorite_segment_num_plus_grand);
   CU_add_test(suite_priority, "Meme priorite segment_num plus petit",
      test_conflit_meme_priorite_segment_num_plus_petit);
   CU_add_test(suite_priority, "Doublon identique",
      test_conflit_doublon);
   CU_add_test(suite_priority, "Donnees corrompues",
      test_conflit_corrompu);

   CU_add_test(suite_segment, "get_segment valide",
      test_get_segment_valide);
   CU_add_test(suite_segment, "get_segment fichier vide",
      test_get_segment_fichier_vide);
   CU_add_test(suite_segment, "get_segment ligne invalide",
      test_get_segment_ligne_invalide);
   CU_add_test(suite_segment, "get_segment saute lignes vides",
      test_get_segment_saute_lignes_vides);
   CU_add_test(suite_segment, "create_segment_node valide",
      test_create_segment_node_valide);
   CU_add_test(suite_segment, "free_segment_list NULL",
      test_free_segment_list_null);
   CU_add_test(suite_segment, "free_segment_list multiple",
      test_free_segment_list_multiple);

   CU_add_test(suite_transmission, "find_or_create nouveau",
      test_find_or_create_nouveau);
   CU_add_test(suite_transmission, "find_or_create existant",
      test_find_or_create_existant);
   CU_add_test(suite_transmission, "find_or_create tri",
      test_find_or_create_tri);
   CU_add_test(suite_transmission, "add_segment nouveau",
      test_add_segment_nouveau);
   CU_add_test(suite_transmission, "add_segment conflit remplace",
      test_add_segment_conflit_remplace);
   CU_add_test(suite_transmission, "add_segment conflit garde",
      test_add_segment_conflit_garde);
   CU_add_test(suite_transmission, "add_segment doublon",
      test_add_segment_doublon);
   CU_add_test(suite_transmission, "add_segment corrompu",
      test_add_segment_corrompu);
   CU_add_test(suite_transmission, "add_segment tri par heure",
      test_add_segment_tri_par_heure);
   CU_add_test(suite_transmission, "verify complete",
      test_transmission_verify_complete);
   CU_add_test(suite_transmission, "verify incomplete",
      test_transmission_verify_incomplete);
   CU_add_test(suite_transmission, "verify sans total",
      test_transmission_verify_sans_total);
   CU_add_test(suite_transmission, "build_complete_data",
      test_build_complete_data);
   CU_add_test(suite_transmission, "transmission_commit",
      test_transmission_commit);
   CU_add_test(suite_transmission, "lookup station trouve",
      test_lookup_station_info_trouve);
   CU_add_test(suite_transmission, "lookup station pas trouve",
      test_lookup_station_info_pas_trouve);

   CU_add_test(suite_statistics, "Status succes",
      test_determine_status_succes);
   CU_add_test(suite_statistics, "Status corrompu",
      test_determine_status_corrompu);
   CU_add_test(suite_statistics, "Status echec aucune transmission",
      test_determine_status_echec_aucune_transmission);
   CU_add_test(suite_statistics, "Status partiel",
      test_determine_status_partiel);
   CU_add_test(suite_statistics, "Status echec checksum",
      test_determine_status_echec_checksum);

   CU_add_test(suite_json, "write_sync_report",
      test_write_sync_report);
   CU_add_test(suite_json, "write_sync_report liste vide",
      test_write_sync_report_liste_vide);

   CU_basic_set_mode(CU_BRM_VERBOSE);
   CU_basic_run_tests();

   int nombre_echecs = CU_get_number_of_failures();
   CU_cleanup_registry();

   return (nombre_echecs > 0) ? 1 : 0;
}
