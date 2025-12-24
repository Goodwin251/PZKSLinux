#include "Lab6.h"
#include <stack>
#include <cctype>
#include <iostream>
#include <algorithm>

ExpressionProcessor::ExpressionProcessor(const string& expression) {
    expr = expression;
    expr.erase(remove(expr.begin(), expr.end(), ' '), expr.end());
    tokens = tokenize(expr);
}

bool ExpressionProcessor::isOperator(char c) {
    return c == '+' || c == '-' || c == '*' || c == '/';
}

bool ExpressionProcessor::isOperand(const string& s) {
    if (s.empty()) return false;
    if (s == "+" || s == "-" || s == "*" || s == "/" || s == "(" || s == ")") return false;
    return true;
}

int ExpressionProcessor::priority(char op) {
    if (op == '+' || op == '-') return 1;
    if (op == '*' || op == '/') return 2;
    return 0;
}

vector<string> ExpressionProcessor::tokenize(const string& s) {
    vector<string> result;
    string current;
    
    for (size_t i = 0; i < s.length(); i++) {
        char c = s[i];
        if (isalnum(c) || c == '.') {
            current += c;
        } else if (isOperator(c) || c == '(' || c == ')') {
            if (!current.empty()) {
                result.push_back(current);
                current.clear();
            }
            result.push_back(string(1, c));
        }
    }
    if (!current.empty()) {
        result.push_back(current);
    }
    return result;
}

bool ExpressionProcessor::validate() {
    int brackets = 0;
    for (size_t i = 0; i < tokens.size(); i++) {
        if (tokens[i] == "(") brackets++;
        else if (tokens[i] == ")") brackets--;
        if (brackets < 0) return false;
    }
    return brackets == 0 && !tokens.empty();
}

vector<string> ExpressionProcessor::toPostfix() {
    vector<string> output;
    stack<string> ops;
    
    for (size_t i = 0; i < tokens.size(); i++) {
        const string& t = tokens[i];
        if (isOperand(t)) {
            output.push_back(t);
        } else if (t == "(") {
            ops.push(t);
        } else if (t == ")") {
            while (!ops.empty() && ops.top() != "(") {
                output.push_back(ops.top());
                ops.pop();
            }
            if (!ops.empty()) ops.pop();
        } else if (isOperator(t[0])) {
            while (!ops.empty() && ops.top() != "(" && priority(ops.top()[0]) >= priority(t[0])) {
                output.push_back(ops.top());
                ops.pop();
            }
            ops.push(t);
        }
    }
    while (!ops.empty()) {
        output.push_back(ops.top());
        ops.pop();
    }
    return output;
}

string ExpressionProcessor::getOptimized() {
    string result;
    for (size_t i = 0; i < tokens.size(); i++) {
        result += tokens[i];
    }
    return result;
}



// ExprTree
ExprTree::ExprTree(const vector<string>& postfix) {
    opCounter = 0;
    root = buildFromPostfix(postfix);
    if (root) collectOperations(root);
}

ExprTree::~ExprTree() { delete root; }

Node* ExprTree::buildFromPostfix(const vector<string>& postfix) {
    stack<Node*> st;
    for (size_t i = 0; i < postfix.size(); i++) {
        const string& t = postfix[i];
        Node* node = new Node(t);
        if (t == "+" || t == "-" || t == "*" || t == "/") {
            if (st.size() >= 2) {
                node->right = st.top(); st.pop();
                node->left = st.top(); st.pop();
                node->id = opCounter++;
            }
        }
        st.push(node);
    }
    return st.empty() ? nullptr : st.top();
}

void ExprTree::collectOperations(Node* node) {
    if (!node) return;
    collectOperations(node->left);
    collectOperations(node->right);
    
    if (node->id >= 0) {
        Operation op;
        op.id = node->id;
        op.op = node->value;
        if (node->left && node->left->id >= 0) op.deps.push_back(node->left->id);
        if (node->right && node->right->id >= 0) op.deps.push_back(node->right->id);
        operations.push_back(op);
    }
}

void ExprTree::printNode(Node* node, int depth) {
    if (!node) return;
    printNode(node->right, depth + 1);
    for (int i = 0; i < depth; i++) cout << "    ";
    cout << "-> " << node->value << endl;
    printNode(node->left, depth + 1);
}

void ExprTree::printTree() {
    cout << "Дерево:" << endl;
    printNode(root, 0);
}

vector<Operation>& ExprTree::getOperations() { return operations; }
bool ExprTree::hasOperations() { return !operations.empty(); }
