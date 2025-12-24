#include "Lab6.h"
#include <stack>
#include <iostream>
#include <algorithm>

// Допоміжна функція побудови дерева
static Node* buildTree(const string& expr) {
    ExpressionProcessor proc(expr);
    if (!proc.validate()) return nullptr;
    vector<string> postfix = proc.toPostfix();
    
    stack<Node*> st;
    for (size_t i = 0; i < postfix.size(); i++) {
        const string& t = postfix[i];
        Node* node = new Node(t);
        if (t == "+" || t == "-" || t == "*" || t == "/") {
            if (st.size() >= 2) {
                node->right = st.top(); st.pop();
                node->left = st.top(); st.pop();
            }
        }
        st.push(node);
    }
    return st.empty() ? nullptr : st.top();
}

static bool isOp(char c) {
    return c == '+' || c == '-' || c == '*' || c == '/';
}

static int getPriority(char c) {
    if (c == '*' || c == '/') return 2;
    if (c == '+' || c == '-') return 1;
    return 0;
}

// ===================== CommutativeGen =====================
Node* CommutativeGen::copyTree(Node* node) {
    if (!node) return nullptr;
    Node* n = new Node(node->value);
    n->left = copyTree(node->left);
    n->right = copyTree(node->right);
    return n;
}

string CommutativeGen::treeToString(Node* node) {
    if (!node) return "";
    if (!node->left && !node->right) return node->value;
    
    string left = treeToString(node->left);
    string right = treeToString(node->right);
    
    bool lp = false, rp = false;
    if (node->value == "*" || node->value == "/") {
        if (node->left && (node->left->value == "+" || node->left->value == "-")) lp = true;
        if (node->right && (node->right->value == "+" || node->right->value == "-")) rp = true;
    }
    if (node->value == "-" && node->right && (node->right->value == "+" || node->right->value == "-")) rp = true;
    if (node->value == "/" && node->right && (node->right->value == "*" || node->right->value == "/")) rp = true;
    
    string res;
    if (lp) res += "(" + left + ")"; else res += left;
    res += node->value;
    if (rp) res += "(" + right + ")"; else res += right;
    return res;
}

void CommutativeGen::findCommutative(Node* node, vector<Node*>& nodes) {
    if (!node) return;
    if (node->value == "+" || node->value == "*") nodes.push_back(node);
    findCommutative(node->left, nodes);
    findCommutative(node->right, nodes);
}

void CommutativeGen::generate(Node* node, int idx, vector<Node*>& nodes) {
    if (idx >= (int)nodes.size()) {
        results.insert(treeToString(node));
        return;
    }
    generate(node, idx + 1, nodes);
    Node* cur = nodes[idx];
    swap(cur->left, cur->right);
    vector<Node*> newNodes;
    findCommutative(node, newNodes);
    generate(node, idx + 1, newNodes);
    swap(cur->left, cur->right);
}

vector<string> CommutativeGen::generateForms(const string& expr) {
    results.clear();
    Node* root = buildTree(expr);
    if (!root) return vector<string>();
    
    vector<Node*> commNodes;
    findCommutative(root, commNodes);
    generate(root, 0, commNodes);
    delete root;
    
    return vector<string>(results.begin(), results.end());
}

// ===================== AssociativeGen =====================
Node* AssociativeGen::copyTree(Node* node) {
    if (!node) return nullptr;
    Node* n = new Node(node->value);
    n->left = copyTree(node->left);
    n->right = copyTree(node->right);
    return n;
}

