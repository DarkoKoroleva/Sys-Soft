%{
#include <parser.h>
#include <iostream>
%}

%option yylineno
%%

[ \t\r\n]+              {}
"//"[^\n]*              {}

 /* КЛЮЧЕВЫЕ СЛОВА */

"method"                { return TOKEN_METHOD; }
"var"                   { return TOKEN_VAR; }
"begin"                 { return TOKEN_BEGIN; }
"end"                   { return TOKEN_END; }

"if"                    { return TOKEN_IF; }
"then"                  { return TOKEN_THEN; }
"else"                  { return TOKEN_ELSE; }
"while"                 { return TOKEN_WHILE; }
"do"                    { return TOKEN_DO; }
"repeat"                { return TOKEN_REPEAT; }
"until"                 { return TOKEN_UNTIL; }
"break"                 { return TOKEN_BREAK; }
"return"                { return TOKEN_RETURN; }

"array"                 { return TOKEN_ARRAY; }
"of"                    { return TOKEN_OF; }

"bool"                  { return TOKEN_TYPE_BOOL; }
"byte"                  { return TOKEN_TYPE_BYTE; }
"int"                   { return TOKEN_TYPE_INT; }
"uint"                  { return TOKEN_TYPE_UINT; }
"long"                  { return TOKEN_TYPE_LONG; }
"ulong"                 { return TOKEN_TYPE_ULONG; }
"char"                  { return TOKEN_TYPE_CHAR; }
"string"                { return TOKEN_TYPE_STRING; }

 /* ОПЕРАТОРЫ И ЗНАКИ ПРЕПИНАНИЯ */
":="                    { return TOKEN_ASSIGN; }
":"                     { return TOKEN_COLON; }
";"                     { return TOKEN_SEMICOLON; }
","                     { return TOKEN_COMMA; }
"("                     { return TOKEN_LPAREN; }
")"                     { return TOKEN_RPAREN; }
"["                     { return TOKEN_LBRACKET; }
"]"                     { return TOKEN_RBRACKET; }
"{"                     { return TOKEN_LBRACE; }
"}"                     { return TOKEN_RBRACE; }

"+"                     { return TOKEN_PLUS; }
"-"                     { return TOKEN_MINUS; }
"*"                     { return TOKEN_MULT; }
"/"                     { return TOKEN_DIV; }
"=="                    { return TOKEN_EQUAL; }
"not"                   { return TOKEN_NOT; }
"<"                     { return TOKEN_LESS; }
">"                     { return TOKEN_GREATER; }

 /* ЛИТЕРАЛЫ И КОНСТАНТЫ */

"true"|"false" {
    yylval.string_value = strdup(yytext);
    return TOKEN_TYPE_BOOL;
}

 /* Десятичный литерал: dec: "[0-9]+" */
[0-9]+ {
    yylval.string_value = strdup(yytext);
    return TOKEN_LITERAL_DEC;
}

 /* Шестнадцатеричный: hex: "0[xX][0-9A-Fa-f]+" */
0[xX][0-9A-Fa-f]+ {
    yylval.string_value = strdup(yytext);
    return TOKEN_LITERAL_HEX;
}

 /* Битовый: bits: "0[bB][01]+" */
0[bB][01]+ {
    yylval.string_value = strdup(yytext);
    return TOKEN_LITERAL_BITS;
}

 /* Одиночный символ в одинарных кавычках: char: "'[^']'" */
'[^']' {
    yylval.string_value = strdup(yytext);
    return TOKEN_LITERAL_CHAR;
}

 /* Строка в двойных кавычках: "\"([^\"\\\\]|(?:\\\\.))*\"" */
\"([^\"\\\n]|\\.)*\" {
    yylval.string_value = strdup(yytext);
    return TOKEN_LITERAL_STR;
}

 /* 5. ИДЕНТИФИКАТОРЫ */
 /* identifier: "[a-zA-Z_][a-zA-Z_0-9]*" */
[a-zA-Z_][a-zA-Z0-9_]*  {
    yylval.string_value = strdup(yytext);
    return TOKEN_IDENTIFIER;
}

. {
    std::cerr << "[Лексическая ошибка] Строка " << yylineno << ": Неизвестный символ '" << yytext << "'\n";
    return 0;
}

%%

int yywrap() {
    return 1;
}
