#pragma once
#include <string>
#include <vector>
#include <map>
#include <set>

using namespace std;

// Параметри матричної системи 2x3
const int NUM_PROCESSORS = 6;
const int GRID_ROWS = 2;
const int GRID_COLS = 3;
const int TIME_ADD = 1;
const int TIME_SUB = 1;
const int TIME_MUL = 2;
const int TIME_DIV = 4;
const int TIME_SEND = 1;

struct Node {
    string value;
    Node* left;
    Node* right;
    int id;
    Node(const string& val) : value(val), left(nullptr), right(nullptr), id(-1) {}
    ~Node() { delete left; delete right; }
};

struct Operation {
    int id;
    string op;
    vector<int> deps;
};

struct Task {
    string name;
    int start;
    int duration;
    Task() : start(0), duration(0) {}
    Task(const string& n, int s, int d) : name(n), start(s), duration(d) {}
};

struct SimResult {
    string expression;
    int seqTime;
    int parTime;
    double speedup;
    double efficiency;
    int activeProcs;
};

class ExpressionProcessor {
private:
    string expr;
    vector<string> tokens;
    
    bool isOperator(char c);
    bool isOperand(const string& s);
    int priority(char op);
    vector<string> tokenize(const string& s);
    
public:
    ExpressionProcessor(const string& expression);
    bool validate();
    vector<string> toPostfix();
    string getOptimized();
};

class ExprTree {
private:
    Node* root;
    vector<Operation> operations;
    int opCounter;
    
    Node* buildFromPostfix(const vector<string>& postfix);
    void collectOperations(Node* node);
    void printNode(Node* node, int depth);
    
public:
    ExprTree(const vector<string>& postfix);
    ~ExprTree();
    void printTree();
    vector<Operation>& getOperations();
    bool hasOperations();
};

// Комутативний генератор
class CommutativeGen {
private:
    set<string> results;
    Node* copyTree(Node* node);
    string treeToString(Node* node);
    void findCommutative(Node* node, vector<Node*>& nodes);
    void generate(Node* node, int idx, vector<Node*>& nodes);
    Node* buildTreeFromExpr(const string& expr);
    
public:
    vector<string> generateForms(const string& expr);
};

// Асоціативний генератор
class AssociativeGen {
private:
    set<string> results;
    Node* copyTree(Node* node);
    string treeToString(Node* node);
    void getOperands(Node* node, const string& op, vector<Node*>& operands);
    void generateParenthesizations(const vector<Node*>& operands, const string& op,
                                   int start, int end, vector<Node*>& variants);
    void applyToAllSubtrees(Node* node);
    Node* buildTreeFromExpr(const string& expr);
    
public:
    vector<string> generateForms(const string& expr);
};

// Дистрибутивний генератор
class DistributiveGen {
private:
    set<string> results;
    Node* copyTree(Node* node);
    string treeToString(Node* node);
    bool canDistribute(Node* node);
    Node* distribute(Node* node);
    void generateAll(Node* node, int depth);
    Node* buildTreeFromExpr(const string& expr);
    
public:
    vector<string> generateForms(const string& expr);
};

// Матрична система
class MatrixSystem {
private:
    vector<Operation> ops;
    string expr;
    vector<vector<Task>> schedule;
    int parallelTime;
    int sequentialTime;
    
    int getOpTime(const string& op);
    int getDistance(int p1, int p2);
    void buildSchedule();
    
public:
    MatrixSystem(vector<Operation>& operations, const string& expression);
    void simulate();
    void printGantt();
    SimResult getResult();
};
