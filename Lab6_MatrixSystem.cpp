#include "Lab6.h"
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <sstream>
#include <map>

MatrixSystem::MatrixSystem(vector<Operation>& operations, const string& expression) 
    : ops(operations), expr(expression), parallelTime(0), sequentialTime(0) {
    schedule.resize(NUM_PROCESSORS);
}

int MatrixSystem::getOpTime(const string& op) {
    if (op == "+") return TIME_ADD;
    if (op == "-") return TIME_SUB;
    if (op == "*") return TIME_MUL;
    if (op == "/") return TIME_DIV;
    return 1;
}

int MatrixSystem::getDistance(int p1, int p2) {
    int r1 = p1 / GRID_COLS, c1 = p1 % GRID_COLS;
    int r2 = p2 / GRID_COLS, c2 = p2 % GRID_COLS;
    return abs(r1 - r2) + abs(c1 - c2);
}

void MatrixSystem::buildSchedule() {
    if (ops.empty()) return;
    
    // Обчислюємо рівні операцій (глибина в дереві залежностей)
    vector<int> levels(ops.size(), 0);
    for (size_t i = 0; i < ops.size(); i++) {
        for (size_t d = 0; d < ops[i].deps.size(); d++) {
            int dep = ops[i].deps[d];
            levels[i] = max(levels[i], levels[dep] + 1);
        }
    }
    
    int maxLevel = *max_element(levels.begin(), levels.end());
    vector<int> opEndTime(ops.size(), 0);
    vector<int> opProcessor(ops.size(), -1);
    
    // Обробляємо рівні послідовно
    for (int level = 0; level <= maxLevel; level++) {
        // Збираємо операції цього рівня, групуємо за типом
        map<string, vector<int> > opsByType;
        for (size_t i = 0; i < ops.size(); i++) {
            if (levels[i] == level) {
                opsByType[ops[i].op].push_back(i);
            }
        }
        
        // Для кожного типу операцій
        for (map<string, vector<int> >::iterator it = opsByType.begin(); it != opsByType.end(); ++it) {
            string opType = it->first;
            vector<int>& opList = it->second;
            int opTime = getOpTime(opType);
            
            // Визначаємо мінімальний час початку для кожної операції
            vector<int> minStart(opList.size(), 0);
            for (size_t i = 0; i < opList.size(); i++) {
                int opIdx = opList[i];
                for (size_t d = 0; d < ops[opIdx].deps.size(); d++) {
                    int dep = ops[opIdx].deps[d];
                    minStart[i] = max(minStart[i], opEndTime[dep]);
                }
            }
            
            // Розподіляємо операції по процесорах паралельно
            int numOps = opList.size();
            int procsNeeded = min(numOps, NUM_PROCESSORS);
            
            for (size_t i = 0; i < opList.size(); i++) {
                int opIdx = opList[i];
                int proc = i % procsNeeded;
                
                // Враховуємо пересилки від залежностей
                int actualStart = minStart[i];
                for (size_t d = 0; d < ops[opIdx].deps.size(); d++) {
                    int dep = ops[opIdx].deps[d];
                    if (opProcessor[dep] >= 0 && opProcessor[dep] != proc) {
                        int dist = getDistance(opProcessor[dep], proc);
                        actualStart = max(actualStart, opEndTime[dep] + dist * TIME_SEND);
                        
                        // Додаємо пересилки
                        int fromProc = opProcessor[dep];
                        int r1 = fromProc / GRID_COLS, c1 = fromProc % GRID_COLS;
                        int r2 = proc / GRID_COLS, c2 = proc % GRID_COLS;
                        int sendStart = opEndTime[dep];
                        int curProc = fromProc;
                        
                        while (c1 != c2) {
                            int nextC = (c2 > c1) ? c1 + 1 : c1 - 1;
                            int nextProc = r1 * GRID_COLS + nextC;
                            schedule[curProc].push_back(Task("s", sendStart, TIME_SEND));
                            schedule[nextProc].push_back(Task("r", sendStart, TIME_SEND));
                            sendStart += TIME_SEND;
                            curProc = nextProc;
                            c1 = nextC;
                        }
                        while (r1 != r2) {
                            int nextR = (r2 > r1) ? r1 + 1 : r1 - 1;
                            int nextProc = nextR * GRID_COLS + c1;
                            schedule[curProc].push_back(Task("s", sendStart, TIME_SEND));
                            schedule[nextProc].push_back(Task("r", sendStart, TIME_SEND));
                            sendStart += TIME_SEND;
                            curProc = nextProc;
                            r1 = nextR;
                        }
                    }
                }
                
                stringstream ss;
                ss << opType << "_" << opIdx;
                schedule[proc].push_back(Task(ss.str(), actualStart, opTime));
                opEndTime[opIdx] = actualStart + opTime;
                opProcessor[opIdx] = proc;
            }
        }
    }
    
    for (int p = 0; p < NUM_PROCESSORS; p++) {
        for (size_t i = 0; i < schedule[p].size(); i++) {
            parallelTime = max(parallelTime, schedule[p][i].start + schedule[p][i].duration);
        }
    }
    for (size_t i = 0; i < ops.size(); i++) {
        sequentialTime += getOpTime(ops[i].op);
    }
}

void MatrixSystem::simulate() { buildSchedule(); }

void MatrixSystem::printGantt() {
    cout << "\n=== Дiаграма Ганта ===" << endl;
    cout << "Топологiя 2x3:  P1-P2-P3" << endl;
    cout << "                |  |  |" << endl;
    cout << "                P4-P5-P6" << endl;
    
    cout << "         ";
    for (int t = 0; t <= parallelTime; t++) cout << setw(3) << t;
    cout << endl << "         ";
    for (int t = 0; t <= parallelTime; t++) cout << "---";
    cout << endl;
    
    for (int p = 0; p < NUM_PROCESSORS; p++) {
        cout << "P" << (p + 1) << "      |";
        vector<char> timeline(parallelTime + 1, ' ');
        for (size_t i = 0; i < schedule[p].size(); i++) {
            Task& t = schedule[p][i];
            char sym = t.name[0];
            if (t.name.find('+') != string::npos) sym = '+';
            else if (t.name.find('-') != string::npos) sym = '-';
            else if (t.name.find('*') != string::npos) sym = '*';
            else if (t.name.find('/') != string::npos) sym = '/';
            for (int j = 0; j < t.duration && t.start + j <= parallelTime; j++) {
                timeline[t.start + j] = sym;
            }
        }
        for (int t = 0; t <= parallelTime; t++) cout << setw(3) << timeline[t];
        cout << "|" << endl;
    }
    cout << "         ";
    for (int t = 0; t <= parallelTime; t++) cout << "---";
    cout << endl;
}

SimResult MatrixSystem::getResult() {
    SimResult r;
    r.expression = expr;
    r.seqTime = sequentialTime;
    r.parTime = parallelTime;
    r.speedup = parallelTime > 0 ? (double)sequentialTime / parallelTime : 1.0;
    r.activeProcs = 0;
    for (int p = 0; p < NUM_PROCESSORS; p++) {
        if (!schedule[p].empty()) r.activeProcs++;
    }
    r.efficiency = r.activeProcs > 0 ? r.speedup / r.activeProcs : 0;
    return r;
}
