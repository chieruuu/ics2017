#include "nemu.h"

/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
#include <regex.h>

// Token 类型
enum {
  TK_NOTYPE = 256, TK_EQ,TK_NUM,TK_NEG,
  TK_HEX,TK_REG,TK_NEQ,TK_AND,TK_OR,TK_DEREF

  /* TODO: Add more token types */

};

// 正则表达式规则
// 词法分析通过正则表达式从左到右扫描输入字符串，将其切成 Token。规则顺序很重要，长 Token 和特殊 Token 要优先匹配，比如十六进制要放在十进制前面，双字符运算符要放在单字符运算符前面。
static struct rule {
  char *regex;
  int token_type;
} rules[] = {

  /* TODO: Add more rules.
   * Pay attention to the precedence level of different rules.
   */

  {" +", TK_NOTYPE},    // spaces
  {"0x[0-9a-fA-F]+",TK_HEX},
  {"[0-9]+", TK_NUM},
  {"\\$[a-zA-Z]+",TK_REG},
  {"==", TK_EQ},      
  {"!=", TK_NEQ},      
  {"&&", TK_AND},      
  {"\\|\\|", TK_OR},
  {"!",'!'},
  {"\\+", '+'},         // plus
  {"-",'-'},
  {"\\*",'*'},	
  {"/",'/'},		
  {"\\(",'('},
  {"\\)",')'}
};

#define NR_REGEX (sizeof(rules) / sizeof(rules[0]) )

static regex_t re[NR_REGEX];

/* Rules are used for many times.
 * Therefore we compile them only once before any usage.
 */
void init_regex() {
  int i;
  char error_msg[128];
  int ret;

  for (i = 0; i < NR_REGEX; i ++) {
    ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED);
    if (ret != 0) {
      regerror(ret, &re[i], error_msg, 128);
      panic("regex compilation failed: %s\n%s", error_msg, rules[i].regex);
    }
  }
}

typedef struct token {
  int type;
  char str[32];
} Token;

Token tokens[32];
int nr_token;

// 将字符串表达式切分为 Token 序列
// 参数：e 为输入的表达式字符串
// 返回：解析成功返回 true，失败返回 false
static bool make_token(char *e) {
  int position = 0;      // 当前解析位置
  int i;
  regmatch_t pmatch;     // 正则匹配结果

  nr_token = 0;          // 重置 Token 计数器

  // 逐字符扫描表达式字符串
  while (e[position] != '\0') {
    /* 依次尝试所有正则规则 */
    for (i = 0; i < NR_REGEX; i ++) {
      // 使用正则表达式匹配当前位置的子串
      if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0) {
        char *substr_start = e + position;      // 匹配子串起始地址
        int substr_len = pmatch.rm_eo;          // 匹配子串长度

        Log("match rules[%d] = \"%s\" at position %d with len %d: %.*s",
            i, rules[i].regex, position, substr_len, substr_len, substr_start);
        position += substr_len;                 // 移动解析位置

        assert(nr_token < 32);                  // 确保 Token 数组不溢出

        // 根据 Token 类型进行不同处理
        switch (rules[i].token_type) {
	  case TK_NOTYPE:                        // 无类型（跳过空白等）
	    break;
	  case TK_HEX:                           // 十六进制数
	  case TK_REG:                           // 寄存器名
	  case TK_NUM:                           // 十进制数
	    assert(substr_len < 32);             // 确保字符串长度不溢出
	    
	    tokens[nr_token].type = rules[i].token_type;  // 设置 Token 类型
	    strncpy(tokens[nr_token].str, substr_start, substr_len);  // 复制字符串
	    tokens[nr_token].str[substr_len] = '\0';      // 添加字符串结束符

	    nr_token++;
	    break;
          default:                             // 运算符等其他类型
	    tokens[nr_token].type = rules[i].token_type;
	    nr_token++;
	    break;
        }

        break;                                  // 找到匹配后跳出规则循环
      }
    }

    // 如果所有规则都不匹配，说明表达式格式错误
    if (i == NR_REGEX) {
      printf("no match at position %d\n%s\n%.*s^\n", position, e, position, "");
      return false;
    }
  }

  return true;
}

// 检查指定位置的 Token 是否为运算符
// 参数：p 为 Token 数组索引
// 返回：是运算符返回 true，否则返回 false
bool is_op(int p){
  // 边界检查：索引越界则不是运算符
  if (p < 0 || p >= nr_token) return false;
  int type = tokens[p].type;
  // 判断是否为支持的运算符类型
  return (type == '+' || type == '-' || type == '*' || type == '/' ||
          type == TK_EQ || type == TK_NEQ || type == TK_AND || type == TK_OR ||
          type == '!' || type == TK_DEREF || type == TK_NEG);
}

