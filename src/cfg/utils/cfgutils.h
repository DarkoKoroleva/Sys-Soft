#include <string>
#include <vector>
#include "defs/include/astlabels.h"

std::string escapeXML(const std::string &data) {
    std::string buffer;
    buffer.reserve(data.size());
    for (size_t pos = 0; pos != data.size(); ++pos) {
        switch (data[pos]) {
            case '&':
                buffer.append("&amp;");
                break;
            case '\"':
                buffer.append("&quot;");
                break;
            case '\'':
                buffer.append("&apos;");
                break;
            case '<':
                buffer.append("&lt;");
                break;
            case '>':
                buffer.append("&gt;");
                break;
            default:
                buffer.append(&data[pos], 1);
                break;
        }
    }
    return buffer;
}

std::string getExpressionText(ASTNode *node) {
    if (!node)
        return "";

    std::string lbl = node->label();
    auto &children = node->children();

    if ((lbl == ":=" || lbl == "+" || lbl == "-" || lbl == "*" || lbl == "/" || lbl == "==" || lbl == "and" ||
         lbl == "or" || lbl == "<" || lbl == ">") && children.size() == 2) {
        return getExpressionText(children[0]) + " " + lbl + " " + getExpressionText(children[1]);
    }

    if ((lbl == "-" || lbl == "not") && children.size() == 1) {
        return lbl + " (" + getExpressionText(children[0]) + ")";
    }

    if (lbl == ASTLabels::FunctionCall && children.size() >= 1) {
        std::string res = getExpressionText(children[0]);
        if (children.size() > 1 && children[1]->label() == "Arguments") {
            auto &args = children[1]->children();
            if (!args.empty()) {
                res += "\n арг: ";
                for (size_t i = 0; i < args.size(); ++i) {
                    res += getExpressionText(args[i]);
                    if (i < args.size() - 1)
                        res += ", ";
                }
            }
        }
        return res;
    }


    if ((lbl.rfind("ArrayAccess: ", 0) == 0) || lbl == "ArrayIndexing") {
        std::string name = (lbl == "ArrayIndexing") ? getExpressionText(children[0]) : lbl.substr(13);
        std::string res = name + "[";

        ASTNode *indicesNode = nullptr;
        if (lbl == "ArrayIndexing" && children.size() > 1 && children[1]->label() == "Indices") {
            indicesNode = children[1];
        } else if (!children.empty()) {
            for (size_t i = 0; i < children.size(); ++i) {
                res += getExpressionText(children[i]);
                if (i < children.size() - 1) res += ", ";
            }
            res += "]";
            return res;
        }

        if (indicesNode) {
            auto &idxs = indicesNode->children();
            for (size_t i = 0; i < idxs.size(); ++i) {
                res += getExpressionText(idxs[i]);
                if (i < idxs.size() - 1) res += ", ";
            }
        }
        res += "]";
        return res;
    }

    if (lbl == ASTLabels::IfStatement) {
        return "if " + (children.empty() ? "" : getExpressionText(children[0]));
    }
    else if (lbl == ASTLabels::WhileStatement) {
        return "while " + (children.empty() ? "" : getExpressionText(children[0]));
    }
    else if (lbl == ASTLabels::RepeatWhileLoop) {
        return "repeat ... while " + (children.size() > 1 ? getExpressionText(children[1]) : "");
    }
    else if (lbl == ASTLabels::RepeatUntilLoop) {
        return "repeat ... until " + (children.size() > 1 ? getExpressionText(children[1]) : "");
    }
    else if (lbl == ASTLabels::BreakStatement) {
        return "break";
    }

    return lbl;
}


void saveGraphToDGML(const ControlFlowGraph &cfg, const std::string &filename) {
    std::ofstream out(filename);
    if (!out.is_open()) return;

    out << "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n";
    out << "<DirectedGraph xmlns=\"http://schemas.microsoft.com/vs/2009/dgml\">\n";

    out << "  <Nodes>\n";
    for (const auto &block: cfg.allBlocks) {
        if (!block)
            continue;
        if (block->instructions.empty()) {
            std::string label = block->id;
            if (block == cfg.entryBlock)
                label += " [ENTRY]";
            else if (block == cfg.exitBlock)
                label += " [EXIT]";
            out << "    <Node Id=\"" << block->id << "\" Label=\"" << label << "\"" << " />\n";
        } else {
            for (size_t i = 0; i < block->instructions.size(); ++i) {
                std::string instText = getExpressionText(block->instructions[i]);
                std::string label = block->id + ": " + (instText);

                out << "    <Node Id=\"" << block->id << "_inst_" << i
                    << "\" Label=\"" << escapeXML(label) << "\"" << " />\n";
            }
        }
    }
    out << "  </Nodes>\n";

    out << "  <Links>\n";
    for (const auto &block : cfg.allBlocks) {
        if (!block) continue;
        if (block->instructions.empty()) {
            for (const auto &edge : {block->trueBranch, block->falseBranch }) {
                if (!edge)
                    continue;

                std::string targetId = edge->instructions.empty() ? edge->id : edge->id + "_inst_0";
                out << "    <Link Source=\"" << block->id << "\" Target=\"" << targetId << "\" />\n";
            }
        } else {
            for (size_t i = 0; i < block->instructions.size(); ++i) {
                std::string instId = block->id + "_inst_" + std::to_string(i);
                if (i < block->instructions.size() - 1) {
                    out << "    <Link Source=\"" << instId << "\" Target=\"" << block->id << "_inst_" << (i + 1)
                        << "\" />\n";
                } else {
                    for (const auto &edge : {block->trueBranch, block->falseBranch }) {
                        if (!edge)
                            continue;

                        std::string targetId = edge->instructions.empty() ? edge->id : edge->id + "_inst_0";
                        out << "    <Link Source=\"" << instId << "\" Target=\"" << targetId << "\"" << " />\n";
                    }
                }
            }
        }
    }
    out << "  </Links>\n";

    out << "</DirectedGraph>\n";
    out.close();
}
