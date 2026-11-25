%{
#include "defs/include/astnode.h"
#include "defs/include/astlabels.h"
#include <iostream>

extern int yylex();
void yyerror(const char *s);
ASTNode* rootNode = nullptr;

#define YYDEBUG 1
extern int yy_flex_debug;
%}


%code requires {
    #include <vector>
    class ASTNode;
}

%union {
    ASTNode* node;
    std::vector<ASTNode*>* node_list;
    std::vector<std::string>* id_list;
    char* string_value;
}

%type <node> expression indexer_expr type_reference variable_declaration dimension_commas statement program
%type <node> block_statement if_statement while_statement repeat_statement
%type <node_list> expression_list
%type <id_list> identifier_list
%type <node> source_item func_def func_signature body argument_definition
%type <node_list> source_item_list argument_list statement_list /*identifier_list_opt*/
%type <node> var_item
%type <node_list> var_item_list var_section_opt

/* right - права ассоциативность (выполняется справа налево) */
%right ASSIGN

/* left - левая ассоциативность (выполняется слева направо) */
%left OR
%left AND

/* nonassoc - неассоциативные */
%nonassoc EQUAL NOT_EQUAL LESS GREATER LESS_EQUAL GREATER_EQUAL

%left TOKEN_PLUS TOKEN_MINUS
%left TOKEN_MULT TOKEN_DIV
%precedence UNARY_OPS

%token <string_value> TOKEN_IDENTIFIER TOKEN_LITERAL_DEC TOKEN_LITERAL_BITS TOKEN_LITERAL_CHAR TOKEN_LITERAL_STR TOKEN_LITERAL_HEX TOKEN_TYPE_BOOL
%token <string_value> TOKEN_TYPE_INT TOKEN_TYPE_STRING
%token TOKEN_METHOD TOKEN_VAR TOKEN_BEGIN TOKEN_END
%token TOKEN_ARRAY TOKEN_OF
%token TOKEN_TYPE_BYTE TOKEN_TYPE_UINT TOKEN_TYPE_LONG TOKEN_TYPE_ULONG TOKEN_TYPE_CHAR
%token TOKEN_COLON TOKEN_SEMICOLON TOKEN_COMMA TOKEN_LPAREN TOKEN_RPAREN TOKEN_LBRACKET TOKEN_RBRACKET TOKEN_LBRACE TOKEN_RBRACE
%token TOKEN_PLUS TOKEN_MINUS TOKEN_MULT TOKEN_DIV

%token TOKEN_IF TOKEN_THEN TOKEN_ELSE TOKEN_WHILE TOKEN_DO TOKEN_REPEAT TOKEN_UNTIL TOKEN_BREAK

%token TOKEN_ASSIGN TOKEN_EQUAL
%token TOKEN_AND TOKEN_OR TOKEN_NOT
%token TOKEN_LESS TOKEN_GREATER
%token TOKEN_RETURN


%debug
%define parse.error verbose
%start program

%%
program:
    source_item_list {
        ASTNode *root = new ASTNode(ASTLabels::ProgramRoot);
        for (ASTNode* item : *$1) {
            root->addChild(item);
        }
        delete $1;
        rootNode = root;
    }
    | /* пустая программа, так как стоит звезда sourceItem* */ {
        rootNode = new ASTNode(ASTLabels::ProgramRoot);
    }
    ;


/* Рекурсивный список элементов программы */
source_item_list:
      source_item {
          std::vector<ASTNode*>* list = new std::vector<ASTNode*>();
          list->push_back($1);
          $$ = list;
      }
    | source_item_list source_item {
          $1->push_back($2);
          $$ = $1;
      }
    ;

/* Элемент программы: сейчас это только funcDef */
source_item:
    func_def { $$ = $1; }
    ;

/* Определение функции: 'method' funcSignature (body | TOKEN_SEMICOLON) */
func_def:
      TOKEN_METHOD func_signature body {
          ASTNode* methodNode = new ASTNode(ASTLabels::MethodDefinition);
          methodNode->addChild($2); // Сигнатура
          methodNode->addChild($3); // Тело метода
          $$ = methodNode;
      }
    | TOKEN_METHOD func_signature TOKEN_SEMICOLON {
          ASTNode* methodNode = new ASTNode(ASTLabels::MethodDeclaration);
          methodNode->addChild($2); // Только сигнатура
          $$ = methodNode;
      }
    ;

