#include "turtle-ast.h"

#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define PI 3.141592653589793

struct ast_node *make_expr_value(double value)
{
  struct ast_node *node = calloc(1, sizeof(struct ast_node));
  node->kind = KIND_EXPR_VALUE;
  node->u.value = value;
  return node;
}

struct ast_node *make_expr_op_B(char operation, struct ast_node *expr1, struct ast_node *expr2)
{
  struct ast_node *node = calloc(1, sizeof(struct ast_node));
  node->kind = KIND_EXPR_BINOP;
  node->u.op = operation;
  node->children_count = 2;
  node->children[0] = expr1;
  node->children[1] = expr2;
  return node;
}

struct ast_node *make_expr_op_U(char operation, struct ast_node *expr)
{
  struct ast_node *node = calloc(1, sizeof(struct ast_node));
  node->kind = KIND_EXPR_UNOP;
  node->u.op = operation;
  node->children_count = 1;
  node->children[0] = expr;
  return node;
}

struct ast_node *make_expr_block(struct ast_node *expr)
{
  struct ast_node *node = calloc(1, sizeof(struct ast_node));
  node->kind = KIND_EXPR_BLOCK;
  node->children_count = 1;
  node->children[0] = expr;
  return node;
}

struct ast_node *make_expr_name(char *value)
{
  struct ast_node *node = calloc(1, sizeof(struct ast_node));
  node->kind = KIND_EXPR_NAME;
  node->u.name = value;
  return node;
}

void ast_node_destroy(struct ast_node *self)
{
  if (self == NULL)
    return;

  if (self->kind == KIND_EXPR_NAME)
    free(self->u.name);

  for (int i = 0; i < self->children_count; i++)
    ast_node_destroy(self->children[i]);

  ast_node_destroy(self->next);
  free(self);
}

void ast_destroy(struct ast *self)
{
  ast_node_destroy(self->unit);
}

/*
 * context
 */

void context_create(struct context *self)
{
}

/*
 * eval
 */

void ast_eval(const struct ast *self, struct context *ctx)
{
}

/*
 * print
 */

const char *CMD_NAMES[] = {
    [CMD_UP] = "up",
    [CMD_DOWN] = "down",
    [CMD_RIGHT] = "right",
    [CMD_LEFT] = "left",
    [CMD_HEADING] = "heading",
    [CMD_FORWARD] = "forward",
    [CMD_BACKWARD] = "backward",
    [CMD_POSITION] = "position",
    [CMD_HOME] = "home",
    [CMD_COLOR] = "color",
    [CMD_PRINT] = "print"};

void ast_node_print(const struct ast_node *self)
{
  if (self == NULL)
    return;

  switch (self->kind)
  {
  case KIND_EXPR_VALUE:
    printf("%g", self->u.value);
    break;
  case KIND_EXPR_NAME:
    printf("%s", self->u.name);
    break;
  case KIND_EXPR_UNOP:
    printf("%c ", self->u.op);
    ast_node_print(self->children[0]);
    break;
  case KIND_EXPR_BINOP:
    ast_node_print(self->children[0]);
    printf(" %c ", self->u.op);
    ast_node_print(self->children[1]);
    break;
  case KIND_EXPR_BLOCK:
    printf("( ");
    ast_node_print(self->children[0]);
    printf(" )");
    break;
  case KIND_CMD_SIMPLE:
    printf("%s", CMD_NAMES[self->u.cmd]);

    if (self->children_count > 0)
    {
      printf(" ");
      for (size_t i = 0; i < self->children_count; i++)
      {
        if (i > 0)
          printf(", ");
        ast_node_print(self->children[i]);
      }
    }
    printf("\n");
    break;
  default:;
  }

  if (self->next != NULL)
    ast_node_print(self->next);
}

void ast_print(const struct ast *self)
{
  if (self == NULL || self->unit == NULL)
    return;
  ast_node_print(self->unit);
}

