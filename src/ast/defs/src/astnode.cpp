#include <utility>
#include "defs/include/astnode.h"

ASTNode::ASTNode(std::string lbl) :
    m_label(std::move(lbl))
{
    m_id = "n" + std::to_string(node_counter++);
}

void ASTNode::addChild(ASTNode *child)
{
    if (child)
        m_children.push_back(child);
}

void ASTNode::serializeNodes(std::ofstream &out)
{
    out << "    <Node Id=\"" << m_id << "\" Label=\"" << m_label << "\" />\n";
    for (const auto child : m_children) {
        child->serializeNodes(out);
    }
}

void ASTNode::serializeLinks(std::ofstream &out)
{
    for (const auto child : m_children) {
        out << "    <Link Source=\"" << m_id << "\" Target=\"" << child->m_id << "\" />\n";
        child->serializeLinks(out);
    }
}

void ASTNode::saveToDGML(const std::string &filename)
{
    std::ofstream out(filename);
    out << "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n";
    out << "<DirectedGraph xmlns=\"http://schemas.microsoft.com/vs/2009/dgml\">\n";

    out << "  <Nodes>\n";
    serializeNodes(out);
    out << "  </Nodes>\n";

    out << "  <Links>\n";
    serializeLinks(out);
    out << "  </Links>\n";

    out << "</DirectedGraph>\n";
}

std::string ASTNode::label() const
{
    return m_label;
}

const std::vector<ASTNode *> &ASTNode::children() const
{
    return m_children;
}
