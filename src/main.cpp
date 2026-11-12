#include <iostream>
#include <string>
#include "defs/astnode.h"
#include "controlflowgraph/defs/cfgbuilder.h"
#include "controlflowgraph/defs/cfgutils.h"
#include "defs/astlabels.h"

extern int yyparse();

extern FILE *yyin;
extern ASTNode *rootNode;

int main(int argc, char *argv[]) {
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

    auto baseFileName = std::filesystem::path(inputPath).stem().string();
    auto path = std::filesystem::path(inputPath).parent_path();

    std::cout << "Генерация графов потока управления (CFG) для функций...\n";

    int processedMethods = 0;

    for (ASTNode *item: rootNode->children()) {
        if (item && item->label() == ASTLabels::MethodDefinition) {

            std::string methodName = "unknown_func";
            ASTNode *bodyNode = nullptr;

            for (ASTNode *child: item->children()) {
                if (!child)
                    continue;

                if (child->label().rfind("Signature: ", 0) == 0) {
                    methodName = child->label().substr(11); // "Signature: "

                    size_t voidPos = methodName.find(" (Void)");
                    if (voidPos != std::string::npos)
                        methodName = methodName.substr(0, voidPos);

                }

                if (child->label() == ASTLabels::MethodBody)
                    bodyNode = child;
            }

            if (bodyNode) {
                CFGBuilder builder;
                ControlFlowGraph cfg = builder.build(bodyNode);

                if (!builder.getErrors().empty()) {
                    std::cerr << "[Логические ошибки] В функции '" << methodName << "':\n";
                    for (const auto &err: builder.getErrors()) {
                        std::cerr << "  - " << err << "\n";
                    }
                }

                std::string cfgOutputFilename = path / (baseFileName + "." + methodName + ".dgml");
                saveGraphToDGML(cfg, cfgOutputFilename);
                std::cout << "  - Создан CFG файл: " << cfgOutputFilename << "\n";
                processedMethods++;
            }
        }
    }

    if (processedMethods == 0)
        std::cout << "Предупреждение: В файле не найдено узлов '" << ASTLabels::MethodDefinition << "'.\n";


    delete rootNode;
    std::cout << "Работа успешно завершена.\n";
    return 0;
}
