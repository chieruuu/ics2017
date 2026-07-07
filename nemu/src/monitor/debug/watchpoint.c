#include "monitor/watchpoint.h"
#include "monitor/expr.h"

#define NR_WP 32

// wp_pool 是所有监视点节点的池
// free_ 是空闲链表
// head 是正在使用的监视点链表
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

// 从空闲链表分配一个监视点节点
// 功能：从 free_ 空闲链表头部取出一个节点，插入到 head 使用链表头部
// 返回：分配成功返回监视点指针，无空闲节点时断言失败
WP* new_wp() {
  // 检查空闲链表是否为空
  if (free_ == NULL) {
    printf("Error: No more free watchpoints! Please delete some first.\n");
    assert(0);  // 无可用监视点时终止程序
  }

  // 从空闲链表头部取出节点
  WP *wp = free_;
  free_ = free_->next;

  // 将节点插入使用链表头部（头插法）
  wp->next = head;
  head = wp;

  // 初始化监视点字段
  wp->expr_str[0] = '\0';  // 清空表达式字符串
  wp->old_val = 0;         // 初始化旧值为 0
  wp->hitNum = 0;          // 初始化命中次数为 0

  return wp;
}

// 将使用中的监视点归还到空闲链表
// 参数：wp 为要释放的监视点指针
// 功能：从使用链表中移除该节点，然后插入到空闲链表头部
void free_wp(WP *wp) {
  // 空指针检查
  if (wp == NULL) {
    return;
  }

  // 从使用链表中移除该节点
  if (head == wp) {
    // 如果是链表头节点
    head = head->next;
  }
  else {
    // 如果不是头节点，遍历找到前驱节点
    WP *curr = head;

    while (curr != NULL && curr->next != wp) {
      curr = curr->next;
    }

    if (curr != NULL) {
      // 找到前驱，调整链表指针
      curr->next = wp->next;
    }
    else {
      // 未找到该节点，说明不在使用链表中
      printf("Error: Watchpoint to free is not in the active list!\n");
      assert(0);
    }
  }

  // 将节点插入空闲链表头部
  wp->next = free_;
  free_ = wp;

  // 重置监视点字段（安全考虑）
  wp->expr_str[0] = '\0';
  wp->old_val = 0;
  wp->hitNum = 0;
 
}

// 打印所有已设置的监视点信息
// 功能：遍历使用链表，输出每个监视点的编号、表达式、旧值和命中次数
void print_watchpoint() {
  // 如果没有监视点，输出提示信息
  if (head == NULL) {
    printf("No watchpoints.\n");
    return;
  }

  // 打印表头
  printf("%-4s %-14s %-12s %s\n", "NO", "Expr", "Old Value", "Hit Times");
  
  // 遍历使用链表并打印每个监视点
  WP *curr = head;
  while (curr != NULL) {
    printf("%-4d %-14s 0x%08x   %d\n", 
           curr->NO, curr->expr_str, curr->old_val, curr->hitNum);
    curr = curr->next;
  }
}

// 设置一个新的监视点
// 参数：expr_arg 为监视点的表达式字符串（如内存地址、寄存器等）
// 功能：解析表达式并创建监视点，记录当前值作为旧值
void set_watchpoint(char *expr_arg) {
  bool success = false;
  // 先计算表达式当前值，验证表达式合法性
  uint32_t val = expr(expr_arg, &success);
  
  if (!success) {
    printf("Bad expression, watchpoint not set.\n");
    return;
  }  

  // 分配监视点节点
  WP *wp = new_wp();
  
  // 设置监视点字段
  strcpy(wp->expr_str, expr_arg);  // 保存表达式字符串
  wp->old_val = val;               // 记录当前值作为旧值（用于后续比较）
  wp->hitNum = 0;                  // 初始化命中次数

  printf("Watchpoint %d: %s\n", wp->NO, wp->expr_str); 
}

// 根据编号删除指定的监视点
// 参数：no 为要删除的监视点编号
// 功能：遍历使用链表找到对应编号的监视点并释放
void delete_watchpoint(int no) {
  WP *curr = head;
  
  // 遍历使用链表查找指定编号的监视点
  while (curr != NULL) {
    if (curr->NO == no) {
      // 找到后释放该监视点
      free_wp(curr); 
      printf("Watchpoint %d deleted.\n", no);
      return;
    }
    curr = curr->next;
  }

  // 未找到指定编号的监视点
  printf("Watchpoint %d not found.\n", no);
}

// 检查所有监视点是否被命中
// 返回：有监视点的值发生变化返回 true，否则返回 false
// 功能：在每条指令执行后调用，检查监视点表达式的值是否发生变化
bool check_watchpoint() {
  WP *curr = head;
  bool is_changed = false;  // 标记是否有监视点被命中

  // 遍历所有使用中的监视点
  while (curr != NULL) {
    bool success = false;
    // 重新计算表达式当前值
    uint32_t new_val = expr(curr->expr_str, &success);
    
    // 如果表达式计算成功且值发生变化
    if (success && new_val != curr->old_val) {
      // 输出命中信息
      printf("Hardware watchpoint %d: %s\n", curr->NO, curr->expr_str);
      printf("Old value = 0x%08x\n", curr->old_val);
      printf("New value = 0x%08x\n", new_val);

      // 更新旧值为新值，用于下次比较
      curr->old_val = new_val;
      // 增加命中次数
      curr->hitNum++;
      // 标记有变化发生
      is_changed = true;
    }
    
    curr = curr->next;
  }

  return is_changed;
}