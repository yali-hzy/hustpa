#include "nemu.h"

/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <sys/types.h>
#include <regex.h>
#include <stdlib.h>

enum {
  TK_NOTYPE = 256, TK_EQ, TK_NEQ, TK_LEQ, TK_GEQ,
  TK_AND, TK_OR,
  TK_SHL, TK_SAR,
  TK_NUM_DEC, TK_NUM_HEX, TK_REG, TK_VAR, 
  TK_DEREF, TK_POSITIVE, TK_NEGATIVE,
  /* TODO: Add more token types */
};

static struct rule {
  char *regex;
  int token_type;
} rules[] = {

  /* TODO: Add more rules.
   * Pay attention to the precedence level of different rules.
   */

  {"0[xX][0-9a-fA-F]+", TK_NUM_HEX},  // hexadecimal number
  {"[1-9][0-9]*|0", TK_NUM_DEC},      // decimal number
  {"\\$[a-zA-Z0-9]+", TK_REG},        // register
  {"[a-zA-Z_][a-zA-Z0-9_]*", TK_VAR}, // variable
  {" +", TK_NOTYPE},                  // spaces
  {"==", TK_EQ},                      // equal
  {"!=", TK_NEQ},                     // not equal
  {"<=", TK_LEQ},                     // less equal
  {">=", TK_GEQ},                     // greater equal
  {"&&", TK_AND},                     // and
  {"\\|\\|", TK_OR},                  // or
  {"<<", TK_SHL},                     // left shift
  {">>", TK_SAR},                     // right shift
  {"\\+", '+'},                       // plus
  {"-", '-'},                         // minus
  {"\\*", '*'},                       // multiply
  {"/", '/'},                         // divide
  {"\\(", '('},                       // left parenthesis
  {"\\)", ')'},                       // right parenthesis
  {"&", '&'},                         // bitwise and
  {"^", '^'},                         // bitwise xor
  {"\\|", '|'},                       // bitwise or
  {"~", '~'},                         // bitwise not
  {"!", '!'},                         // not
  {"<", '<'},                         // less than
  {">", '>'},                         // greater than
};

#define NR_REGEX (sizeof(rules) / sizeof(rules[0]) )

static regex_t re[NR_REGEX] = {};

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