// 获取运算符的优先级
// 参数：type 为运算符的 Token 类型
// 返回：优先级数值，数字越小优先级越低，越晚计算（越可能成为主运算符）
// 优先级顺序（从低到高）：
//   1: || (逻辑或)
//   2: && (逻辑与)
//   3: ==, != (相等比较)
//   4: +, - (加减)
//   5: *, / (乘除)
//   6: !, TK_NEG(负号), TK_DEREF(解引用) (单目运算符)
int op_precedence(int type){
  switch(type){
    case TK_OR: return 1;                        // 最低优先级
    case TK_AND: return 2;
    case TK_EQ:
    case TK_NEQ: return 3;
    case '+':
    case '-': return 4;
    case '*':
    case '/': return 5;
    case '!':
    case TK_NEG:
    case TK_DEREF: return 6;                     // 最高优先级
    default: return 0;                           // 非运算符返回 0
  }
}

// 判断子表达式是否被一对完整匹配的括号包围
// 参数：p 为子表达式起始索引，q 为子表达式结束索引
// 返回：是完整括号包围返回 true，否则返回 false
// 注意：不是简单判断首尾是否为括号，而是验证括号是否真正匹配包围整个表达式
bool check_parentheses(int p, int q){
  // 快速检查：首尾不是括号则直接返回 false
  if (tokens[p].type != '(' || tokens[q].type != ')') {
    return false;
  }

  int paren_cnt = 0;  // 括号层数计数器
  for (int i = p; i <= q; i++) {
    if (tokens[i].type == '(') paren_cnt++;   // 遇到左括号，层数加 1
    if (tokens[i].type == ')') paren_cnt--;   // 遇到右括号，层数减 1

    // 如果中途层数回到 0，说明最外层括号提前闭合
    if (paren_cnt == 0 && i != q) return false;
  }  
  // 最终层数为 0 说明括号完全匹配
  return paren_cnt == 0;
}

