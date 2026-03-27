%{
#include <stdio.h>

#include "turtle-ast.h"

int yylex();
void yyerror(struct ast *ret, const char *);

%}

%debug
%defines

%define parse.error verbose

%parse-param { struct ast *ret }

%union {
  double value;
  char *name;
  struct ast_node *node;
}

%token <value>    VALUE       "value"
%token <name>     NAME        "name"
%token <name>     COLOR_NAME  "color_name"

%token            PRINT       "print"
%token            UP          "up"
%token            DOWN        "down"
%token            FORWARD     "forward"
%token            BACKWARD    "backward"
%token            POSITION    "position"
%token            RIGHT       "right"
%token            LEFT        "left"
%token            HEADING     "heading"
%token            COLOR       "color"
%token            HOME        "home"
%token            REPEAT      "repeat"
%token            PROC        "proc"
%token            CALL        "call"
%token            RANDOM      "random"
%token            SIN         "sin"
%token            COS         "cos"
%token            SQRT        "sqrt"
%token            TAN         "tan"


%left '+' '-'
%left '*' '/'
%left '^'
%right UMINUS

%type <node> unit cmds cmd expr block

%%

unit:
    cmds              { $$ = $1; ret->unit = $$; }
;

cmds:
    cmd cmds          { $1->next = $2; $$ = $1; }
  | /* empty */       { $$ = NULL; }
;

cmd:
    PRINT expr        { $$ = make_cmd_print($2); }
  | UP                { $$ = make_cmd_up(); }
  | DOWN              { $$ = make_cmd_down(); }
  | FORWARD expr      { $$ = make_cmd_forward($2); }
  | BACKWARD expr     { $$ = make_cmd_backward($2); }
  | POSITION expr ',' expr  { $$ = make_cmd_position($2, $4); }
  | RIGHT expr        { $$ = make_cmd_right($2); }
  | LEFT expr         { $$ = make_cmd_left($2); }
  | HEADING expr      { $$ = make_cmd_heading($2); }
  | COLOR COLOR_NAME  { $$ = make_cmd_color_name($2); }
  | COLOR expr ',' expr ',' expr { $$ = make_cmd_color($2, $4, $6); }
  | HOME              { $$ = make_cmd_home(); }
  | REPEAT expr block  { $$ = make_cmd_repeat($2, $3); }
  | PROC NAME block    { $$ = make_cmd_proc($2, $3); }
  | CALL NAME          { $$ = make_cmd_call($2); }
;

expr:
    VALUE                       { $$ = make_expr_value($1); }
  | NAME                        { $$ = make_expr_name($1); }
  | expr '+' expr               { $$ = make_expr_op_B('+', $1, $3); }
  | expr '-' expr               { $$ = make_expr_op_B('-', $1, $3); }
  | expr '*' expr               { $$ = make_expr_op_B('*', $1, $3); }
  | expr '/' expr               { $$ = make_expr_op_B('/', $1, $3); }
  | '-' expr %prec UMINUS       { $$ = make_expr_op_U('-', $2); }
  | '+' expr %prec UMINUS       { $$ = make_expr_op_U('+', $2); }
  | expr '^' expr               { $$ = make_expr_op_B('^', $1, $3); }
  | '(' expr ')'                { $$ = make_expr_block($2); }
  | RANDOM '(' expr ',' expr ')'   { $$ = make_expr_func(FUNC_RANDOM, $3, $5); }
  | SIN '(' expr ')'               { $$ = make_expr_func(FUNC_SIN, $3, NULL); }
  | COS '(' expr ')'               { $$ = make_expr_func(FUNC_COS, $3, NULL); }
  | SQRT '(' expr ')'              { $$ = make_expr_func(FUNC_SQRT, $3, NULL); }
  | TAN '(' expr ')'               { $$ = make_expr_func(FUNC_TAN, $3, NULL); }
;

block:
    '{' cmds '}'    { $$ = make_cmd_block($2); }
;

%%

void yyerror(struct ast *ret, const char *msg) {
  (void) ret;
  fprintf(stderr, "%s\n", msg);
}
