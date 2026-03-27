#include "turtle-ast.h"

#include <assert.h>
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

struct ast_node *make_expr_func(enum ast_func func, struct ast_node *arg1, struct ast_node *arg2)
{
  struct ast_node *node = calloc(1, sizeof(struct ast_node));
  node->kind = KIND_EXPR_FUNC;
  node->u.func = func;
  node->children[0] = arg1;
  node->children_count = 1;
  if (arg2) {
    node->children[1] = arg2;
    node->children_count = 2;
  }
  return node;
}

void ast_node_destroy(struct ast_node *self)
{
  if (self == NULL)
    return;

  if (self->kind == KIND_EXPR_NAME || self->kind == KIND_CMD_PROC || self->kind == KIND_CMD_CALL)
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
  self->x = 0;
  self->y = 0;
  self->angle = 0;
  self->up = false;
  self->procedure_count = 0;
}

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

/*
 * eval
 */

double ast_node_value(const struct ast_node *self)
{
  if (self == NULL)
    return 0;

  switch (self->kind)
  {
  case KIND_EXPR_VALUE:
    return self->u.value;
  case KIND_EXPR_UNOP:
    return (self->u.op == '-' ? -ast_node_value(self->children[0]) : ast_node_value(self->children[0]));
  case KIND_EXPR_BINOP: {
    double child1 = ast_node_value(self->children[0]);
    double child2 = ast_node_value(self->children[1]);
    switch (self->u.op)
    {
      case '+':
        return child1 + child2;
      case '-':
        return child1 - child2;
      case '*':
        return child1 * child2;
      case '/':
        return child1 / child2;
      case '^':
        return pow(child1, child2);
      default:
        break;
    }
    break;
  }
  case KIND_EXPR_BLOCK:
    return ast_node_value(self->children[0]);
  case KIND_EXPR_FUNC: {
    double a = ast_node_value(self->children[0]);
    switch (self->u.func) {
      case FUNC_SIN:
        return sin(a * (PI / 180));
      case FUNC_COS:
        return cos(a * (PI / 180));
      case FUNC_TAN:
        return tan(a * (PI / 180));
      case FUNC_SQRT:
        return sqrt(a);
      case FUNC_RANDOM: {
        const double b = ast_node_value(self->children[1]);
        return a + (double)rand() / RAND_MAX * (b - a);
      }
      default:
        return 0;
    }
  }
  default:;
  }

  return 0;
}

void aff_x_y(double dis, struct context *ctx)
{
  ctx->x += sin(ctx->angle * (PI / 180)) * dis;
  ctx->y -= cos(ctx->angle * (PI / 180)) * dis;
  printf("%f %f\n", ctx->x, ctx->y);
}

void ast_node_eval(const struct ast_node *self, struct context *ctx)
{
  if (self == NULL)
    return;

  switch (self->kind)
  {
  case KIND_CMD_SIMPLE:
    switch (self->u.cmd)
    {
    case CMD_UP:
      ctx->up = true;
      break;
    case CMD_DOWN:
      ctx->up = false;
      break;
    case CMD_RIGHT:
      ctx->angle = fmod(ctx->angle + ast_node_value(self->children[0]), 360);
      break;
    case CMD_LEFT:
      ctx->angle = fmod(ctx->angle - ast_node_value(self->children[0]), 360);
      break;
    case CMD_HEADING:
      ctx->angle = fmod(ast_node_value(self->children[0]), 360);
      break;
    case CMD_FORWARD:
      printf(ctx->up ? "MoveTo " : "LineTo ");
      aff_x_y(ast_node_value(self->children[0]), ctx);
      break;
    case CMD_BACKWARD:
      printf(ctx->up ? "MoveTo " : "LineTo ");
      aff_x_y(-ast_node_value(self->children[0]), ctx);
      break;
    case CMD_POSITION:
      printf(ctx->up ? "MoveTo " : "LineTo ");
      ctx->x = ast_node_value(self->children[0]);
      ctx->y = ast_node_value(self->children[1]);
      printf("%f %f\n", ctx->x, ctx->y);
      break;
    case CMD_HOME:
      printf("MoveTo 0 0");
      ctx->x = 0;
      ctx->y = 0;
      ctx->angle = 0;
      ctx->up = false;
      break;
    case CMD_COLOR:
      printf("Color %f %f %f\n",
          ast_node_value(self->children[0]),
          ast_node_value(self->children[1]),
          ast_node_value(self->children[2]));
      break;
    default:
      break;
    }
    break;
  case KIND_CMD_BLOCK:
    ast_node_eval(self->children[0], ctx);
    break;
  case KIND_CMD_REPEAT: {
    const int repeat = (int)ast_node_value(self->children[0]);
    for (int i = 0; i < repeat; i++)
      ast_node_eval(self->children[1], ctx);
    break;
  }
  case KIND_CMD_PROC: {
    if (ctx->procedure_count < MAX_PROCEDURES) {
      ctx->procedures[ctx->procedure_count] = self;
      ctx->procedure_count++;
    } else {
      fprintf(stderr, "Trop de procédures définies, augmentez MAX_PROCEDURES");
    }
    break;
  }
  case KIND_CMD_CALL: {
    bool has_found = false;
    for (size_t i = 0; i < ctx->procedure_count; i++) {
      if (strcmp(ctx->procedures[i]->u.name, self->u.name) == 0) {
        ast_node_eval(ctx->procedures[i]->children[0], ctx);
        has_found = true;
        break;
      }
    }

    if (!has_found) fprintf(stderr, "Procédure non trouvée");
    break;
  }
  default:;
  }

  if (self->next != NULL)
    ast_node_eval(self->next, ctx);
}

