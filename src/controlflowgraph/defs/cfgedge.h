#pragma once

#include <vector>
#include <string>
#include <iostream>
#include "defs/astnode.h"

struct BasicBlock;

struct CFGEdge {
    std::weak_ptr<BasicBlock> target;

    explicit CFGEdge(std::shared_ptr<BasicBlock> t) {
        target = t;
    }
};

struct BasicBlock {
    std::string id;
    std::vector<ASTNode *> instructions;

    CFGEdge *trueBranch;
    CFGEdge *falseBranch;

    void addSuccessor(const std::shared_ptr<BasicBlock> &target) {
        if (!target)
            return;

        std::cout << "[DEBUG CFG] Связываем " << this->id << " -> " << target->id << "\n";

        if (!trueBranch) {
            trueBranch = new CFGEdge(target);
            return;
        }

        falseBranch = new CFGEdge(target);
    }
};

struct ControlFlowGraph {
    std::string functionName;
    std::shared_ptr<BasicBlock> entryBlock;
    std::shared_ptr<BasicBlock> exitBlock;
    std::vector<std::shared_ptr<BasicBlock>> allBlocks;
};

