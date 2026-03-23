#include "nemu.h"

/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
#include <regex.h>

enum {
  TK_NOTYPE = 256, TK_EQ,TK_NUM,TK_NEG,
  TK_HEX,TK_REG,TK_NEQ,TK_AND,TK_OR,TK_DEREF

  /* TODO: Add more token types */

};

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

static bool make_token(char *e) {
  int position = 0;
  int i;
  regmatch_t pmatch;

  nr_token = 0;

  while (e[position] != '\0') {
    /* Try all rules one by one. */
    for (i = 0; i < NR_REGEX; i ++) {
      if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0) {
        char *substr_start = e + position;
        int substr_len = pmatch.rm_eo;

        Log("match rules[%d] = \"%s\" at position %d with len %d: %.*s",
            i, rules[i].regex, position, substr_len, substr_len, substr_start);
        position += substr_len;

        /* TODO: Now a new token is recognized with rules[i]. Add codes
         * to record the token in the array `tokens'. For certain types
         * of tokens, some extra actions should be performed.
         */

	assert(nr_token < 32);

        switch (rules[i].token_type) {
	  case TK_NOTYPE:
	    break;
	  case TK_HEX:
	  case TK_REG:
	  case TK_NUM:
	    assert(substr_len < 32);
	    
	    tokens[nr_token].type=rules[i].token_type;	    
	    strncpy(tokens[nr_token].str,substr_start,substr_len);
	    tokens[nr_token].str[substr_len]='\0';

	    nr_token++;
	    break;
          default: 
	    tokens[nr_token].type = rules[i].token_type;
	    nr_token++;
	    break;
        }

        break;
      }
    }

    if (i == NR_REGEX) {
      printf("no match at position %d\n%s\n%*.s^\n", position, e, position, "");
      return false;
    }
  }

  return true;
}


bool is_op(int p){
  if (p < 0 || p >= nr_token) return false;
  int type = tokens[p].type;
  return (type == '+' || type == '-' || type == '*' || type == '/' ||
          type == TK_EQ || type == TK_NEQ || type == TK_AND || type == TK_OR ||
          type == '!' || type == TK_DEREF || type == TK_NEG);
}

int op_precedence(int type){
  switch(type){
    case TK_OR: return 1;
    case TK_AND: return 2;
    case TK_EQ:
    case TK_NEQ: return 3;
    case '+':
    case '-': return 4;
    case '*':
    case '/': return 5;
    case '!':
    case TK_NEG:
    case TK_DEREF: return 6; 
    default: return 0;
  }
}
bool check_parentheses(int p,int q){
  if (tokens[p].type != '(' || tokens[q].type != ')') {
    return false;
  }

  int paren_cnt=0;
  for(int i=p;i<=q;i++){
    if(tokens[i].type=='(')paren_cnt++;
    if(tokens[i].type==')')paren_cnt--;

    if(paren_cnt==0&&i!=q) return false;
  }  
  return paren_cnt==0;
}

uint32_t eval(int p,int q){
  if(p>q){
    assert(0);
    return 0;
  }
  else if (p == q){
    if (tokens[p].type == TK_NUM) return atoi(tokens[p].str);
    else if (tokens[p].type == TK_HEX) return strtol(tokens[p].str,NULL,16);
    else if (tokens[p].type == TK_REG) {
      if      (strcmp(tokens[p].str, "$eax") == 0) return reg_l(R_EAX);
      else if (strcmp(tokens[p].str, "$ecx") == 0) return reg_l(R_ECX);
      else if (strcmp(tokens[p].str, "$edx") == 0) return reg_l(R_EDX);
      else if (strcmp(tokens[p].str, "$ebx") == 0) return reg_l(R_EBX);
      else if (strcmp(tokens[p].str, "$esp") == 0) return reg_l(R_ESP);
      else if (strcmp(tokens[p].str, "$ebp") == 0) return reg_l(R_EBP);
      else if (strcmp(tokens[p].str, "$esi") == 0) return reg_l(R_ESI);
      else if (strcmp(tokens[p].str, "$edi") == 0) return reg_l(R_EDI);
      else if (strcmp(tokens[p].str, "$eip") == 0) return cpu.eip;
      
      else if (strcmp(tokens[p].str, "$ax") == 0) return reg_w(R_AX);
      else if (strcmp(tokens[p].str, "$cx") == 0) return reg_w(R_CX);
      else if (strcmp(tokens[p].str, "$dx") == 0) return reg_w(R_DX);
      else if (strcmp(tokens[p].str, "$bx") == 0) return reg_w(R_BX);
      else if (strcmp(tokens[p].str, "$sp") == 0) return reg_w(R_SP);
      else if (strcmp(tokens[p].str, "$bp") == 0) return reg_w(R_BP);
      else if (strcmp(tokens[p].str, "$si") == 0) return reg_w(R_SI); 
      else if (strcmp(tokens[p].str, "$di") == 0) return reg_w(R_DI); 
      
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
  else if(check_parentheses(p,q)){
    return eval(p+1,q-1);
  }
  else {
    int op=-1;
    int min_prec=100;
    int paren_cnt=0;

    for(int i=p;i<=q;i++){
      if (tokens[i].type == '(') { paren_cnt++; continue; }
      if (tokens[i].type == ')') { paren_cnt--; continue; }
      if (paren_cnt != 0) continue;

      if(is_op(i)){
        int cur_prec=op_precedence(tokens[i].type);
        if((cur_prec == 6 && cur_prec < min_prec) || 
		(cur_prec != 6 && cur_prec <= min_prec)){
          min_prec=cur_prec;
	  op=i;
        }
      }
    }

    assert(op!=-1);

    int op_type = tokens[op].type;
    if (op_type == '!' || op_type == TK_DEREF || op_type == TK_NEG){
      uint32_t val = eval(op + 1, q);
      if (op_type == '!') return !val;
      if (op_type == TK_DEREF) return vaddr_read(val, 4);
      if (op_type == TK_NEG) return -val;
    }

    uint32_t val1 = eval(p, op - 1); 
    uint32_t val2 = eval(op + 1, q);
 
    switch (op_type) {
      case '+': return val1 + val2; 
      case '-': return val1 - val2; 
      case '*': return val1 * val2; 
      case '/': return val1 / val2;
      case TK_EQ: return val1 == val2;
      case TK_NEQ: return val1 != val2;
      case TK_AND: return val1 && val2;
      case TK_OR: return val1 || val2; 
      default: assert(0);
    }
  }
  return 0;
}

uint32_t expr(char *e, bool *success) {
  if (!make_token(e)) {
    *success = false;
    return 0;
  }

  /* TODO: Insert codes to evaluate the expression. */
  
  for(int i=0;i<nr_token;i++){
    if(tokens[i].type == '*' || tokens[i].type == '-' ){
      if (i == 0 || (tokens[i - 1].type != TK_NUM && 
                     tokens[i - 1].type != TK_HEX && 
                     tokens[i - 1].type != TK_REG && 
                     tokens[i - 1].type != ')')) {
        if (tokens[i].type == '*') tokens[i].type = TK_DEREF;
	else tokens[i].type = TK_NEG; 
      }
    }
  }

  *success=true;
  return eval(0,nr_token-1);
}