/* Сигнатура функции: identifier '(' list<argDef> ')' (TOKEN_COLON typeRef)? */
func_signature:
      TOKEN_IDENTIFIER TOKEN_LPAREN argument_list TOKEN_RPAREN TOKEN_COLON type_reference {
          ASTNode* sigNode = new ASTNode("Signature: " + std::string($1));
          free($1);

          // Создаем узел для параметров и добавляем их туда
          ASTNode* paramsNode = new ASTNode(ASTLabels::Parameters);
          for (ASTNode* arg : *$3) {
              paramsNode->addChild(arg);
          }
          delete $3;

          sigNode->addChild(paramsNode);
          sigNode->addChild($6); // Возвращаемый тип
          $$ = sigNode;
      }
    | TOKEN_IDENTIFIER TOKEN_LPAREN argument_list TOKEN_RPAREN {
          ASTNode* sigNode = new ASTNode("Signature: " + std::string($1) + " (Void)");
          free($1);

          ASTNode* paramsNode = new ASTNode(ASTLabels::Parameters);
          for (ASTNode* arg : *$3) {
              paramsNode->addChild(arg);
          }
          delete $3;

          sigNode->addChild(paramsNode);
          $$ = sigNode;
      }
    ;

/* Определение одного аргумента: identifier (TOKEN_COLON typeRef)? */
argument_definition:
      TOKEN_IDENTIFIER TOKEN_COLON type_reference {
          ASTNode* arg = new ASTNode("Arg: " + std::string($1));
          free($1);
          arg->addChild($3);
          $$ = arg;
      }
    | TOKEN_IDENTIFIER {
          ASTNode* arg = new ASTNode("Arg (Untyped): " + std::string($1));
          free($1);
          $$ = arg;
      }
    ;

/* Список аргументов функции (разделённых запятыми, опциональный список) */
argument_list:
      /* пусто */ {
          $$ = new std::vector<ASTNode*>();
      }
    | argument_definition {
          std::vector<ASTNode*>* list = new std::vector<ASTNode*>();
          list->push_back($1);
          $$ = list;
      }
    | argument_list TOKEN_COMMA argument_definition {
          $1->push_back($3);
          $$ = $1;
      }
    ;
    
/* Тело метода */
body:
      var_section_opt block_statement {
          ASTNode* bodyNode = new ASTNode(ASTLabels::MethodBody);
          for (ASTNode* varDecl : *$1) {
              bodyNode->addChild(varDecl);
          }
          delete $1;
          bodyNode->addChild($2);
          $$ = bodyNode;
      }
    ;

var_section_opt:
      /* пусто */ {
          $$ = new std::vector<ASTNode*>();
      }
    | TOKEN_VAR var_item_list {
          $$ = $2;
      }
    ;

/* Список объявлений внутри одной секции var */
var_item_list:
      /* пусто (допускает пустой var) */ {
          $$ = new std::vector<ASTNode*>();
      }
    | var_item_list var_item {
          $1->push_back($2);
          $$ = $1;
      }
    ;

/* list<identifier> (':' typeRef)? ';' */
var_item:
      identifier_list TOKEN_COLON type_reference TOKEN_SEMICOLON {
          ASTNode *declBlock = new ASTNode("VariableDeclarationBlock");
          declBlock->addChild($3);
          for (const std::string &name : *$1) {
              declBlock->addChild(new ASTNode("VarName: " + name));
          }
          delete $1;
          $$ = declBlock;
      }
    | identifier_list TOKEN_SEMICOLON {
          ASTNode *declBlock = new ASTNode("VariableDeclarationBlock (Untyped)");
          for (const std::string &name : *$1) {
              declBlock->addChild(new ASTNode("VarName: " + name));
          }
          delete $1;
          $$ = declBlock;
      }
    ;
/* Что может быть инструкцией на верхнем уровне */
statement:
    variable_declaration                 { $$ = $1; }
    | expression TOKEN_SEMICOLON         { $$ = $1; }
    | block_statement                    { $$ = $1; }
    | if_statement                       { $$ = $1; }
    | while_statement                    { $$ = $1; }
    | repeat_statement                   { $$ = $1; }
    | TOKEN_BREAK TOKEN_SEMICOLON        { $$ = new ASTNode(ASTLabels::BreakStatement); }
    | TOKEN_RETURN TOKEN_SEMICOLON       { $$ = new ASTNode("Return"); }
    | TOKEN_RETURN expression TOKEN_SEMICOLON {
              ASTNode* retNode = new ASTNode("Return");
              retNode->addChild($2);
              $$ = retNode;
          }
    ;

