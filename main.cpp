#include <iostream>
#include <iomanip>
#include <vector>
#include <algorithm>
#include <set>
#include "Lab6.h"

using namespace std;

void printHeader() {
    cout << "========================================================" << endl;
    cout << "     ЛАБОРАТОРНА РОБОТА №6 (РГР)" << endl;
    cout << "     Вибiр оптимального способу розпаралелювання АВ" << endl;
    cout << "========================================================" << endl;
    cout << "Параметри системи:" << endl;
    cout << "  Тип: Матрична система" << endl;
    cout << "  Процесорiв: " << NUM_PROCESSORS << endl;
    cout << "  Топологiя: Часткова решiтка " << GRID_ROWS << "x" << GRID_COLS << endl;
    cout << "  Час: + = " << TIME_ADD << ", - = " << TIME_SUB 
         << ", * = " << TIME_MUL << ", / = " << TIME_DIV 
         << ", пересилка = " << TIME_SEND << endl << endl;
}

SimResult analyzeExpression(const string& expr, bool verbose) {
    ExpressionProcessor proc(expr);
    if (!proc.validate()) {
        SimResult empty;
        empty.expression = expr;
        empty.seqTime = empty.parTime = empty.activeProcs = 0;
        empty.speedup = empty.efficiency = 0;
        return empty;
    }
    
    vector<string> postfix = proc.toPostfix();
    ExprTree tree(postfix);
    
    if (!tree.hasOperations()) {
        SimResult empty;
        empty.expression = expr;
        empty.seqTime = empty.parTime = empty.activeProcs = 0;
        empty.speedup = empty.efficiency = 0;
        return empty;
    }
    
    if (verbose) {
        cout << "Вираз: " << expr << endl;
        tree.printTree();
    }
    
    MatrixSystem system(tree.getOperations(), expr);
    system.simulate();
    if (verbose) system.printGantt();
    return system.getResult();
}

void printTable(const vector<SimResult>& results, const string& title) {
    cout << "\n" << title << endl;
    cout << string(90, '-') << endl;
    cout << setw(40) << left << "Форма виразу" 
         << setw(6) << "P" << setw(6) << "Ts" << setw(6) << "Tp"
         << setw(10) << "S" << setw(10) << "E" << endl;
    cout << string(90, '-') << endl;
    
    for (size_t i = 0; i < results.size(); i++) {
        const SimResult& r = results[i];
        string e = r.expression;
        if (e.length() > 38) e = e.substr(0, 35) + "...";
        cout << setw(40) << left << e
             << setw(6) << r.activeProcs << setw(6) << r.seqTime << setw(6) << r.parTime
             << setw(10) << fixed << setprecision(3) << r.speedup
             << setw(10) << r.efficiency << endl;
    }
    cout << string(90, '-') << endl;
}

