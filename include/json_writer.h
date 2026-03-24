#ifndef JSON_WRITER_H
#define JSON_WRITER_H

#include "transmission.h"

/*
 * Ecrit le rapport de synchronisation au format JSON.
 * Retourne 1 si succes, 0 sinon.
 */
int write_sync_report(const char *nom_fichier, TransmissionNode *tete);

#endif
