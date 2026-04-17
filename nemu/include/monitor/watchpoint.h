#ifndef __WATCHPOINT_H__
#define __WATCHPOINT_H__

#include "common.h"

typedef struct watchpoint {
  int NO;
  struct watchpoint *next;

  /* TODO: Add more members if necessary */
  char expr_str[128]; 
  uint32_t old_val;
  int hitNum;
} WP;


WP* new_wp();
void free_wp(WP *wp);

void print_watchpoint();
void set_watchpoint(char *expr);
void delete_watchpoint(int no);
bool check_watchpoint();

#endif
