#include "monitor/monitor.h"
#include "monitor/expr.h"
#include "monitor/watchpoint.h"
#include "nemu.h"

#include <string.h>
#include <stdlib.h>
#include <readline/readline.h>
#include <readline/history.h>

void cpu_exec(uint64_t);

/* We use the `readline' library to provide more flexibility to read from stdin. */
char* rl_gets() {
  static char *line_read = NULL;

  if (line_read) {
    free(line_read);
    line_read = NULL;
  }

  line_read = readline("(nemu) ");

  if (line_read && *line_read) {
    add_history(line_read);
  }

  return line_read;
}

static int cmd_c(char *args) {
  cpu_exec(-1);
  return 0;
}

static int cmd_q(char *args) {
  return -1;
}

static int cmd_help(char *args);

static int cmd_si(char *args);
static int cmd_info(char *args);
static int cmd_x(char *args);
static int cmd_p(char *args);
static int cmd_w(char *args);
static int cmd_d(char *args);

// cmd_table 相当于调试器的命令分发表。调试器主循环解析出用户输入的命令名后，就在这个表里查找对应项，然后调用对应的 handler 函数。
static struct {
  char *name;
  char *description;
  int (*handler) (char *);
} cmd_table [] = {
  { "help", "Display informations about all supported commands", cmd_help },
  { "c", "Continue the execution of the program", cmd_c },
  { "q", "Exit NEMU", cmd_q },

  /* TODO: Add more commands */
  {"si","Execution N instruction step by step",cmd_si},
  {"info","Print statues,'r' for registers,'w' for watchpoints",cmd_info},
  {"x","Scan memory",cmd_x},
  {"p", "Evaluate an expression", cmd_p},
  {"w", "Set a watchpoint", cmd_w},         
  {"d", "Delete a watchpoint by NO", cmd_d}
};

#define NR_CMD (sizeof(cmd_table) / sizeof(cmd_table[0]))

static int cmd_help(char *args) {
  /* extract the first argument */
  char *arg = strtok(NULL, " ");
  int i;

  if (arg == NULL) {
    /* no argument given */
    for (i = 0; i < NR_CMD; i ++) {
      printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
    }
  }
  else {
    for (i = 0; i < NR_CMD; i ++) {
      if (strcmp(arg, cmd_table[i].name) == 0) {
        printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
        return 0;
      }
    }
    printf("Unknown command '%s'\n", arg);
  }
  return 0;
}

// si [N] - 单步执行命令
// 功能：执行 N 条指令后暂停，若无参数则默认执行 1 条
// 参数：args 为命令行参数，可选的步数 N
// 返回：0 表示成功执行
static int cmd_si(char *args){
  // 使用 strtok 解析命令参数（注意：这里 args 已被主解析器处理过，此处用 NULL 获取下一个 token）
  char*arg=strtok(NULL," ");
  
  int n=0;
  // 无参数时默认执行单步
  if(arg==NULL){
    n=1;
  } 
  else{
    // 将参数转换为整数，失败则报错
    if(sscanf(arg,"%d",&n)<1){
      printf("Invalied argument %s. \n",arg);
      return 0;
    }
  }
  
  // 调用 CPU 执行接口，执行 n 条指令
  cpu_exec(n);
  return 0;
}

// info [r|w] - 信息查询命令
// 功能：根据参数显示不同的调试信息
// 参数：args 为命令行参数，可选值 'r'（寄存器）或 'w'（监视点）
// 返回：0 表示成功执行
static int cmd_info(char *args){
  // 解析子命令参数
  char*arg=strtok(NULL," ");
  
  // 无参数时提示用法
  if(arg==NULL){
    printf("Please input 'r' for registers or 'w' for watchpoints.\n");
    return 0;
  }

  // 显示通用寄存器信息（支持不同宽度访问）
  if(strcmp(arg,"r")==0){
    // 显示 eax/ax/al/ah 寄存器（32位/16位/8位）
    printf("eax: 0x%x\t|ax: 0x%x\t|al: 0x%x\t|ah: 0x%x\t\n",
      reg_l(R_EAX),reg_w(R_AX),reg_b(R_AL),reg_b(R_AH));
    printf("ecx: 0x%x\t|cx: 0x%x\t|cl: 0x%x\t|ch: 0x%x\t\n",
      reg_l(R_ECX),reg_w(R_CX),reg_b(R_CL),reg_b(R_CH));
    printf("edx: 0x%x\t|dx: 0x%x\t|dl: 0x%x\t|dh: 0x%x\t\n",
      reg_l(R_EDX),reg_w(R_DX),reg_b(R_DL),reg_b(R_DH));
    printf("ebx: 0x%x\t|bx: 0x%x\t|bl: 0x%x\t|bh: 0x%x\t\n",
      reg_l(R_EBX),reg_w(R_BX),reg_b(R_BL),reg_b(R_BH));

    // 显示栈指针和基址指针
    printf("esp: 0x%x\t|sp: 0x%x\n",reg_l(R_ESP),reg_w(R_SP));
    printf("ebp: 0x%x\t|bp: 0x%x\n",reg_l(R_EBP),reg_w(R_BP));
    // 显示变址寄存器
    printf("esi: 0x%x\t|si: 0x%x\n",reg_l(R_ESI),reg_w(R_SI));
    printf("edi: 0x%x\t|di: 0x%x\n",reg_l(R_EDI),reg_w(R_DI));

    // 显示指令指针（下一条要执行的指令地址）
    printf("eip: 0x%x\n",cpu.eip);
  } 
  // 显示监视点列表
  else if(strcmp(arg,"w")==0){
    print_watchpoint();  
  }
  // 无效参数处理
  else{
    printf("Please input 'r' or 'w'");
  }

  return 0;
}

