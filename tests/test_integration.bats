#!/usr/bin/env bats

load '../bats/bats-support/load'
load '../bats/bats-assert/load'

setup() {
   rm -rf data/synced
   rm -rf reports
   rm -f sync_report.json
   rm -f stats.txt
}

teardown() {
   rm -rf data/synced
   rm -rf reports
   rm -f sync_report.json
   rm -f stats.txt
}


# --- Integration avec weatherstats ---

@test "l'option --analyze est acceptee" {
   run ./weather_sync data/segments/test1_simple.txt --analyze
   assert_success
}

@test "--analyze cree le dossier reports" {
   ./weather_sync data/segments/test1_simple.txt --analyze > /dev/null 2>&1
   [ -d reports ]
}

@test "--analyze genere le rapport summary" {
   ./weather_sync data/segments/test1_simple.txt --analyze > /dev/null 2>&1
   [ -f reports/YUL-20260215-summary.txt ]
}

@test "--analyze genere le rapport report" {
   ./weather_sync data/segments/test1_simple.txt --analyze > /dev/null 2>&1
   [ -f reports/YUL-20260215-report.txt ]
}

@test "--analyze genere le rapport range" {
   ./weather_sync data/segments/test1_simple.txt --analyze > /dev/null 2>&1
   [ -f reports/YUL-20260215-range.txt ]
}

@test "la sortie mentionne les rapports weatherstats" {
   run ./weather_sync data/segments/test1_simple.txt --analyze
   assert_success
   assert_output --partial "Rapports weatherstats generes"
}

@test "la sortie mentionne le detail des rapports" {
   run ./weather_sync data/segments/test1_simple.txt --analyze
   assert_success
   assert_output --partial "reports/YUL-20260215-summary.txt"
   assert_output --partial "reports/YUL-20260215-report.txt"
   assert_output --partial "reports/YUL-20260215-range.txt"
}

@test "sans --analyze la sortie indique DISABLED" {
   run ./weather_sync data/segments/test1_simple.txt
   assert_success
   assert_output --partial "Weatherstats analysis: DISABLED"
}

@test "avec --analyze la sortie indique ENABLED" {
   run ./weather_sync data/segments/test1_simple.txt --analyze
   assert_success
   assert_output --partial "Weatherstats analysis: ENABLED"
}

@test "--analyze et -S fonctionnent ensemble" {
   run ./weather_sync data/segments/test1_simple.txt --analyze -S stats.txt
   assert_success
   [ -f stats.txt ]
   [ -d reports ]
}

@test "le fichier stats avec --analyze contient les rapports" {
   ./weather_sync data/segments/test1_simple.txt --analyze -S stats.txt > /dev/null 2>&1
   run grep "Rapports weatherstats generes" stats.txt
   assert_success
}

@test "pas de rapports generes pour transmission incomplete avec --analyze" {
   ./weather_sync data/segments/test_incomplet.txt --analyze > /dev/null 2>&1
   [ ! -f reports/YOW-20260401-summary.txt ]
}
