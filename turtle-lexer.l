%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "turtle-ast.h"
#include "turtle-parser.h"
%}

%option warn 8bit nodefault noyywrap

DIGIT    [0-9]
EXPONENT [eE][+-]?{DIGIT}+
INTEGER  0|[1-9]{DIGIT}*
FLOAT    ({INTEGER}[.]{DIGIT}*|[.]{DIGIT}+){EXPONENT}?|{INTEGER}{EXPONENT}

%%

{INTEGER}|{FLOAT}                { yylval.value = strtod(yytext, NULL); return VALUE; }

"+"                     { return '+'; }
"-"                     { return '-'; }
"*"                     { return '*'; }
"/"                     { return '/'; }
"("                     { return '('; }
")"                     { return ')'; }
"^"                     { return '^'; }

","                     { return ','; }
"print"                 { return PRINT; }
"up"                    { return UP; }
"down"                  { return DOWN; }
"forward"|"fw"          { return FORWARD; }
"backward"|"bw"         { return BACKWARD; }
"position"|"pos"        { return POSITION; }
"right"|"rt"            { return RIGHT; }
"left"|"lt"             { return LEFT; }
"heading"|"hd"          { return HEADING; }
"color"                 { return COLOR; }
"home"                  { return HOME; }
"repeat"                { return REPEAT; }
"{"                     { return '{'; }
"}"                     { return '}'; }
"proc"                  { return PROC; }
"call"                  { return CALL; }

"random"                { return RANDOM; }
"sin"                   { return SIN; }
"cos"                   { return COS; }
"sqrt"                  { return SQRT; }
"tan"                   { return TAN; }

"red"|"green"|"blue"|"cyan"|"magenta"|"yellow"|"black"|"gray"|"white" { yylval.name = strdup(yytext); return COLOR_NAME; }

[A-Za-z][A-Za-z0-9]*    { yylval.name = strdup(yytext); return NAME; }

[\n\t ]*                /* whitespace */
.                       { fprintf(stderr, "Unknown token: '%s'\n", yytext); exit(EXIT_FAILURE); }

%%