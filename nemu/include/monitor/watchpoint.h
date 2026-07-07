#ifndef __WATCHPOINT_H__
#define __WATCHPOINT_H__

#include "common.h"


// 监视点结构体定义
typedef struct watchpoint {
  int NO;                     // 监视点编号
  struct watchpoint *next;    // 指向下一个监视点的指针（链表结构）

  /* TODO: Add more members if necessary */
  char expr_str[128];         // 监视的表达式字符串
  uint32_t old_val;           // 表达式的旧值，用于检测变化
  int hitNum;                 // 监视点被命中的次数
} WP;


WP* new_wp();
void free_wp(WP *wp);

void print_watchpoint();
void set_watchpoint(char *expr);
void delete_watchpoint(int no);
bool check_watchpoint();

#endif
