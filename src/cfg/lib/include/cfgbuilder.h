#include <stack>
#include <stdexcept>
#include <defs/include/astnode.h>
#include "defs/cfgtypes.h"

class CFGBuilder {
public:
    ControlFlowGraph build(ASTNode *root);
    const std::vector<std::string> &getErrors() const;

private:
    void visit(ASTNode *node);
    void visitIf(ASTNode *node);
    void visitWhile(ASTNode *node);
    void visitRepeat(ASTNode *node);
    void logError(const std::string &message);

    std::shared_ptr<BasicBlock> createBlock();

    ControlFlowGraph m_cfg;
    int m_blockCounter {0};
    std::vector<std::string> m_errors;
    std::shared_ptr<BasicBlock> m_currentBlock;
    std::stack<std::shared_ptr<BasicBlock>> m_loopExitBlocks;
    std::stack<std::shared_ptr<BasicBlock>> m_loopConditionBlocks;
};
