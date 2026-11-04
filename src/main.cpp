#include <iostream>
#include <string>
#include "defs/astnode.h"

extern int yyparse();
extern FILE *yyin;
extern ASTNode *rootNode;

int main(int argc, char *argv[])
{
    if (argc < 3) {
        std::cerr << "Ошибка: Недостаточно аргументов.\n";
        std::cerr << "Использование: " << argv[0] << " <путь_к_входному_файлу> <путь_к_output.dgml>\n";
        return 1;
    }

    std::string inputPath = argv[1];
    std::string outputPath = argv[2];

    extern int yydebug;
    // yydebug = 1;

    FILE *infile = fopen(inputPath.c_str(), "r");
    if (!infile) {
        std::cerr << "Ошибка: Не удалось открыть входной файл " << inputPath << "\n";
        return 1;
    }

    yyin = infile;

    std::cout << "Запуск синтаксического анализа файла: " << inputPath << "...\n";

    int result = yyparse();
    fclose(infile);

    if (result != 0) {
        std::cerr << "Синтаксический анализ завершился с ошибками.\n";
        if (rootNode) {
            delete rootNode;
        }
        return 1;
    }

    if (!rootNode) {
        std::cerr << "Ошибка: Дерево разбора пустое (rootNode == nullptr).\n";
        return 1;
    }

    std::cout << "Построение дерева успешно! Сохранение в " << outputPath << "...\n";
    rootNode->saveToDGML(outputPath);

    delete rootNode;

    std::cout << "Готово.\n";
    return 0;
}