string AssociativeGen::treeToString(Node* node) {
    if (!node) return "";
    if (!node->left && !node->right) return node->value;
    
    string left = treeToString(node->left);
    string right = treeToString(node->right);
    
    bool lp = false, rp = false;
    
    // Для асоціативності завжди показуємо структуру дужками
    if (node->left && isOp(node->left->value[0])) {
        // Для тієї ж операції - показуємо дужки щоб було видно структуру
        if (node->left->value == node->value) lp = true;
        else if (getPriority(node->left->value[0]) < getPriority(node->value[0])) lp = true;
    }
    if (node->right && isOp(node->right->value[0])) {
        // Для тієї ж операції - показуємо дужки 
        if (node->right->value == node->value) rp = true;
        else if (getPriority(node->right->value[0]) < getPriority(node->value[0])) rp = true;
        else if (getPriority(node->right->value[0]) == getPriority(node->value[0]) && 
            (node->value == "-" || node->value == "/")) rp = true;
    }
    
    string res;
    if (lp) res += "(" + left + ")"; else res += left;
    res += node->value;
    if (rp) res += "(" + right + ")"; else res += right;
    return res;
}

void AssociativeGen::getOperands(Node* node, const string& op, vector<Node*>& operands) {
    if (!node) return;
    if (node->value == op) {
        getOperands(node->left, op, operands);
        getOperands(node->right, op, operands);
    } else {
        operands.push_back(copyTree(node));
    }
}

void AssociativeGen::generateParenthesizations(const vector<Node*>& operands, const string& op,
                                               int start, int end, vector<Node*>& variants) {
    if (start == end) {
        variants.push_back(copyTree(operands[start]));
        return;
    }
    
    for (int split = start; split < end; split++) {
        vector<Node*> leftVars, rightVars;
        generateParenthesizations(operands, op, start, split, leftVars);
        generateParenthesizations(operands, op, split + 1, end, rightVars);
        
        for (size_t i = 0; i < leftVars.size(); i++) {
            for (size_t j = 0; j < rightVars.size(); j++) {
                Node* node = new Node(op);
                node->left = copyTree(leftVars[i]);
                node->right = copyTree(rightVars[j]);
                variants.push_back(node);
            }
        }
        for (size_t i = 0; i < leftVars.size(); i++) delete leftVars[i];
        for (size_t i = 0; i < rightVars.size(); i++) delete rightVars[i];
    }
}

// Рекурсивно застосовуємо асоціативність до всіх підвузлів
void AssociativeGen::applyToAllSubtrees(Node* node) {
    if (!node) return;
    
    // Якщо це асоціативна операція
    if (node->value == "+" || node->value == "*") {
        vector<Node*> operands;
        getOperands(node, node->value, operands);
        
        if (operands.size() >= 3) {
            vector<Node*> variants;
            generateParenthesizations(operands, node->value, 0, operands.size() - 1, variants);
            
            for (size_t i = 0; i < variants.size(); i++) {
                results.insert(treeToString(variants[i]));
                delete variants[i];
            }
        }
        for (size_t i = 0; i < operands.size(); i++) delete operands[i];
    }
    
    // Рекурсивно обробляємо підвирази
    applyToAllSubtrees(node->left);
    applyToAllSubtrees(node->right);
}

vector<string> AssociativeGen::generateForms(const string& expr) {
    results.clear();
    Node* root = buildTree(expr);
    if (!root) return vector<string>();
    
    results.insert(treeToString(root));
    
    // Перевіряємо корінь на асоціативність
    if (root->value == "+" || root->value == "*") {
        vector<Node*> operands;
        getOperands(root, root->value, operands);
        
        if (operands.size() >= 3) {
            vector<Node*> variants;
            generateParenthesizations(operands, root->value, 0, operands.size() - 1, variants);
            
            for (size_t i = 0; i < variants.size(); i++) {
                results.insert(treeToString(variants[i]));
                delete variants[i];
            }
        }
        for (size_t i = 0; i < operands.size(); i++) delete operands[i];
    }
    
    delete root;
    return vector<string>(results.begin(), results.end());
}

// ===================== DistributiveGen =====================
Node* DistributiveGen::copyTree(Node* node) {
    if (!node) return nullptr;
    Node* n = new Node(node->value);
    n->left = copyTree(node->left);
    n->right = copyTree(node->right);
    return n;
}

