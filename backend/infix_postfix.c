#include "dsa.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

void infix_init(InfixDS *in) {
  memset(in, 0, sizeof(*in));
  in->current_index = -1;
  in->op_top = -1;
}

void infix_snapshot(const InfixDS *in, StrBuf *out) {
  sb_reset(out);
  sb_append_str(out, "{\"expression\":");
  sb_append_json_str(out, in->expression);
  sb_appendf(out, ",\"currentIndex\":%d,\"tokens\":[", in->current_index);
  for (int i = 0; i < in->token_count; ++i) {
    if (i > 0) sb_append_char(out, ',');
    sb_append_json_str(out, in->tokens[i]);
  }
  sb_append_str(out, "],\"stack\":[");
  for (int i = 0; i <= in->op_top; ++i) {
    if (i > 0) sb_append_char(out, ',');
    sb_append_json_str(out, in->op_stack[i]);
  }
  sb_append_str(out, "],\"postfix\":");
  sb_append_json_str(out, in->postfix);
  sb_append_char(out, '}');
}

static void emit_infix_frame(TraceCtx *tc, const InfixDS *in, const char *status,
                             const char *narration, const int *active, int act_n) {
  StrBuf snap;
  sb_init(&snap);
  infix_snapshot(in, &snap);
  trace_emit(tc, status, narration, snap.data, active, act_n, NULL, 0, NULL);
  sb_free(&snap);
}

static int precedence(char op) {
  switch (op) {
    case '^': return 3;
    case '*':
    case '/': return 2;
    case '+':
    case '-': return 1;
    default: return 0;
  }
}

static bool is_operator(char c) {
  return c == '+' || c == '-' || c == '*' || c == '/' || c == '^';
}

static void append_postfix_char(InfixDS *in, char c) {
  size_t len = strlen(in->postfix);
  if (len + 2 < sizeof(in->postfix)) {
    in->postfix[len] = c;
    in->postfix[len + 1] = '\0';
  }
}

