#include "monitor/watchpoint.h"
#include "monitor/expr.h"

#define NR_WP 32

static WP wp_pool[NR_WP];
static WP *head, *free_;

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
WP* new_wp() {
  if (free_ == NULL) {
    printf("Error: No more free watchpoints! Please delete some first.\n");
    assert(0); 
  }

  WP *wp = free_;
  free_ = free_->next;

  wp->next = head;
  head = wp;

  wp->expr_str[0] = '\0';
  wp->old_val = 0;
  wp->hitNum = 0;

  return wp;
}


void free_wp(WP *wp) {
  if (wp == NULL) {
    return;
  }

  if (head == wp) {
    head = head->next;
  }
  else {
    WP *curr = head;

    while (curr != NULL && curr->next != wp) {
      curr = curr->next;
    }

    if(curr!=NULL){
      curr->next=wp->next;
    }
    else {
      printf("Error: Watchpoint to free is not in the active list!\n");
      assert(0);
    }
  }

  wp->next = free_;
  free_ = wp;

  wp->expr_str[0] = '\0';
  wp->old_val = 0;
  wp->hitNum = 0;
 
}

void print_watchpoint() {
  if (head == NULL) {
    printf("No watchpoints.\n");
    return;
  }

  printf("%-4s %-14s %-12s %s\n", "NO", "Expr", "Old Value", "Hit Times");
  WP *curr = head;
  while(curr!=NULL){
    printf("%-4d %-24s 0x%08x   %d\n"
	,curr->NO,curr->expr_str,curr->old_val,curr->hitNum);
    curr=curr->next;
  }

}

void set_watchpoint(char *expr_arg) {
  bool sucess=false;
  uint32_t val=expr(expr_arg,&sucess);
  if(!sucess){
    printf("Bad expression, watchpoint not set.\n");
    return;
  }  

  WP *wp = new_wp();
  strcpy(wp->expr_str,expr_arg);
  wp->old_val=val;
  wp->hitNum=0;

  printf("Watchpoint %d: %s\n", wp->NO, wp->expr_str); 
}

void delete_watchpoint(int no) {
  WP *curr = head;
  while (curr != NULL) {
    if (curr->NO == no) {
      free_wp(curr); 
      printf("Watchpoint %d deleted.\n", no);
      return;
    }
    curr = curr->next;
  }

  printf("Watchpoint %d not found.\n", no);
}

bool check_watchpoint() {
  WP*curr=head;
  bool is_changed=false;

  while(curr!=NULL){
    bool success=false;
    uint32_t new_val=expr(curr->expr_str,&success);
    
    if(success&&new_val!=curr->old_val){
      printf("Hardware watchpoint %d: %s\n", curr->NO, curr->expr_str);
      printf("Old value = 0x%08x\n", curr->old_val);
      printf("New value = 0x%08x\n", new_val);

      curr->old_val=new_val;
      curr->hitNum++;
      is_changed=true;
    }
    
    curr=curr->next;
  }

  return is_changed;
}