int main() {
    #ifdef _WIN32
    system("chcp 65001 > nul");
    #endif
    
    printHeader();
    string input;
    
    while (true) {
        cout << "Введiть вираз (або 'exit'): ";
        getline(cin, input);
        if (input == "exit") break;
        if (input.empty()) continue;
        
        ExpressionProcessor proc(input);
        if (!proc.validate()) {
            cout << "Помилка: невалiдний вираз!" << endl;
            continue;
        }
        
        cout << "\n=== АНАЛIЗ ===" << endl;
        cout << "--- Оригiнальний вираз ---" << endl;
        SimResult orig = analyzeExpression(input, true);
        
        if (orig.parTime == 0) {
            cout << "Вираз не мiстить операцiй для аналiзу" << endl;
            continue;
        }
        
        vector<SimResult> all;
        all.push_back(orig);
        
        // Комутативні форми
        cout << "\n--- Комутативнi форми ---" << endl;
        CommutativeGen cg;
        vector<string> commForms = cg.generateForms(input);
        cout << "Знайдено: " << commForms.size() << endl;
        
        vector<SimResult> commResults;
        set<string> processed;
        processed.insert(input);
        for (size_t i = 0; i < commForms.size() && commResults.size() < 20; i++) {
            if (processed.find(commForms[i]) == processed.end()) {
                SimResult r = analyzeExpression(commForms[i], false);
                if (r.parTime > 0) {
                    commResults.push_back(r);
                    processed.insert(commForms[i]);
                }
            }
        }
        
        // Асоціативні форми
        cout << "\n--- Асоцiативнi форми ---" << endl;
        AssociativeGen ag;
        vector<string> assocForms = ag.generateForms(input);
        cout << "Знайдено: " << assocForms.size() << endl;
        
        vector<SimResult> assocResults;
        for (size_t i = 0; i < assocForms.size() && assocResults.size() < 20; i++) {
            if (processed.find(assocForms[i]) == processed.end()) {
                SimResult r = analyzeExpression(assocForms[i], false);
                if (r.parTime > 0) {
                    assocResults.push_back(r);
                    processed.insert(assocForms[i]);
                }
            }
        }
        
        // Дистрибутивні форми
        cout << "\n--- Дистрибутивнi форми ---" << endl;
        DistributiveGen dg;
        vector<string> distForms = dg.generateForms(input);
        cout << "Знайдено: " << distForms.size() << endl;
        
        vector<SimResult> distResults;
        for (size_t i = 0; i < distForms.size() && distResults.size() < 20; i++) {
            if (processed.find(distForms[i]) == processed.end()) {
                SimResult r = analyzeExpression(distForms[i], false);
                if (r.parTime > 0) {
                    distResults.push_back(r);
                    processed.insert(distForms[i]);
                }
            }
        }
        
        // Результати
        cout << "\n======== РЕЗУЛЬТАТИ ========" << endl;
        vector<SimResult> origVec;
        origVec.push_back(orig);
        printTable(origVec, "Оригiнальний:");
        
        if (!commResults.empty()) {
            vector<SimResult> top(commResults.begin(), 
                                  commResults.begin() + min((size_t)10, commResults.size()));
            printTable(top, "Комутативнi (до 10):");
        }
        if (!assocResults.empty()) {
            vector<SimResult> top(assocResults.begin(), 
                                  assocResults.begin() + min((size_t)10, assocResults.size()));
            printTable(top, "Асоцiативнi (до 10):");
        }
        if (!distResults.empty()) {
            printTable(distResults, "Дистрибутивнi:");
        }
        
        // Збираємо всі для пошуку оптимального
        for (size_t i = 0; i < commResults.size(); i++) all.push_back(commResults[i]);
        for (size_t i = 0; i < assocResults.size(); i++) all.push_back(assocResults[i]);
        for (size_t i = 0; i < distResults.size(); i++) all.push_back(distResults[i]);
        
        // Пошук найкращих
        SimResult* fastest = &all[0];
        SimResult* mostEff = &all[0];
        for (size_t i = 0; i < all.size(); i++) {
            if (all[i].parTime > 0 && all[i].parTime < fastest->parTime) fastest = &all[i];
            if (all[i].efficiency > mostEff->efficiency) mostEff = &all[i];
        }
        
        cout << "\n======== ВИСНОВКИ ========" << endl;
        cout << "Оригiнальний: Tp=" << orig.parTime << ", E=" << fixed << setprecision(3) << orig.efficiency << endl;
        cout << "\nНайшвидший:" << endl;
        cout << "  " << fastest->expression << endl;
        cout << "  Tp=" << fastest->parTime << ", S=" << fastest->speedup << endl;
        if (fastest->parTime < orig.parTime) {
            cout << "  Покращення часу: " << (100.0 * (orig.parTime - fastest->parTime) / orig.parTime) << "%" << endl;
        }
        cout << "\nНайефективнiший:" << endl;
        cout << "  " << mostEff->expression << endl;
        cout << "  E=" << mostEff->efficiency << " при " << mostEff->activeProcs << " проц." << endl;
        if (mostEff->efficiency > orig.efficiency) {
            cout << "  Покращення ефективностi: " << (100.0 * (mostEff->efficiency - orig.efficiency) / orig.efficiency) << "%" << endl;
        }
        cout << "========================================\n" << endl;
    }
    
    cout << "Завершено." << endl;
    return 0;
}
