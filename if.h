#ifndef IF_H
#define IF_H

#include <string>
#include <vector>
#include <iostream>

using namespace std;

// These are defined in base.cpp
extern int parse_expression(const string &expr);
extern vector<string> split(const string &line);
extern void execute_line(string line);

// ---------------- OPERATOR CHECK ----------------
inline bool is_if_operator(const string &s) {
    return s == "==" || s == "!=" || s == ">" || s == "<" ||
           s == ">=" || s == "<=";
}

// ---------------- CONDITION EVALUATION ----------------
inline bool evaluate_condition(const string &condition) {
    vector<string> tokens = split(condition);

    int opIndex = -1;
    for (int i = 0; i < tokens.size(); i++) {
        if (is_if_operator(tokens[i])) {
            opIndex = i;
            break;
        }
    }

    if (opIndex == -1) {
        cerr << "Error: invalid if condition\n";
        exit(1);
    }

    string leftExpr, rightExpr;
    for (int i = 0; i < opIndex; i++)
        leftExpr += tokens[i] + " ";
    for (int i = opIndex + 1; i < tokens.size(); i++)
        rightExpr += tokens[i] + " ";

    int leftVal = parse_expression(leftExpr);
    int rightVal = parse_expression(rightExpr);
    string op = tokens[opIndex];

    if (op == "==") return leftVal == rightVal;
    if (op == "!=") return leftVal != rightVal;
    if (op == ">")  return leftVal > rightVal;
    if (op == "<")  return leftVal < rightVal;
    if (op == ">=") return leftVal >= rightVal;
    if (op == "<=") return leftVal <= rightVal;

    return false;
}

// ---------------- IF EXECUTION ----------------
inline void execute_if_block(
    const vector<string> &lines,
    int &i
) {
    string condition = lines[i].substr(3);
    bool conditionTrue = evaluate_condition(condition);

    int depth = 1;
    int elseIndex = -1;
    int endifIndex = -1;

    for (int j = i + 1; j < lines.size(); j++) {
        if (lines[j].find("if ") == 0)
            depth++;
        else if (lines[j] == "endif") {
            depth--;
            if (depth == 0) {
                endifIndex = j;
                break;
            }
        }
        else if (lines[j] == "else" && depth == 1) {
            elseIndex = j;
        }
    }

    if (endifIndex == -1) {
        cerr << "Error: missing endif\n";
        exit(1);
    }

    if (conditionTrue) {
        int start = i + 1;
        int end = (elseIndex == -1) ? endifIndex : elseIndex;
        for (int k = start; k < end; k++)
            execute_line(lines[k]);
    }
    else if (elseIndex != -1) {
        for (int k = elseIndex + 1; k < endifIndex; k++)
            execute_line(lines[k]);
    }

    i = endifIndex;
}

#endif // IF_H
