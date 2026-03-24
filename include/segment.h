#ifndef SEGMENT_H
#define SEGMENT_H

#include <stdio.h>
#include <stddef.h>

typedef struct {
   int     transmission_id;
   char    station_code[5];
   int     segment_num;
   char    is_final;
   int     year;
   int     month;
   int     day;
   int     hour;
   double  temperature;
   int     priority;
   size_t  checksum;
   char   *raw_data;
} Segment;

typedef struct SegmentNode {
   Segment data;
   struct SegmentNode *next;
} SegmentNode;

/*
 * Lit le prochain segment depuis le fichier.
 * Retourne 1 si un segment a ete lu, 0 si fin de fichier.
 */
int get_segment(FILE *fichier, Segment *segment);

/*
 * Cree un noeud de segment alloue dynamiquement avec copie des donnees.
 */
SegmentNode *create_segment_node(Segment *segment);

/*
 * Libere une liste chainee de segments.
 */
void free_segment_list(SegmentNode *tete);

#endif
