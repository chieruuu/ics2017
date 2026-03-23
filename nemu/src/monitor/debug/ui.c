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

// si
static int cmd_si(char *args){
  char*arg=strtok(NULL," ");
  
  int n=0;
  if(arg==NULL){
    n=1;
  } 
  else{
    if(sscanf(arg,"%d",&n)<1){
      printf("Invalied argument %s. \n",arg);
      return 0;
    }
  }
  
  cpu_exec(n);
  return 0;
}

// info
static int cmd_info(char *args){
  char*arg=strtok(NULL," ");
  
  if(arg==NULL){
    printf("Please input 'r' for registers or 'w' for watchpoints.\n");
    return 0;
  }

  if(strcmp(arg,"r")==0){
    printf("eax: 0x%x\t|ax: 0x%x\t|al: 0x%x\t|ah: 0x%x\t\n",
      reg_l(R_EAX),reg_w(R_AX),reg_b(R_AL),reg_b(R_AH));
    printf("ecx: 0x%x\t|cx: 0x%x\t|cl: 0x%x\t|ch: 0x%x\t\n",
      reg_l(R_ECX),reg_w(R_CX),reg_b(R_CL),reg_b(R_CH));
    printf("edx: 0x%x\t|dx: 0x%x\t|dl: 0x%x\t|dh: 0x%x\t\n",
      reg_l(R_EDX),reg_w(R_DX),reg_b(R_DL),reg_b(R_DH));
    printf("ebx: 0x%x\t|bx: 0x%x\t|bl: 0x%x\t|bh: 0x%x\t\n",
      reg_l(R_EBX),reg_w(R_BX),reg_b(R_BL),reg_b(R_BH));

    printf("esp: 0x%x\t|sp: 0x%x\n",reg_l(R_ESP),reg_w(R_SP));
    printf("ebp: 0x%x\t|bp: 0x%x\n",reg_l(R_EBP),reg_w(R_BP));
    printf("esi: 0x%x\t|si: 0x%x\n",reg_l(R_EBP),reg_w(R_SI));
    printf("edi: 0x%x\t|di: 0x%x\n",reg_l(R_EDI),reg_w(R_DI));

    printf("eip: 0x%x\n",cpu.eip);
  } 
  else if(strcmp(arg,"w")==0){
    print_watchpoint();  
  }
  else{
    printf("Please input 'r' or 'w'");
  }

  return 0;
}

// x
static int cmd_x(char *args){
  if (args == NULL) {
    printf("Usage: x N EXPR\n");
    return 0;
  }

  char *arg_n = strtok(args, " ");
  if (arg_n == NULL) {
    printf("Usage: x N EXPR\n");
    return 0;
  }
  int n = 0;
  sscanf(arg_n, "%d", &n);

  char *arg_expr = arg_n + strlen(arg_n) + 1; 
  if (*arg_expr == '\0') {
    printf("Usage: x N EXPR\n");
    return 0;
  }

  bool success = false;
  vaddr_t addr = expr(arg_expr, &success);
  if (!success) {
    printf("Bad expression: %s\n", arg_expr);
    return 0;
  }

  for(int i = 0; i < n; i++){
    uint32_t val = vaddr_read(addr, 4);
    // 格式化输出：地址占位 8 字符，数值补齐前导 0
    printf("0x%08x:\t0x%08x\n", addr, val);
    addr += 4;
  }
  
  return 0;
}

// p
static int cmd_p(char *args) {
  if (args == NULL) {
    printf("Usage: p EXPR\n");
    return 0;
  }

  bool success = false;

  uint32_t val = expr(args, &success);

  if (success) {
    printf("%u\t0x%08x\n", val, val); 
  } else {
    printf("Bad expression: %s\n", args);
  }

  return 0;
}

// w
static int cmd_w(char *args){
  if (args == NULL) {
    printf("Usage: w EXPR\n");
    return 0;
  }
  
  set_watchpoint(args);
  return 0;
}

// d
static int cmd_d(char *args){
  if (args == NULL) {
    printf("Usage: d N\n");
    return 0;
  }
  int no;
  if (sscanf(args, "%d", &no) == 1) {
    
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
