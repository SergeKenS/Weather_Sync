#ifndef CHECKSUM_H
#define CHECKSUM_H

#include "segment.h"

/*
 * Calcule le checksum d'un segment selon l'algorithme specifie.
 */
size_t calculate_checksum(const Segment *segment);

/*
 * Verifie si le checksum du segment correspond a la valeur attendue.
 * Retourne 1 si valide, 0 sinon.
 */
int verify_checksum(const Segment *segment);

#endif