void ast_eval(const struct ast *self, struct context *ctx)
{
  if (self == NULL || self->unit == NULL)
    return;
  ast_node_eval(self->unit, ctx);
}

/*
 * print
 */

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
  case KIND_CMD_BLOCK:
    printf("{\n");
    ast_node_print(self->children[0]);
    printf("}\n");
    break;
  case KIND_CMD_REPEAT:
    printf("repeat ");
    ast_node_print(self->children[0]);
    printf(" ");
    ast_node_print(self->children[1]);
    break;
  case KIND_CMD_PROC:
    printf("proc %s ", self->u.name);
    ast_node_print(self->children[0]);
    break;
  case KIND_CMD_CALL:
    printf("call %s\n", self->u.name);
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

typedef struct {
  char key[16];
  int colors[3];
} Color;

const Color COLOR_TABLE[] = {
  { "red",     {1.0, 0.0, 0.0} },
  { "green",   {0.0, 1.0, 0.0} },
  { "blue",    {0.0, 0.0, 1.0} },
  { "yellow",  {1.0, 1.0, 0.0} },
  { "cyan",    {0.0, 1.0, 1.0} },
  { "magenta", {1.0, 0.0, 1.0} },
  { "white",   {1.0, 1.0, 1.0} },
  { "black",   {0.0, 0.0, 0.0} },
};

const Color* find_color(const char *name) {
  int n = sizeof(COLOR_TABLE) / sizeof(COLOR_TABLE[0]);

  for (int i = 0; i < n; i++)
    if (strcmp(COLOR_TABLE[i].key, name) == 0)
      return &COLOR_TABLE[i];

  return NULL;
}

struct ast_node *make_cmd_color_name(char *name)
{
  const Color *c = find_color(name);
  if (!c) {
    fprintf(stderr, "Couleur inconnue : %s\n", name);
    free(name);
    return make_cmd_color(
        make_expr_value(1.0),
        make_expr_value(1.0),
        make_expr_value(1.0));
  }
  struct ast_node *node = make_cmd_color(
      make_expr_value(c->colors[0]),
      make_expr_value(c->colors[1]),
      make_expr_value(c->colors[2]));
  free(name);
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

struct ast_node *make_cmd_block(struct ast_node *cmds)
{
  struct ast_node *node = calloc(1, sizeof(struct ast_node));
  node->kind = KIND_CMD_BLOCK;
  node->children_count = 1;
  node->children[0] = cmds;
  return node;
}

struct ast_node *make_cmd_repeat(struct ast_node *expr, struct ast_node *block)
{
  struct ast_node *node = calloc(1, sizeof(struct ast_node));
  node->kind = KIND_CMD_REPEAT;
  node->children_count = 2;
  node->children[0] = expr;
  node->children[1] = block;
  return node;
}

struct ast_node *make_cmd_proc(char *name, struct ast_node *block)
{
  struct ast_node *node = calloc(1, sizeof(struct ast_node));
  node->kind = KIND_CMD_PROC;
  node->u.name = name;
  node->children_count = 1;
  node->children[0] = block;
  return node;
}

struct ast_node *make_cmd_call(char *name)
{
  struct ast_node *node = calloc(1, sizeof(struct ast_node));
  node->kind = KIND_CMD_CALL;
  node->u.name = name;
  node->children_count = 0;
  return node;
}
