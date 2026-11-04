#pragma once
#include <string>
#include <vector>
#include <fstream>

class ASTNode
{
public:
    template<typename... Args>
    explicit ASTNode(std::string lbl, Args... args) : m_label(std::move(lbl))
    {
        (addChild(args), ...);
    }

    explicit ASTNode(std::string lbl);
    void addChild(ASTNode *child);
    void saveToDGML(const std::string &filename);

    std::string label() const;

private:
    std::string m_id;
    std::string m_label;
    std::vector<ASTNode *> m_children;

    void serializeNodes(std::ofstream &out);
    void serializeLinks(std::ofstream &out);
};