// x N EXPR - 内存检查命令
// 功能：以表达式 EXPR 的值作为起始地址，连续读取 N 个 4 字节数据并显示
// 参数：N 为读取的字数，EXPR 为地址表达式
// 返回：0 表示成功执行
static int cmd_x(char *args){
  // 参数校验：无参数时显示用法
  if (args == NULL) {
    printf("Usage: x N EXPR\n");
    return 0;
  }

  // 解析第一个参数（读取的字数 N）
  char *arg_n = strtok(args, " ");
  if (arg_n == NULL) {
    printf("Usage: x N EXPR\n");
    return 0;
  }
  int n = 0;
  sscanf(arg_n, "%d", &n);

  // 定位第二个参数（地址表达式）
  char *arg_expr = arg_n + strlen(arg_n) + 1; 
  if (*arg_expr == '\0') {
    printf("Usage: x N EXPR\n");
    return 0;
  }

  // 解析地址表达式，获取虚拟地址
  bool success = false;
  vaddr_t addr = expr(arg_expr, &success);
  if (!success) {
    printf("Bad expression: %s\n", arg_expr);
    return 0;
  }

  // 循环读取并打印 N 个 4 字节数据
  for(int i = 0; i < n; i++){
    uint32_t val = vaddr_read(addr, 4);  // 从虚拟地址读取 4 字节
    printf("0x%08x:\t0x%08x\n", addr, val);
    addr += 4;  // 地址递增 4 字节
  }
  
  return 0;
}

// p EXPR - 表达式求值命令
// 功能：计算表达式 EXPR 的值并以十进制和十六进制格式打印结果
// 参数：EXPR 为要计算的表达式（支持寄存器名、常量、运算符等）
// 返回：0 表示成功执行
static int cmd_p(char *args) {
  // 参数校验：无参数时显示用法
  if (args == NULL) {
    printf("Usage: p EXPR\n");
    return 0;
  }

  bool success = false;

  // 调用表达式解析器计算表达式值
  uint32_t val = expr(args, &success);

  // 根据解析结果输出
  if (success) {
    printf("%u\t0x%08x\n", val, val);  // 十进制 + 十六进制
  } else {
    printf("Bad expression: %s\n", args);
  }

  return 0;
}

// w EXPR - 设置监视点命令
// 功能：为表达式 EXPR 设置监视点，当表达式的值发生变化时触发中断
// 参数：EXPR 为要监视的表达式（通常是内存地址或寄存器）
// 返回：0 表示成功执行
static int cmd_w(char *args){
  // 参数校验：无参数时显示用法
  if (args == NULL) {
    printf("Usage: w EXPR\n");
    return 0;
  }
  
  // 调用监视点设置函数
  set_watchpoint(args);
  return 0;
}

// d N - 删除监视点命令
// 功能：根据编号 N 删除指定的监视点
// 参数：N 为要删除的监视点编号
// 返回：0 表示成功执行
static int cmd_d(char *args){
  // 参数校验：无参数时显示用法
  if (args == NULL) {
    printf("Usage: d N\n");
    return 0;
  }
  int no;
  // 将参数转换为监视点编号
  if (sscanf(args, "%d", &no) == 1) {
    // 调用监视点删除函数
    delete_watchpoint(no);
  } else {
    printf("Invalid argument\n");
  }
  return 0;
}

void ui_mainloop(int is_batch_mode) {
  if (is_batch_mode) {
    cmd_c(NULL);
    return;
  }

  while (1) {
    char *str = rl_gets();
    char *str_end = str + strlen(str);

    /* extract the first token as the command */
    char *cmd = strtok(str, " ");
    if (cmd == NULL) { continue; }

    /* treat the remaining string as the arguments,
     * which may need further parsing
     */
    char *args = cmd + strlen(cmd) + 1;
    if (args >= str_end) {
      args = NULL;
    }

#ifdef HAS_IOE
    extern void sdl_clear_event_queue(void);
    sdl_clear_event_queue();
#endif

    int i;
    for (i = 0; i < NR_CMD; i ++) {
      if (strcmp(cmd, cmd_table[i].name) == 0) {
        if (cmd_table[i].handler(args) < 0) { return; }
        break;
      }
    }

    if (i == NR_CMD) { printf("Unknown command '%s'\n", cmd); }
  }
}