/* Правило для обращения к массиву, например: A[i, j] */
indexer_expr:
    TOKEN_IDENTIFIER TOKEN_LBRACKET expression_list TOKEN_RBRACKET {
        ASTNode* arrayNode = new ASTNode("ArrayAccess: " + std::string($1));
        for (ASTNode* index : *$3) {
            arrayNode->addChild(index);
        }

        delete $3;
        $$ = arrayNode;
    }
    ;

/* Рекурсивное правило для списка выражений через запятую (i, j, k) */
expression_list:
    /* пусто*/ {
      $$ = new std::vector<ASTNode*>();
    }
    |
    expression {
        std::vector<ASTNode*>* list = new std::vector<ASTNode*>();
        list->push_back($1);
        $$ = list;
    }
    | expression_list TOKEN_COMMA expression {
        $1->push_back($3);
        $$ = $1;
    }
    ;

/* Базовые правила для выражений */
expression:
      TOKEN_LITERAL_DEC                 { $$ = new ASTNode(std::string($1)); free($1); }
    | TOKEN_LITERAL_HEX                 { $$ = new ASTNode(std::string($1)); free($1); }
    | TOKEN_LITERAL_BITS                { $$ = new ASTNode(std::string($1)); free($1); }
    | TOKEN_LITERAL_CHAR                { $$ = new ASTNode(std::string($1)); free($1); }
    | TOKEN_LITERAL_STR                 { $$ = new ASTNode(std::string($1)); free($1); }
    | TOKEN_TYPE_BOOL                   { $$ = new ASTNode(std::string($1)); free($1); }
    | indexer_expr                      { $$ = $1;                            }
    | TOKEN_IDENTIFIER                  { $$ = new ASTNode(std::string($1));  }
    | expression TOKEN_ASSIGN expression{ $$ = new ASTNode(ASTLabels::Assign, $1, $3); }
    | expression TOKEN_PLUS expression  { $$ = new ASTNode("+", $1, $3); }
    | expression TOKEN_MINUS expression { $$ = new ASTNode("-", $1, $3); }
    | expression TOKEN_MULT expression  { $$ = new ASTNode("*", $1, $3); }
    | expression TOKEN_DIV expression   { $$ = new ASTNode("/", $1, $3); }
    | expression TOKEN_EQUAL expression { $$ = new ASTNode("==", $1, $3); }
    | expression TOKEN_LESS expression { $$ = new ASTNode("<", $1, $3); }
    | expression TOKEN_GREATER expression { $$ = new ASTNode(">", $1, $3); }
    | TOKEN_MINUS expression %prec UNARY_OPS {$$ = new ASTNode("-", $2);  }
    | TOKEN_LPAREN expression TOKEN_RPAREN { $$ = $2;                         }
    | TOKEN_NOT expression %prec UNARY_OPS   { $$ = new ASTNode("not", $2); }
    | expression TOKEN_LPAREN expression_list TOKEN_RPAREN {
          ASTNode* callNode = new ASTNode(ASTLabels::FunctionCall);
          callNode->addChild($1); // что вызываем

          ASTNode* argsNode = new ASTNode("Arguments");
          for (ASTNode* arg : *$3) {
              argsNode->addChild(arg);
          }
          delete $3;

          callNode->addChild(argsNode);
          $$ = callNode;
      }
    // Обращение по индексу
    | expression TOKEN_LBRACKET expression_list TOKEN_RBRACKET {
          ASTNode* indexerNode = new ASTNode("ArrayIndexing");
          indexerNode->addChild($1); // Базовое выражение массива

          ASTNode* indicesNode = new ASTNode("Indices");
          for (ASTNode* idx : *$3) {
              indicesNode->addChild(idx);
          }
          delete $3;

          indexerNode->addChild(indicesNode);
          $$ = indexerNode;
      }
    ;



/* Правило для объявления одной строки переменных */
variable_declaration:
    TOKEN_VAR identifier_list TOKEN_COLON type_reference TOKEN_SEMICOLON {
        ASTNode *declBlock = new ASTNode("VariableDeclarationBlock");
        declBlock->addChild($4);

        for (const std::string &name : *$2) {
            declBlock->addChild(new ASTNode("VarName: " + name));
        }

        delete $2;
        $$ = declBlock;
    }
    ;