struct ast_node *make_cmd_print(struct ast_node *expr)
{
  struct ast_node *node = calloc(1, sizeof(struct ast_node));
  node->kind = KIND_CMD_SIMPLE;
  node->u.cmd = CMD_PRINT;
  node->children_count = 1;
  node->children[0] = expr;
  return node;
}

struct ast_node *make_cmd_up()
{
  struct ast_node *node = calloc(1, sizeof(struct ast_node));
  node->kind = KIND_CMD_SIMPLE;
  node->u.cmd = CMD_UP;
  node->children_count = 0;
  return node;
}

struct ast_node *make_cmd_down()
{
  struct ast_node *node = calloc(1, sizeof(struct ast_node));
  node->kind = KIND_CMD_SIMPLE;
  node->u.cmd = CMD_DOWN;
  node->children_count = 0;
  return node;
}

struct ast_node *make_cmd_forward(struct ast_node *expr)
{
  struct ast_node *node = calloc(1, sizeof(struct ast_node));
  node->kind = KIND_CMD_SIMPLE;
  node->u.cmd = CMD_FORWARD;
  node->children_count = 1;
  node->children[0] = expr;
  return node;
}

struct ast_node *make_cmd_backward(struct ast_node *expr)
{
  struct ast_node *node = calloc(1, sizeof(struct ast_node));
  node->kind = KIND_CMD_SIMPLE;
  node->u.cmd = CMD_BACKWARD;
  node->children_count = 1;
  node->children[0] = expr;
  return node;
}

struct ast_node *make_cmd_position(struct ast_node *x, struct ast_node *y)
{
  struct ast_node *node = calloc(1, sizeof(struct ast_node));
  node->kind = KIND_CMD_SIMPLE;
  node->u.cmd = CMD_POSITION;
  node->children_count = 2;
  node->children[0] = x;
  node->children[1] = y;
  return node;
}

struct ast_node *make_cmd_right(struct ast_node *expr)
{
  struct ast_node *node = calloc(1, sizeof(struct ast_node));
  node->kind = KIND_CMD_SIMPLE;
  node->u.cmd = CMD_RIGHT;
  node->children_count = 1;
  node->children[0] = expr;
  return node;
}

struct ast_node *make_cmd_left(struct ast_node *expr)
{
  struct ast_node *node = calloc(1, sizeof(struct ast_node));
  node->kind = KIND_CMD_SIMPLE;
  node->u.cmd = CMD_LEFT;
  node->children_count = 1;
  node->children[0] = expr;
  return node;
}

struct ast_node *make_cmd_heading(struct ast_node *expr)
{
  struct ast_node *node = calloc(1, sizeof(struct ast_node));
  node->kind = KIND_CMD_SIMPLE;
  node->u.cmd = CMD_HEADING;
  node->children_count = 1;
  node->children[0] = expr;
  return node;
}

struct ast_node *make_cmd_color_name(struct ast_node *name)
{
  struct ast_node *node = calloc(1, sizeof(struct ast_node));
  node->kind = KIND_CMD_SIMPLE;
  node->u.cmd = CMD_COLOR;
  node->children_count = 1;
  node->children[0] = name;
  return node;
}

struct ast_node *make_cmd_color(struct ast_node *r, struct ast_node *g, struct ast_node *b)
{
  struct ast_node *node = calloc(1, sizeof(struct ast_node));
  node->kind = KIND_CMD_SIMPLE;
  node->u.cmd = CMD_COLOR;
  node->children_count = 3;
  node->children[0] = r;
  node->children[1] = g;
  node->children[2] = b;
  return node;
}

struct ast_node *make_cmd_home()
{
  struct ast_node *node = calloc(1, sizeof(struct ast_node));
  node->kind = KIND_CMD_SIMPLE;
  node->u.cmd = CMD_HOME;
  node->children_count = 0;
  return node;
}
