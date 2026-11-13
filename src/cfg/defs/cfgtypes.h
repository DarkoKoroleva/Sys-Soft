#pragma once

#include <vector>
#include <string>
#include <iostream>

struct BasicBlock {
    std::string id;
    std::vector<ASTNode *> instructions;

    BasicBlock *trueBranch {nullptr};
    BasicBlock *falseBranch {nullptr};

    void addSuccessor(const std::shared_ptr<BasicBlock> &target) {
        if (!target)
            return;

        std::cout << "[DEBUG CFG] Связываем " << this->id << " -> " << target->id << "\n";

        if (!trueBranch) {
            trueBranch = target.get();
            return;
        }

        falseBranch = target.get();
    }
};

struct ControlFlowGraph {
    std::string functionName;
    std::shared_ptr<BasicBlock> entryBlock;
    std::shared_ptr<BasicBlock> exitBlock;
    std::vector<std::shared_ptr<BasicBlock>> allBlocks;
};