/* Рекурсивный список идентификаторов (x, y, z) */
identifier_list:
    TOKEN_IDENTIFIER {
        std::vector<std::string> *list = new std::vector<std::string>();
        list->push_back(std::string($1));
        free($1);
        $$ = list;
    }
    | identifier_list TOKEN_COMMA TOKEN_IDENTIFIER {
        $1->push_back(std::string($3));
        free($3);
        $$ = $1;
    }
    ;

/* Описание типов данных (typeRef) */
type_reference:
      TOKEN_TYPE_INT        { $$ = new ASTNode("Type: int"); }
    | TOKEN_TYPE_BOOL       { $$ = new ASTNode("Type: bool"); }
    | TOKEN_TYPE_STRING     { $$ = new ASTNode("Type: string"); }
    | TOKEN_TYPE_BYTE       { $$ = new ASTNode("Type: byte"); }
    | TOKEN_TYPE_UINT       { $$ = new ASTNode("Type: uint"); }
    | TOKEN_TYPE_LONG       { $$ = new ASTNode("Type: long"); }
    | TOKEN_TYPE_ULONG      { $$ = new ASTNode("Type: ulong"); }
    | TOKEN_TYPE_CHAR       { $$ = new ASTNode("Type: char"); }
    | TOKEN_IDENTIFIER      {
          $$ = new ASTNode("Type: custom(" + std::string($1) + ")");
          free($1);
    }
    | TOKEN_ARRAY TOKEN_LBRACKET dimension_commas TOKEN_RBRACKET TOKEN_OF type_reference {
          ASTNode *arrayType = new ASTNode("Type: Array");
          arrayType->addChild($6); // Базовый тип элементов массива
          arrayType->addChild($3); // Узел с информацией о размерности
          $$ = arrayType;
      }
    ;

/* Правило для подсчета размерности массива по количеству запятых внутри [ , , ] */
dimension_commas:
    {
        $$ = new ASTNode("Dimensions: 1");
    }
    | dimension_commas TOKEN_COMMA {
        std::string currentLabel = $1->label();
        int dims = std::stoi(currentLabel.substr(12)) + 1;
        delete $1;
        $$ = new ASTNode("Dimensions: " + std::to_string(dims));
    }
    ;

block_statement:
    TOKEN_BEGIN statement_list TOKEN_END {
        ASTNode* blockNode = new ASTNode(ASTLabels::CompoundBlock);
        for (ASTNode* stmt : *$2) {
            blockNode->addChild(stmt);
        }
        delete $2;
        $$ = blockNode;
    }
    ;

/* Рекурсивный список инструкций (statement*) */
statement_list:
      /* пусто, так как в грамматике стоит звезда * (ноль или более) */ {
          $$ = new std::vector<ASTNode*>();
      }
    | statement_list statement {
          $1->push_back($2);
          $$ = $1;
      }
    ;

if_statement:
      TOKEN_IF expression TOKEN_THEN statement {
          $$ = new ASTNode(ASTLabels::IfStatement, $2, $4);
      }
    | TOKEN_IF expression TOKEN_THEN statement TOKEN_ELSE statement {
          $$ = new ASTNode(ASTLabels::IfStatement, $2, $4, $6);
      }
    ;

while_statement:
    TOKEN_WHILE expression TOKEN_DO statement {
        $$ = new ASTNode(ASTLabels::WhileStatement, $2, $4);
    }
    ;

repeat_statement:
      TOKEN_REPEAT statement TOKEN_WHILE expression TOKEN_SEMICOLON {
          ASTNode* repeatNode = new ASTNode(ASTLabels::RepeatWhileLoop);
          repeatNode->addChild($2);
          repeatNode->addChild($4);
          $$ = repeatNode;
      }
    | TOKEN_REPEAT statement TOKEN_UNTIL expression TOKEN_SEMICOLON {
          ASTNode* repeatNode = new ASTNode(ASTLabels::RepeatUntilLoop);
          repeatNode->addChild($2);
          repeatNode->addChild($4);
          $$ = repeatNode;
      }
    ;

%%

extern int yylineno;
void yyerror(const char *s) {
    std::cerr << "[Ошибка компиляции] Строка " << yylineno << ": " << s << "\n";
}
