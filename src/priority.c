#include <string.h>
#include "../include/priority.h"

int resolve_conflict(const Segment *existant, const Segment *nouveau) {
   if (nouveau->priority > existant->priority)
      return CONFLICT_REPLACE;
   if (nouveau->priority < existant->priority)
      return CONFLICT_KEEP_EXISTING;

   if (nouveau->segment_num > existant->segment_num)
      return CONFLICT_REPLACE;
   if (nouveau->segment_num < existant->segment_num)
      return CONFLICT_KEEP_EXISTING;

   if (existant->temperature == nouveau->temperature &&
       strcmp(existant->raw_data, nouveau->raw_data) == 0)
      return CONFLICT_DUPLICATE;

   return CONFLICT_CORRUPTED;
}
