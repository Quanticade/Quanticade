#ifndef SEARCH_H
#define SEARCH_H

#include "structs.h"
void search_position(position_t *pos, thread_t *thread);
void init_reductions(void);

extern int16_t prev_move_score;

#endif
