#include "monitor/watchpoint.h"
#include "monitor/expr.h"

#define NR_WP 32

static WP wp_pool[NR_WP] = {};
static WP *head = NULL, *free_ = NULL;

void init_wp_pool() {
  int i;
  for (i = 0; i < NR_WP; i ++) {
    wp_pool[i].NO = i;
    wp_pool[i].next = &wp_pool[i + 1];
  }
  wp_pool[NR_WP - 1].next = NULL;

  head = NULL;
  free_ = wp_pool;
}

/* TODO: Implement the functionality of watchpoint */

WP* new_wp(char* args) {
  if (free_ == NULL) {
    printf("No free watchpoint!\n");
    assert(0);
    return NULL;
  }
  WP* wp = free_;
  free_ = free_->next;

  strcpy(wp->expr, args);
  bool success;
  wp->last_value = expr(args, &success);
  wp->last_value_valid = success;
  if (!success)
    printf("Failed to evaluate expression: %s\n", args);
  else
    printf("Initial value: 0x%08x\n", wp->last_value);

  wp->next = head;
  head = wp;

  printf("Watchpoint %d: %s\n", wp->NO, wp->expr);
  return wp;
}

void free_wp(int no) {
  WP* wp = head;
  WP* prev = NULL;
  while (wp != NULL && wp->NO != no) {
    prev = wp;
    wp = wp->next;
  }
  if (wp == NULL) {
    printf("Watchpoint %d not found!\n", no);
    return;
  }
  if (prev == NULL)
    head = wp->next;
  else
    prev->next = wp->next;
  wp->next = free_;
  free_ = wp;
  printf("Watchpoint %d deleted.\n", no);
}

bool check_wp() {
  bool wp_triggered = false;
  WP* wp = head;
  while (wp != NULL) {
    bool success = false;
    uint32_t new_value = expr(wp->expr, &success);
    if (success != wp->last_value_valid || (success && wp->last_value != new_value)) {
      printf("Watchpoint %d: %s\n", wp->NO, wp->expr);
      if (wp->last_value_valid)
        printf("Old value = 0x%08x %10d\n", wp->last_value, wp->last_value);
      else
        printf("Old value = <invalid>\n");
      if (success)
        printf("New value = 0x%08x %10d\n", new_value, new_value);
      else
        printf("New value = <invalid>\n");
      wp->last_value = new_value;
      wp->last_value_valid = success;
      wp_triggered = true;
    }
    wp = wp->next;
  }
  return wp_triggered;
}

void display_wp() {
  WP* wp = head;
  if (wp == NULL) {
    printf("No active watchpoints.\n");
    return;
  }
  printf("Active watchpoints:\n");
  while (wp != NULL) {
    printf("Watchpoint %d: %s\n", wp->NO, wp->expr);
    wp = wp->next;
  }
}