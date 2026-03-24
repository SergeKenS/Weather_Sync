#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include "../include/weatherstats_integration.h"

int generate_weatherstats_report(const char *nom_fichier, const char *dossier_sortie) {
   mkdir(dossier_sortie, 0755);

   char nom_base[128];
   strncpy(nom_base, nom_fichier, sizeof(nom_base) - 1);
   nom_base[sizeof(nom_base) - 1] = '\0';
   char *point = strrchr(nom_base, '.');
   if (point)
      *point = '\0';

   char commande[512];
   const char *commandes[] = {"summary", "report", "range"};

   for (int i = 0; i < 3; i++) {
      snprintf(commande, sizeof(commande),
         "./weatherstats/weatherstats %s data/synced/%s > %s/%s-%s.txt",
         commandes[i], nom_fichier, dossier_sortie, nom_base, commandes[i]);

      if (system(commande) != 0)
         return 0;
   }

   return 1;
}