static Token tokens[32] __attribute__((used)) = {};
static int nr_token __attribute__((used))  = 0;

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

        // Log("match rules[%d] = \"%s\" at position %d with len %d: %.*s",
        //     i, rules[i].regex, position, substr_len, substr_len, substr_start);
        position += substr_len;

        /* TODO: Now a new token is recognized with rules[i]. Add codes
         * to record the token in the array `tokens'. For certain types
         * of tokens, some extra actions should be performed.
         */

        switch (rules[i].token_type) {
          case TK_NOTYPE:
            break;
          case '+':
          case '-':
          case '*':
          case '/':
          case '(':
          case ')':
          case TK_EQ:
          case TK_NEQ:
          case TK_LEQ:
          case TK_GEQ:
          case TK_AND:
          case TK_OR:
          case TK_SHL:
          case TK_SAR:
          case '<':
          case '>':
          case '&':
          case '^':
          case '|':
          case '~':
          case '!':
          case TK_NUM_DEC:
          case TK_NUM_HEX:
          case TK_REG:
          case TK_VAR:
            Assert(substr_len < 32, "token is too long!");
            tokens[nr_token].type = rules[i].token_type;
            strncpy(tokens[nr_token].str, substr_start, substr_len);
            tokens[nr_token].str[substr_len] = '\0';
            nr_token++;
            break;
          default:
            panic("unknown token type %d", rules[i].token_type);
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

bool check_parentheses(int p, int q) {
  assert(p < q);
  if (tokens[p].type != '(' || tokens[q].type != ')')
    return false;
  int cnt = 0;
  for (int i = p; i < q; i++) {
    if (tokens[i].type == '(')
      cnt++;
    else if (tokens[i].type == ')') {
      cnt--;
      if (cnt == 0)
        return false;
    }
  }
  return cnt == 1;
}

bool is_uniary_op(int type) {
  return type == TK_DEREF || type == TK_POSITIVE || type == TK_NEGATIVE || type == '!' || type == '~';
}

bool is_op(int type) {
  return type == '+' || type == '-' || type == '*' || type == '/' ||
         type == TK_EQ || type == TK_NEQ || type == TK_LEQ || type == TK_GEQ ||
         type == TK_AND || type == TK_OR ||
         type == TK_SHL || type == TK_SAR ||
         type == '<' || type == '>' ||
         type == '&' || type == '|' || type == '^' ||
         type == TK_DEREF || type == TK_POSITIVE || type == TK_NEGATIVE ||
         type == '!' || type == '~';
}

int get_op_precedence(int type) {
  switch (type) {
    case TK_POSITIVE:
    case TK_NEGATIVE:
    case '!':
    case '~':
    case TK_DEREF:
      return 2;
    case '*':
    case '/':
      return 3;
    case '+':
    case '-':
      return 4;
    case TK_SHL:
    case TK_SAR:
      return 5;
    case '<':
    case '>':
    case TK_LEQ:
    case TK_GEQ:
      return 6;
    case TK_EQ:
    case TK_NEQ:
      return 7;
    case '&':
      return 8;
    case '^':
      return 9;
    case '|':
      return 10;
    case TK_AND:
      return 11;
    case TK_OR:
      return 12;
    default:
      return 0;
  }
}

int get_op_associativity(int type) {
  switch (type) {
    case TK_POSITIVE:
    case TK_NEGATIVE:
    case '!':
    case '~':
    case TK_DEREF:
      return 2; // right to left
    case '*':
    case '/':
    case '+':
    case '-':
    case TK_SHL:
    case TK_SAR:
    case '<':
    case '>':
    case TK_LEQ:
    case TK_GEQ:
    case TK_EQ:
    case TK_NEQ:
    case '&':
    case '^':
    case '|':
    case TK_AND:
    case TK_OR:
      return 1; // left to right
    default:
      return 0;
  }
}

int get_main_op(int p, int q) {
  int main_op = -1;
  int main_op_precedence = 0;
  int parentheses_cnt = 0;
  for (int i = p; i <= q; i++) {
    if (tokens[i].type == '(')
      parentheses_cnt++;
    else if (tokens[i].type == ')')
      parentheses_cnt--;
    else if (parentheses_cnt == 0 && is_op(tokens[i].type)) {
      int precedence = get_op_precedence(tokens[i].type);
      if (precedence > main_op_precedence ||
          (precedence == main_op_precedence &&
           get_op_associativity(tokens[i].type) == 1)) {
        main_op = i;
        main_op_precedence = precedence;
      }
    }
  }
  assert(main_op != -1);
  // Log("main op of [%d, %d] is tokens[%d]: type %d, str %s", p, q, main_op, tokens[main_op].type, tokens[main_op].str);
  return main_op;
}

uint32_t eval(int p, int q, bool *success) {
  if (p > q) {
    *success = false;
    return 0;
  }
  if (p == q) {
    if (tokens[p].type == TK_NUM_DEC) {
      *success = true;
      return (uint32_t)atol(tokens[p].str);
    }
    if (tokens[p].type == TK_NUM_HEX) {
      *success = true;
      return (uint32_t)strtoul(tokens[p].str, NULL, 16);
    }
    if (tokens[p].type == TK_REG) {
      uint32_t reg_val = isa_reg_str2val(tokens[p].str + (strcmp(tokens[p].str, "$0") != 0), success);
      return reg_val;
    }
    success = false;
    return 0;
  }
  if (check_parentheses(p, q) == true)
    return eval(p + 1, q - 1, success);
  int op = get_main_op(p, q);
  if (is_uniary_op(tokens[op].type)) {
    uint32_t val = eval(op + 1, q, success);
    switch (tokens[op].type) {
      case TK_DEREF:
        return vaddr_read(val, 4); // may fail
      case TK_POSITIVE:
        return val;
      case TK_NEGATIVE:
        return -val;
      case '!':
        return !val;
      case '~':
        return ~val;
      default:
        assert(0);
        break;
    }
    success = false;
    return 0;
  } else {
    bool val1_success = false, val2_success = false;
    uint32_t val1 = eval(p, op - 1, &val1_success);
    uint32_t val2 = eval(op + 1, q, &val2_success);
    if (!val1_success || !val2_success) {
      *success = false;
      return 0;
    }
    *success = true;
    switch (tokens[op].type) {
      case '+':
        return val1 + val2;
      case '-':
        return val1 - val2;
      case '*':
        return val1 * val2;
      case '/':
        if (val2 == 0) {
          printf("division by zero\n");
          *success = false;
          return 0;
        }
        return val1 / val2;
      case TK_EQ:
        return val1 == val2;
      case TK_NEQ:
        return val1 != val2;
      case TK_LEQ:
        return val1 <= val2;
      case TK_GEQ:
        return val1 >= val2;
      case '<':
        return val1 < val2;
      case '>':
        return val1 > val2;
      case TK_AND:
        return val1 && val2;
      case TK_OR:
        return val1 || val2;
      case TK_SHL:
        if (val2 >= 32) {
          printf("undefined behavior: shift by %u >= 32\n", val2);
          *success = false;
        }
        return val1 << val2;
      case TK_SAR:
        if (val2 >= 32) {
          printf("undefined behavior: shift by %u >= 32\n", val2);
          *success = false;
        }
        return val1 >> val2;
      case '&':
        return val1 & val2;
      case '|':
        return val1 | val2;
      case '^':
        return val1 ^ val2;
      default:
        assert(0);
        break;
    }
  }
}

uint32_t expr(char *e, bool *success) {
  if (!make_token(e)) {
    *success = false;
    return 0;
  }

  /* TODO: Insert codes to evaluate the expression. */
  for (int i = 0; i < nr_token; i ++) {
    if (i == 0 || is_op(tokens[i - 1].type) || tokens[i - 1].type == '(') {
      if (tokens[i].type == '*')
        tokens[i].type = TK_DEREF;
      else if (tokens[i].type == '&')
        panic("address-of operator '&' is not supported");
      else if (tokens[i].type == '-')
        tokens[i].type = TK_NEGATIVE;
      else if (tokens[i].type == '+')
        tokens[i].type = TK_POSITIVE;
    }
  }

  // for (int i = 0; i < nr_token; i ++) {
  //   Log("tokens[%d]: type %d, str %s", i, tokens[i].type, tokens[i].str);
  // }

  return eval(0, nr_token - 1, success);
}
