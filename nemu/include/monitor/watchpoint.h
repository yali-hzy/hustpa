#ifndef __WATCHPOINT_H__
#define __WATCHPOINT_H__

#include "common.h"

typedef struct watchpoint {
  int NO;
  struct watchpoint *next;

  /* TODO: Add more members if necessary */
  char expr[1024];
  uint32_t last_value;
  bool last_value_valid;

} WP;

WP* new_wp(char* args);
void free_wp(int no);

bool check_wp();
void display_wp();

#endif
