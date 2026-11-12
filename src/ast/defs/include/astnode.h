#pragma once
#include <string>
#include <vector>
#include <fstream>

static int node_counter = 0;

class ASTNode
{
public:
    template<typename... Args>
    explicit ASTNode(std::string lbl, Args... args) : m_label(std::move(lbl))
    {
        m_id = "n" + std::to_string(node_counter++);
        (addChild(args), ...);
    }

    explicit ASTNode(std::string lbl);
    void addChild(ASTNode *child);
    void saveToDGML(const std::string &filename);

    std::string label() const;
    const std::vector<ASTNode *> &children() const;

private:
    std::string m_id;
    std::string m_label;
    std::vector<ASTNode *> m_children;

    void serializeNodes(std::ofstream &out);
    void serializeLinks(std::ofstream &out);
};