void infix_exec(InfixDS *in, const char *action, const char *payload_json, TraceCtx *tc) {
  char msg[256];

  if (strcmp(action, "snapshot") == 0) {
    emit_infix_frame(tc, in, "done",
                     in->expression[0] == '\0' ? "Enter an infix expression to convert."
                                               : "Current Infix to Postfix state.",
                     NULL, 0);
    return;
  }

  if (strcmp(action, "clear") == 0) {
    infix_init(in);
    emit_infix_frame(tc, in, "done", "Cleared expression, operator stack, and postfix output.",
                     NULL, 0);
    return;
  }

  if (strcmp(action, "convert") == 0) {
    char raw[INFIX_MAX_LEN];
    if (!json_get_string(payload_json, "expression", raw, sizeof(raw))) {
      emit_infix_frame(tc, in, "error", "Enter an infix expression (e.g. (A+B)*C).", NULL, 0);
      return;
    }

    infix_init(in);
    snprintf(in->expression, sizeof(in->expression), "%s", raw);

    /* Tokenize non-whitespace single-char tokens */
    int paren_balance = 0;
    for (int i = 0; raw[i] != '\0'; ++i) {
      char ch = raw[i];
      if (isspace((unsigned char)ch)) continue;
      if (!isalnum((unsigned char)ch) && !is_operator(ch) && ch != '(' && ch != ')') {
        infix_init(in);
        snprintf(msg, sizeof(msg), "Unsupported character '%c'. Use letters, digits, + - * / ^ ( ).", ch);
        emit_infix_frame(tc, in, "error", msg, NULL, 0);
        return;
      }
      if (ch == '(') paren_balance++;
      if (ch == ')') {
        paren_balance--;
        if (paren_balance < 0) {
          infix_init(in);
          emit_infix_frame(tc, in, "error", "Mismatched parentheses: unexpected ')'.", NULL, 0);
          return;
        }
      }
      if (in->token_count < INFIX_MAX_LEN - 1) {
        in->tokens[in->token_count][0] = ch;
        in->tokens[in->token_count][1] = '\0';
        in->token_count++;
      }
    }

    if (in->token_count == 0) {
      infix_init(in);
      emit_infix_frame(tc, in, "error", "Expression is empty.", NULL, 0);
      return;
    }
    if (paren_balance != 0) {
      infix_init(in);
      emit_infix_frame(tc, in, "error", "Mismatched parentheses: missing ')'.", NULL, 0);
      return;
    }

    emit_infix_frame(tc, in, "step", "Tokenized infix expression. Starting left-to-right scan.",
                     NULL, 0);

    for (int i = 0; i < in->token_count; ++i) {
      in->current_index = i;
      char ch = in->tokens[i][0];

      if (isalnum((unsigned char)ch)) {
        append_postfix_char(in, ch);
        snprintf(msg, sizeof(msg), "Token '%c' is an operand -> appended directly to Postfix output.", ch);
        emit_infix_frame(tc, in, "step", msg, &i, 1);
      } else if (ch == '(') {
        in->op_stack[++in->op_top][0] = ch;
        in->op_stack[in->op_top][1] = '\0';
        snprintf(msg, sizeof(msg), "Token '(' -> pushed onto Operator Stack.");
        emit_infix_frame(tc, in, "step", msg, &i, 1);
      } else if (ch == ')') {
        snprintf(msg, sizeof(msg), "Token ')' -> popping operators until matching '(' is reached.");
        emit_infix_frame(tc, in, "step", msg, &i, 1);

        while (in->op_top >= 0 && in->op_stack[in->op_top][0] != '(') {
          char popped = in->op_stack[in->op_top--][0];
          append_postfix_char(in, popped);
          snprintf(msg, sizeof(msg), "Popped '%c' from Operator Stack -> appended to Postfix.", popped);
          emit_infix_frame(tc, in, "step", msg, &i, 1);
        }
        if (in->op_top >= 0 && in->op_stack[in->op_top][0] == '(') {
          in->op_top--;
          emit_infix_frame(tc, in, "step", "Discarded matching '(' from Operator Stack.", &i, 1);
        }
      } else if (is_operator(ch)) {
        while (in->op_top >= 0 && in->op_stack[in->op_top][0] != '(') {
          char top_op = in->op_stack[in->op_top][0];
          int p_top = precedence(top_op);
          int p_cur = precedence(ch);
          bool should_pop = (ch == '^') ? (p_top > p_cur) : (p_top >= p_cur);
          if (!should_pop) break;

          in->op_top--;
          append_postfix_char(in, top_op);
          snprintf(msg, sizeof(msg),
                   "Stack top '%c' (prec %d) >= '%c' (prec %d) -> popped '%c' to Postfix.",
                   top_op, p_top, ch, p_cur, top_op);
          emit_infix_frame(tc, in, "step", msg, &i, 1);
        }
        in->op_stack[++in->op_top][0] = ch;
        in->op_stack[in->op_top][1] = '\0';
        snprintf(msg, sizeof(msg), "Pushed operator '%c' onto Operator Stack.", ch);
        emit_infix_frame(tc, in, "step", msg, &i, 1);
      }
    }

    in->current_index = -1;
    while (in->op_top >= 0) {
      char popped = in->op_stack[in->op_top--][0];
      append_postfix_char(in, popped);
      snprintf(msg, sizeof(msg), "End of expression: popped remaining '%c' to Postfix.", popped);
      emit_infix_frame(tc, in, "step", msg, NULL, 0);
    }

    snprintf(msg, sizeof(msg), "Conversion complete! Postfix expression: %s", in->postfix);
    emit_infix_frame(tc, in, "done", msg, NULL, 0);
    return;
  }

  emit_infix_frame(tc, in, "error", "Unknown Infix-to-Postfix action.", NULL, 0);
}