string DistributiveGen::treeToString(Node* node) {
    if (!node) return "";
    if (!node->left && !node->right) return node->value;
    
    string left = treeToString(node->left);
    string right = treeToString(node->right);
    
    bool lp = false, rp = false;
    if (node->value == "*" || node->value == "/") {
        if (node->left && (node->left->value == "+" || node->left->value == "-")) lp = true;
        if (node->right && (node->right->value == "+" || node->right->value == "-")) rp = true;
    }
    if (node->value == "-" && node->right && (node->right->value == "+" || node->right->value == "-")) rp = true;
    if (node->value == "/" && node->right && (node->right->value == "*" || node->right->value == "/")) rp = true;
    
    string res;
    if (lp) res += "(" + left + ")"; else res += left;
    res += node->value;
    if (rp) res += "(" + right + ")"; else res += right;
    return res;
}

bool DistributiveGen::canDistribute(Node* node) {
    if (!node || node->value != "*") return false;
    if (node->right && (node->right->value == "+" || node->right->value == "-")) return true;
    if (node->left && (node->left->value == "+" || node->left->value == "-")) return true;
    return false;
}

Node* DistributiveGen::distribute(Node* node) {
    if (!node) return nullptr;
    
    if (node->value == "*") {
        // a * (b + c) = a*b + a*c
        if (node->right && (node->right->value == "+" || node->right->value == "-")) {
            Node* newNode = new Node(node->right->value);
            newNode->left = new Node("*");
            newNode->left->left = copyTree(node->left);
            newNode->left->right = copyTree(node->right->left);
            newNode->right = new Node("*");
            newNode->right->left = copyTree(node->left);
            newNode->right->right = copyTree(node->right->right);
            return newNode;
        }
        // (a + b) * c = a*c + b*c
        if (node->left && (node->left->value == "+" || node->left->value == "-")) {
            Node* newNode = new Node(node->left->value);
            newNode->left = new Node("*");
            newNode->left->left = copyTree(node->left->left);
            newNode->left->right = copyTree(node->right);
            newNode->right = new Node("*");
            newNode->right->left = copyTree(node->left->right);
            newNode->right->right = copyTree(node->right);
            return newNode;
        }
    }
    
    Node* newNode = new Node(node->value);
    newNode->left = copyTree(node->left);
    newNode->right = copyTree(node->right);
    return newNode;
}

void DistributiveGen::generateAll(Node* node, int depth) {
    if (!node || depth > 5) return;  // Обмеження глибини
    
    results.insert(treeToString(node));
    
    // Шукаємо всі вузли де можна застосувати дистрибутивність
    vector<Node*> queue;
    queue.push_back(node);
    
    while (!queue.empty()) {
        Node* current = queue.back();
        queue.pop_back();
        if (!current) continue;
        
        if (canDistribute(current)) {
            // Створюємо копію дерева і застосовуємо дистрибутивність
            Node* newTree = copyTree(node);
            
            // Знаходимо відповідний вузол у новому дереві
            vector<Node*> stack1, stack2;
            stack1.push_back(node);
            stack2.push_back(newTree);
            
            while (!stack1.empty()) {
                Node* n1 = stack1.back(); stack1.pop_back();
                Node* n2 = stack2.back(); stack2.pop_back();
                
                if (n1 == current) {
                    // Замінюємо на розподілену форму
                    Node* distributed = distribute(n1);
                    n2->value = distributed->value;
                    delete n2->left;
                    delete n2->right;
                    n2->left = distributed->left;
                    n2->right = distributed->right;
                    distributed->left = nullptr;
                    distributed->right = nullptr;
                    delete distributed;
                    break;
                }
                
                if (n1->right) { stack1.push_back(n1->right); stack2.push_back(n2->right); }
                if (n1->left) { stack1.push_back(n1->left); stack2.push_back(n2->left); }
            }
            
            results.insert(treeToString(newTree));
            generateAll(newTree, depth + 1);
            delete newTree;
        }
        
        queue.push_back(current->left);
        queue.push_back(current->right);
    }
}

vector<string> DistributiveGen::generateForms(const string& expr) {
    results.clear();
    Node* root = buildTree(expr);
    if (!root) return vector<string>();
    
    generateAll(root, 0);
    delete root;
    
    return vector<string>(results.begin(), results.end());
}
