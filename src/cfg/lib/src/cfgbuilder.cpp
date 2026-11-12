#include <defs/include/astlabels.h>
#include "lib/include/cfgbuilder.h"

std::shared_ptr<BasicBlock> CFGBuilder::createBlock()
{
    auto block = std::make_shared<BasicBlock>();
    block->id = "L" + std::to_string(m_blockCounter++);

    m_cfg.allBlocks.push_back(block);
    return block;
}

const std::vector<std::string> &CFGBuilder::getErrors() const
{
    return m_errors;
}

ControlFlowGraph CFGBuilder::build(ASTNode *root)
{
    m_cfg.functionName = root->label();

    m_cfg.entryBlock = createBlock();
    m_cfg.exitBlock = createBlock();
    m_currentBlock = m_cfg.entryBlock;

    visit(root);

    if (m_currentBlock)
        m_currentBlock->addSuccessor(m_cfg.exitBlock);

    return m_cfg;
}

void CFGBuilder::logError(const std::string &message)
{
    m_errors.push_back(message);
}

void CFGBuilder::visit(ASTNode *node)
{
    if (!node)
        return;

    if (!m_currentBlock && node->label() != "compoundStatement") {
        logError("Обнаружен недостижимый код для узла: " + node->label());
        m_currentBlock = createBlock();
    }

    std::string type = node->label();
    if (type == ASTLabels::ProgramRoot ||
        type == ASTLabels::MethodBody ||
        type == ASTLabels::CompoundBlock) {
        for (ASTNode *child: node->children())
            visit(child);
    } else if (type == ASTLabels::IfStatement) {
        visitIf(node);
    } else if (type == ASTLabels::WhileStatement) {
        visitWhile(node);
    }
    else if (type == ASTLabels::RepeatUntilLoop || type == ASTLabels::RepeatWhileLoop) {
        visitRepeat(node);
    } else if (type == ASTLabels::BreakStatement) {
        if (m_loopExitBlocks.empty()) {
            logError("Оператор 'break' вызван вне цикла.");
            return;
        }
        if (m_currentBlock) {
            m_currentBlock->instructions.push_back(node);
            m_currentBlock->addSuccessor(m_loopExitBlocks.top());
        }

        m_currentBlock = nullptr; // Дальнейший код в этом блоке недостижим
    } else {
        m_currentBlock->instructions.push_back(node);
    }
}

void CFGBuilder::visitIf(ASTNode *node)
{
    // children[0] = условие,
    // children[1] = then-ветка,
    // children[2] = else-ветка
    auto &children = node->children();

    ASTNode *thenAST = children[1];
    ASTNode *elseAST = children.size() > 2 ? children[2] : nullptr;

    m_currentBlock->instructions.push_back(node);
    auto conditionBlock = m_currentBlock;

    auto thenBlock = createBlock();
    auto elseBlock = elseAST ? createBlock() : nullptr;
    auto joinBlock = createBlock();

    conditionBlock->addSuccessor(thenBlock);

    auto falseTarget = elseBlock ? elseBlock : joinBlock;
    conditionBlock->addSuccessor(falseTarget);

    if (thenAST) {
        m_currentBlock = thenBlock;

        if (thenAST->label() == "CompoundBlock" || thenAST->label() == "compoundStatement") {
            for (ASTNode* child : thenAST->children()) {
                visit(child);
            }
        } else {
            visit(thenAST);
        }

        if (m_currentBlock)
            m_currentBlock->addSuccessor(joinBlock);
    }

    if (elseBlock && elseAST) {
        m_currentBlock = elseBlock;

        if (elseAST->label() == "CompoundBlock" || elseAST->label() == "compoundStatement") {
            for (ASTNode* child : elseAST->children()) {
                visit(child);
            }
        } else {
            visit(elseAST);
        }

        if (m_currentBlock)
            m_currentBlock->addSuccessor(joinBlock);
    }

    m_currentBlock = joinBlock;
}

void CFGBuilder::visitWhile(ASTNode *node)
{
    // children[0] = condition (expr)
    // children[1] = body (statement)
    auto &children = node->children();
    ASTNode *bodyAST = children[1];

    auto conditionBlock = createBlock();
    auto bodyBlock = createBlock();
    auto exitBlock = createBlock();

    m_currentBlock->addSuccessor(conditionBlock);
    conditionBlock->instructions.push_back(node);

    conditionBlock->addSuccessor(bodyBlock);
    conditionBlock->addSuccessor(exitBlock);

    // контекст для break/continue
    m_loopConditionBlocks.push(conditionBlock);
    m_loopExitBlocks.push(exitBlock);

    m_currentBlock = bodyBlock;
    visit(bodyAST);
    if (m_currentBlock)
        m_currentBlock->addSuccessor(conditionBlock);

    m_loopConditionBlocks.pop();
    m_loopExitBlocks.pop();
    m_currentBlock = exitBlock;
}

void CFGBuilder::visitRepeat(ASTNode *node)
{
    // children[0] = body (statement),
    // children[1] = condition (expr)
    auto &children = node->children();
    ASTNode *bodyAST = children[0];

    auto bodyBlock = createBlock();
    auto conditionBlock = createBlock();
    auto exitBlock = createBlock();

    m_currentBlock->addSuccessor(bodyBlock);

    m_loopConditionBlocks.push(conditionBlock);
    m_loopExitBlocks.push(exitBlock);

    m_currentBlock = bodyBlock;
    visit(bodyAST);
    if (m_currentBlock)
        m_currentBlock->addSuccessor(conditionBlock);

    conditionBlock->instructions.push_back(node);

    std::string modifier = node->label();
    if (modifier == ASTLabels::RepeatWhileLoop) {
        conditionBlock->addSuccessor(bodyBlock);
        conditionBlock->addSuccessor(exitBlock);
    } else {
        conditionBlock->addSuccessor(exitBlock);
        conditionBlock->addSuccessor(bodyBlock);
    }

    m_loopConditionBlocks.pop();
    m_loopExitBlocks.pop();
    m_currentBlock = exitBlock;
}