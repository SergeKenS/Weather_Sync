#include "../include/checksum.h"

size_t calculate_checksum(const Segment *segment) {
   size_t somme = 0;

   somme += (size_t)segment->transmission_id;
   somme += (size_t)segment->segment_num;
   somme += (size_t)segment->year;
   somme += (size_t)segment->month;
   somme += (size_t)segment->day;
   somme += (size_t)segment->hour;
   somme += (size_t)(segment->temperature * 10.0);
   somme += (size_t)segment->priority;
   somme += (size_t)segment->is_final;

   for (int i = 0; segment->station_code[i] != '\0'; i++)
      somme += (size_t)segment->station_code[i];

   if (segment->raw_data != NULL) {
      for (int i = 0; segment->raw_data[i] != '\0'; i++)
         somme += (size_t)segment->raw_data[i];
   }

   return somme;
}

int verify_checksum(const Segment *segment) {
   return calculate_checksum(segment) == segment->checksum;
}