// 递归求值函数
// 参数：p 为子表达式起始索引，q 为子表达式结束索引
// 返回：表达式求值结果（32位无符号整数）
uint32_t eval(int p, int q){
  // 异常情况：空表达式
  if (p > q) {
    assert(0);
    return 0;
  }
  // 基准情况：单个 Token（终结符）
  else if (p == q) {
    // 十进制数字
    if (tokens[p].type == TK_NUM) return atoi(tokens[p].str);
    // 十六进制数字
    else if (tokens[p].type == TK_HEX) return strtol(tokens[p].str, NULL, 16);
    // 寄存器（支持 32/16/8 位宽度）
    else if (tokens[p].type == TK_REG) {
      // 32 位寄存器
      if      (strcmp(tokens[p].str, "$eax") == 0) return reg_l(R_EAX);
      else if (strcmp(tokens[p].str, "$ecx") == 0) return reg_l(R_ECX);
      else if (strcmp(tokens[p].str, "$edx") == 0) return reg_l(R_EDX);
      else if (strcmp(tokens[p].str, "$ebx") == 0) return reg_l(R_EBX);
      else if (strcmp(tokens[p].str, "$esp") == 0) return reg_l(R_ESP);
      else if (strcmp(tokens[p].str, "$ebp") == 0) return reg_l(R_EBP);
      else if (strcmp(tokens[p].str, "$esi") == 0) return reg_l(R_ESI);
      else if (strcmp(tokens[p].str, "$edi") == 0) return reg_l(R_EDI);
      else if (strcmp(tokens[p].str, "$eip") == 0) return cpu.eip;
      
      // 16 位寄存器
      else if (strcmp(tokens[p].str, "$ax") == 0) return reg_w(R_AX);
      else if (strcmp(tokens[p].str, "$cx") == 0) return reg_w(R_CX);
      else if (strcmp(tokens[p].str, "$dx") == 0) return reg_w(R_DX);
      else if (strcmp(tokens[p].str, "$bx") == 0) return reg_w(R_BX);
      else if (strcmp(tokens[p].str, "$sp") == 0) return reg_w(R_SP);
      else if (strcmp(tokens[p].str, "$bp") == 0) return reg_w(R_BP);
      else if (strcmp(tokens[p].str, "$si") == 0) return reg_w(R_SI); 
      else if (strcmp(tokens[p].str, "$di") == 0) return reg_w(R_DI); 
      
      // 8 位寄存器
      else if (strcmp(tokens[p].str, "$al") == 0) return reg_b(R_AL);
      else if (strcmp(tokens[p].str, "$cl") == 0) return reg_b(R_CL);
      else if (strcmp(tokens[p].str, "$dl") == 0) return reg_b(R_DL);
      else if (strcmp(tokens[p].str, "$bl") == 0) return reg_b(R_BL); 
      else if (strcmp(tokens[p].str, "$ah") == 0) return reg_b(R_AH);
      else if (strcmp(tokens[p].str, "$ch") == 0) return reg_b(R_CH);
      else if (strcmp(tokens[p].str, "$dh") == 0) return reg_b(R_DH);
      else if (strcmp(tokens[p].str, "$bh") == 0) return reg_b(R_BH);
      else {
        printf("Unknown register %s\n", tokens[p].str);
        assert(0);
        return 0;
      }
    }
  }
  // 去除外层括号（如果存在）
  else if (check_parentheses(p, q)) {
    return eval(p + 1, q - 1);
  }
  // 递归分解：找到主运算符，分左右子表达式求值
  else {
    int op = -1;           // 主运算符位置
    int min_prec = 100;    // 最低优先级（初始化为较大值）
    int paren_cnt = 0;     // 括号层数

    // 遍历 Token 序列，寻找优先级最低的运算符（主运算符）
    for (int i = p; i <= q; i++) {
      if (tokens[i].type == '(') { paren_cnt++; continue; }
      if (tokens[i].type == ')') { paren_cnt--; continue; }
      if (paren_cnt != 0) continue;  // 跳过括号内的内容

      if (is_op(i)) {
        int cur_prec = op_precedence(tokens[i].type);
        // 选择优先级最低的运算符作为主运算符
        // 对于同级运算符，单目运算符取最左边，双目运算符取最右边（保证左结合）
        if ((cur_prec == 6 && cur_prec < min_prec) || 
            (cur_prec != 6 && cur_prec <= min_prec)) {
          min_prec = cur_prec;
          op = i;
        }
      }
    }

    assert(op != -1);  // 必须找到主运算符

    int op_type = tokens[op].type;
    // 单目运算符：!（逻辑非）、TK_DEREF（解引用）、TK_NEG（负号）
    if (op_type == '!' || op_type == TK_DEREF || op_type == TK_NEG) {
      uint32_t val = eval(op + 1, q);  // 递归求值右子表达式
      if (op_type == '!') return !val;
      if (op_type == TK_DEREF) return vaddr_read(val, 4);  // 从地址读取 4 字节
      if (op_type == TK_NEG) return -val;
    }

    // 双目运算符：递归求值左右子表达式
    uint32_t val1 = eval(p, op - 1); 
    uint32_t val2 = eval(op + 1, q);
 
    // 根据运算符类型执行相应运算
    switch (op_type) {
      case '+': return val1 + val2; 
      case '-': return val1 - val2; 
      case '*': return val1 * val2; 
      case '/': return val1 / val2;
      case TK_EQ: return val1 == val2;      // 相等比较
      case TK_NEQ: return val1 != val2;     // 不等比较
      case TK_AND: return val1 && val2;     // 逻辑与
      case TK_OR: return val1 || val2;      // 逻辑或
      default: assert(0);
    }
  }
  return 0;
}

// 表达式求值对外接口
// 参数：
//   e: 输入的表达式字符串（支持数字、寄存器、运算符、括号等）
//   success: 输出参数，用于标识求值是否成功
// 返回：表达式求值结果（32位无符号整数）
// 支持的表达式特性：
//   - 十进制数字（如 123）和十六进制数字（如 0x1a）
//   - 寄存器访问（如 $eax, $ax, $al）
//   - 算术运算符：+、-、*、/
//   - 比较运算符：==、!=
//   - 逻辑运算符：&&、||、!
//   - 单目运算符：负号（-）、解引用（*）
//   - 括号改变优先级
uint32_t expr(char *e, bool *success) {
  // 第一步：词法分析，将字符串拆分为 Token 序列
  if (!make_token(e)) {
    *success = false;
    return 0;
  }

  // 第二步：处理单目运算符的二义性
  // 规则：如果 * 或 - 左边不是操作数（数字、寄存器、右括号），
  //       则将其解释为单目运算符（解引用或负号）
  for (int i = 0; i < nr_token; i++) {
    if (tokens[i].type == '*' || tokens[i].type == '-') {
      // 判断左边是否为操作数
      if (i == 0 || (tokens[i - 1].type != TK_NUM && 
                     tokens[i - 1].type != TK_HEX && 
                     tokens[i - 1].type != TK_REG && 
                     tokens[i - 1].type != ')')) {
        if (tokens[i].type == '*') tokens[i].type = TK_DEREF;  // 解引用
        else tokens[i].type = TK_NEG;                          // 负号
      }
    }
  }

  // 第三步：递归求值
  *success = true;
  return eval(0, nr_token - 1);
}