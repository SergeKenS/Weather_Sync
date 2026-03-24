#!/usr/bin/env bats

load '../bats/bats-support/load'
load '../bats/bats-assert/load'

setup() {
   rm -rf data/synced
   rm -f sync_report.json
   rm -f stats.txt
}

teardown() {
   rm -rf data/synced
   rm -f sync_report.json
   rm -f stats.txt
}


# --- Execution de base ---

@test "weather_sync retourne 0 avec un fichier valide" {
   run ./weather_sync data/segments/test1_simple.txt
   assert_success
}

@test "weather_sync retourne une erreur avec un fichier inexistant" {
   run ./weather_sync fichier_inexistant.txt
   assert_failure
}

@test "weather_sync retourne 0 avec un fichier vide" {
   run ./weather_sync data/segments/test_vide.txt
   assert_success
}

@test "weather_sync accepte l'entree par stdin" {
   run bash -c "cat data/segments/test1_simple.txt | ./weather_sync"
   assert_success
}


# --- Sortie console ---

@test "la sortie contient le titre WEATHER DATA SYNCHRONIZATION" {
   run ./weather_sync data/segments/test1_simple.txt
   assert_success
   assert_output --partial "WEATHER DATA SYNCHRONIZATION"
}

@test "la sortie contient Synchronization complete" {
   run ./weather_sync data/segments/test1_simple.txt
   assert_success
   assert_output --partial "Synchronization complete!"
}

@test "la sortie mentionne le nombre total de segments" {
   run ./weather_sync data/segments/test1_simple.txt
   assert_success
   assert_output --partial "Total segments processed: 6"
}

@test "la sortie contient le nom du fichier en entree" {
   run ./weather_sync data/segments/test1_simple.txt
   assert_success
   assert_output --partial "data/segments/test1_simple.txt"
}


# --- Fichier JSON ---

@test "le fichier sync_report.json est genere" {
   run ./weather_sync data/segments/test1_simple.txt
   assert_success
   [ -f sync_report.json ]
}

@test "sync_report.json contient la cle transmissions" {
   ./weather_sync data/segments/test1_simple.txt > /dev/null 2>&1
   run grep "transmissions" sync_report.json
   assert_success
}

@test "sync_report.json contient le code station YUL" {
   ./weather_sync data/segments/test1_simple.txt > /dev/null 2>&1
   run grep "YUL" sync_report.json
   assert_success
}

@test "sync_report.json contient le statut COMPLETE pour test1" {
   ./weather_sync data/segments/test1_simple.txt > /dev/null 2>&1
   run grep "COMPLETE" sync_report.json
   assert_success
}


# --- Fichiers synced ---

@test "le fichier synced est genere pour une transmission complete" {
   run ./weather_sync data/segments/test1_simple.txt
   assert_success
   [ -f data/synced/YUL-20260215.txt ]
}

@test "le fichier synced contient le code station" {
   ./weather_sync data/segments/test1_simple.txt > /dev/null 2>&1
   run grep "YUL" data/synced/YUL-20260215.txt
   assert_success
}

@test "le fichier synced contient la date" {
   ./weather_sync data/segments/test1_simple.txt > /dev/null 2>&1
   run grep "2026-02-15" data/synced/YUL-20260215.txt
   assert_success
}


# --- Option -S stats ---

@test "l'option -S genere un fichier de statistiques" {
   run ./weather_sync data/segments/test1_simple.txt -S stats.txt
   assert_success
   [ -f stats.txt ]
}

@test "le fichier stats contient les statistiques de synchronisation" {
   ./weather_sync data/segments/test1_simple.txt -S stats.txt > /dev/null 2>&1
   run grep "STATISTIQUES DE SYNCHRONISATION" stats.txt
   assert_success
}

@test "le fichier stats contient le status global" {
   ./weather_sync data/segments/test1_simple.txt -S stats.txt > /dev/null 2>&1
   run grep "Status global:" stats.txt
   assert_success
}


# --- Gestion des conflits ---

@test "les conflits sont detectes et resolus" {
   run ./weather_sync data/segments/test_conflit.txt
   assert_success
   assert_output --partial "Conflicts resolved: 1"
}


# --- Gestion des doublons ---

@test "les doublons sont detectes" {
   run ./weather_sync data/segments/test_doublon.txt
   assert_success
   assert_output --partial "Duplicates detected: 1"
}


# --- Checksums invalides ---

@test "les segments avec checksum invalide sont ignores" {
   run ./weather_sync data/segments/test_checksum_invalide.txt
   assert_success
}


# --- Transmission incomplete ---

@test "une transmission incomplete est signalee" {
   run ./weather_sync data/segments/test_incomplet.txt
   assert_success
   assert_output --partial "INCOMPLETE"
}

@test "aucun fichier synced pour une transmission incomplete" {
   ./weather_sync data/segments/test_incomplet.txt > /dev/null 2>&1
   [ ! -f data/synced/YOW-20260401.txt ]
}

@test "le JSON contient INCOMPLETE pour une transmission incomplete" {
   ./weather_sync data/segments/test_incomplet.txt > /dev/null 2>&1
   run grep "INCOMPLETE" sync_report.json
   assert_success
}


# --- Fichier vide ---

@test "la sortie indique 0 transmissions pour un fichier vide" {
   run ./weather_sync data/segments/test_vide.txt
   assert_success
   assert_output --partial "Total transmissions: 0"
}

@test "la sortie indique 0 segments pour un fichier vide" {
   run ./weather_sync data/segments/test_vide.txt
   assert_success
   assert_output --partial "Total segments processed: 0"
}
