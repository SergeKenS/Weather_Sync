#ifndef WEATHERSTATS_INTEGRATION_H
#define WEATHERSTATS_INTEGRATION_H

/*
 * Execute weatherstats sur un fichier genere pour produire les 3 rapports.
 * Retourne 1 si succes, 0 sinon.
 */
int generate_weatherstats_report(const char *nom_fichier, const char *dossier_sortie);

#endif
