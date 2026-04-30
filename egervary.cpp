#include "egervary.h"
#include <iostream>
#include <fstream>
#include <queue>
#include <limits>
#include <cmath>
#include <iomanip>
#include <algorithm>

using namespace std;

const double EPS = 1e-9;

EgervaryAlgorithm::EgervaryAlgorithm(int rows, int cols, bool verbose_output) 
    : M(rows), N(cols), verbose(verbose_output) {
    if (M <= N) {
        throw invalid_argument("Количество кандидатов (M) должно быть больше количества должностей (N)");
    }
    
    // Инициализация матриц
    P.resize(M, vector<double>(N, 0.0));
    C.resize(M, vector<double>(N, 0.0));
    R.resize(M, vector<double>(N, 0.0));
    B.resize(M, vector<int>(N, 0));
    
    // Инициализация потенциалов
    u.resize(M, 0.0);
    v.resize(N, 0.0);
    
    // Инициализация паросочетания
    matchCol.resize(N, -1);
    matchRow.resize(M, -1);
}

// Вспомогательные функции вывода
void EgervaryAlgorithm::printMatrix(const vector<vector<double>>& matrix, 
                                   const string& title, int precision) const {
    if (!verbose) return;
    cout << title << ":\n";
    for (const auto& row : matrix) {
        for (double val : row) {
            cout << setw(8) << fixed << setprecision(precision) << val << " ";
        }
        cout << "\n";
    }
    cout << endl;
}
void EgervaryAlgorithm::printBinaryMatrix(const vector<vector<int>>& matrix, 
                                         const string& title) const {
    if (!verbose) return;
    cout << title << ":\n";
    for (const auto& row : matrix) {
        for (int val : row) {
            cout << setw(2) << val << " ";
        }
        cout << "\n";
    }
    cout << endl;
}

// Загрузка данных
void EgervaryAlgorithm::loadFromMatrix(const vector<vector<double>>& priorities) {
    if (priorities.size() != M || (M > 0 && priorities[0].size() != N)) {
        throw invalid_argument("Неверные размеры матрицы приоритетов");
    }
    P = priorities;
}
bool EgervaryAlgorithm::loadFromFile(const string& filename) {
    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Ошибка: не удалось открыть файл " << filename << endl;
        return false;
    }
    
    file >> M >> N;
    if (M <= N) {
        cerr << "Ошибка: M должно быть больше N" << endl;
        return false;
    }
    
    // Переинициализация матриц
    P.assign(M, vector<double>(N, 0.0));
    C.assign(M, vector<double>(N, 0.0));
    R.assign(M, vector<double>(N, 0.0));
    B.assign(M, vector<int>(N, 0));
    u.assign(M, 0.0);
    v.assign(N, 0.0);
    matchCol.assign(N, -1);
    matchRow.assign(M, -1);
    
    for (int i = 0; i < M; ++i) {
        for (int j = 0; j < N; ++j) {
            if (!(file >> P[i][j])) {
                cerr << "Ошибка чтения данных из файла" << endl;
                return false;
            }
        }
    }
    
    file.close();
    return true;
}
void EgervaryAlgorithm::inputFromKeyboard() {
    cout << "Введите матрицу приоритетов (полезностей) построчно (" 
         << M << " строк по " << N << " чисел):\n";
    
    for (int i = 0; i < M; ++i) {
        cout << "Кандидат " << i << ": ";
        for (int j = 0; j < N; ++j) {
            cin >> P[i][j];
        }
    }
}

// Этап 1: вычисление матрицы двойственной задачи
void EgervaryAlgorithm::computeDualMatrix() {
    for (int i = 0; i < M; ++i) {
        for (int j = 0; j < N; ++j) {
            C[i][j] = -P[i][j]; // максимизация -> минимизация
        }
    }
    if (verbose) {
        cout << "\n=== ЭТАП 1: Матрица двойственной задачи (минимизация) ===\n";
        printMatrix(C, "Матрица C (двойственная)");
    }
}

// Этап 2: приведение матрицы
void EgervaryAlgorithm::reduceMatrix() {
    // Построчное вычитание минимума
    for (int i = 0; i < M; ++i) {
        double rowMin = C[i][0];
        for (int j = 1; j < N; ++j) {
            if (C[i][j] < rowMin) rowMin = C[i][j];
        }
        u[i] = rowMin;
        for (int j = 0; j < N; ++j) {
            R[i][j] = C[i][j] - u[i];
        }
    }
    
    if (verbose) {
        cout << "\n=== ЭТАП 2: Приведение матрицы ===\n";
        cout << "Потенциалы строк (u_i): ";
        for (int i = 0; i < M; ++i) cout << u[i] << " ";
        cout << endl;
    }
    
    // Постолбцовое вычитание минимума
    for (int j = 0; j < N; ++j) {
        double colMin = R[0][j];
        for (int i = 1; i < M; ++i) {
            if (R[i][j] < colMin) colMin = R[i][j];
        }
        v[j] = colMin;
        for (int i = 0; i < M; ++i) {
            R[i][j] -= v[j];
        }
    }
    
    if (verbose) {
        cout << "Потенциалы столбцов (v_j): ";
        for (int j = 0; j < N; ++j) cout << v[j] << " ";
        cout << endl;
        printMatrix(R, "Приведённая матрица R");
    }
    
    // Построение бинарной матрицы
    updateMatrices();
    
    if (verbose) {
        printBinaryMatrix(B, "Бинарная матрица B (граф равенства)");
    }
}
void EgervaryAlgorithm::updateMatrices() {
    for (int i = 0; i < M; ++i) {
        for (int j = 0; j < N; ++j) {
            R[i][j] = C[i][j] - u[i] - v[j];
            B[i][j] = (fabs(R[i][j]) < EPS) ? 1 : 0;
        }
    }
}
// Построение начального паросочетания
void EgervaryAlgorithm::buildInitialMatching() {
    // Жадный алгоритм для начального паросочетания
    vector<bool> usedRow(M, false);
    
    for (int j = 0; j < N; ++j) {
        for (int i = 0; i < M; ++i) {
            if (B[i][j] && !usedRow[i]) {
                matchCol[j] = i;
                matchRow[i] = j;
                usedRow[i] = true;
                break;
            }
        }
    }
    
    if (verbose) {
        cout << "\nНачальное паросочетание:\n";
        for (int j = 0; j < N; ++j) {
            if (matchCol[j] != -1) {
                cout << "  Должность " << j << " -> Кандидат " << matchCol[j] << "\n";
            } else {
                cout << "  Должность " << j << " -> не назначен\n";
            }
        }
        cout << endl;
    }
}

// Этапы 3-4: поиск и увеличение паросочетания
bool EgervaryAlgorithm::dfsAugment(int col, vector<bool>& visCol, 
                                  vector<bool>& visRow,
                                  vector<int>& predRow, 
                                  vector<int>& predCol,
                                  int& lastUnmatchedRow) {
    if (verbose) {
        cout << "  Посещаем должность " << col << endl;
    }
    
    for (int i = 0; i < M; ++i) {
        if (B[i][col] && !visRow[i]) {
            visRow[i] = true;
            predRow[i] = col;
            
            if (verbose) {
                cout << "    Проверяем кандидата " << i;
            }
            
            if (matchRow[i] == -1) {
                lastUnmatchedRow = i;
                if (verbose) {
                    cout << " (ненасыщенный) - путь найден!\n";
                }
                return true;
            }
            
            if (verbose) {
                cout << " (насыщен должностью " << matchRow[i] << ")\n";
            }
            
            int nextCol = matchRow[i];
            if (!visCol[nextCol]) {
                visCol[nextCol] = true;
                predCol[nextCol] = i;
                if (dfsAugment(nextCol, visCol, visRow, predRow, predCol, lastUnmatchedRow)) {
                    return true;
                }
            }
        }
    }
    return false;
}
void EgervaryAlgorithm::augmentMatching(int startCol, int lastUnmatchedRow,
                                       const vector<int>& predRow,
                                       const vector<int>& predCol) {
    int curRow = lastUnmatchedRow;
    int curCol = predRow[curRow];
    
    // Перекраска цепочки
    while (true) {
        int prevMatch = matchRow[curRow];
        matchRow[curRow] = curCol;
        matchCol[curCol] = curRow;
        
        if (curCol == startCol) break;
        
        int prevRow = predCol[curCol];
        curCol = predRow[prevRow];
        curRow = prevRow;
    }
}
bool EgervaryAlgorithm::findAugmentingPath(int startCol) {
    if (verbose) {
        cout << "\n=== ЭТАП 3: Поиск аугментирующего пути от должности " 
             << startCol << " ===\n";
    }
    
    vector<bool> visCol(N, false), visRow(M, false);
    vector<int> predRow(M, -1), predCol(N, -1);
    int lastUnmatchedRow = -1;
    
    visCol[startCol] = true;
    
    if (!dfsAugment(startCol, visCol, visRow, predRow, predCol, lastUnmatchedRow)) {
        if (verbose) {
            cout << "  Аугментирующий путь не найден.\n";
        }
        return false;
    }
    
    // Этап 4: увеличение паросочетания
    if (verbose) {
        cout << "\n=== ЭТАП 4: Увеличение паросочетания ===\n";
        cout << "Найдена аугментирующая цепочка! Перекрашиваем...\n";
    }
    
    augmentMatching(startCol, lastUnmatchedRow, predRow, predCol);
    
    if (verbose) {
        cout << "Новое паросочетание:\n";
        for (int j = 0; j < N; ++j) {
            if (matchCol[j] != -1) {
                cout << "  Должность " << j << " -> Кандидат " << matchCol[j] << "\n";
            } else {
                cout << "  Должность " << j << " -> не назначен\n";
            }
        }
        cout << endl;
    }
    
    return true;
}

// Этап 5: алгоритм Егервари
void EgervaryAlgorithm::findReachableVertices(vector<bool>& visCol, 
                                             vector<bool>& visRow) const {
    queue<int> qCol;
    
    // Начинаем с ненасыщенных столбцов
    for (int j = 0; j < N; ++j) {
        if (matchCol[j] == -1) {
            visCol[j] = true;
            qCol.push(j);
        }
    }
    
    while (!qCol.empty()) {
        int j = qCol.front();
        qCol.pop();
        
        for (int i = 0; i < M; ++i) {
            if (B[i][j] && !visRow[i]) {
                visRow[i] = true;
                if (matchRow[i] != -1) {
                    int j2 = matchRow[i];
                    if (!visCol[j2]) {
                        visCol[j2] = true;
                        qCol.push(j2);
                    }
                }
            }
        }
    }
}
double EgervaryAlgorithm::computeAlpha(const vector<bool>& visCol, 
                                      const vector<bool>& visRow) const {
    double alpha = numeric_limits<double>::max();
    
    for (int j = 0; j < N; ++j) {
        if (visCol[j]) {
            for (int i = 0; i < M; ++i) {
                if (!visRow[i]) {
                    if (R[i][j] < alpha) {
                        alpha = R[i][j];
                    }
                }
            }
        }
    }
    
    return alpha;
}
void EgervaryAlgorithm::updatePotentials(const vector<bool>& visCol, 
                                        const vector<bool>& visRow, 
                                        double alpha) {
    // Вычитаем alpha из строк I (достижимых строк)
    for (int i = 0; i < M; ++i) {
        if (visRow[i]) {
            u[i] -= alpha;
        }
    }
    
    // Прибавляем alpha к столбцам J (достижимым столбцам)
    for (int j = 0; j < N; ++j) {
        if (visCol[j]) {
            v[j] += alpha;
        }
    }
}
// Основной метод выполнения алгоритма
void EgervaryAlgorithm::run() {
    if (verbose) {
        cout << "\n========== ЗАПУСК АЛГОРИТМА ЕГЕРВАРИ ==========\n";
        cout << "Кандидатов: " << M << ", Должностей: " << N << "\n";
        printMatrix(P, "\nИсходная матрица приоритетов P");
    }
    
    // Этап 1
    computeDualMatrix();
    
    // Этап 2
    reduceMatrix();
    buildInitialMatching();
    
    // Основной цикл
    int iteration = 0;
    while (true) {
        // Проверка насыщенности
        int matchedCount = 0;
        for (int j = 0; j < N; ++j) {
            if (matchCol[j] != -1) matchedCount++;
        }
        
        if (matchedCount == N) {
            if (verbose) {
                cout << "\nВсе должности заполнены!\n";
            }
            break;
        }
        
        if (verbose) {
            cout << "\n--- Итерация " << ++iteration << " ---\n";
            cout << "Насыщено должностей: " << matchedCount << " из " << N << "\n";
        }
        
        // Пытаемся найти аугментирующий путь для ненасыщенных столбцов
        bool augmented = false;
        for (int j = 0; j < N; ++j) {
            if (matchCol[j] == -1) {
                if (findAugmentingPath(j)) {
                    augmented = true;
                    break;
                }
            }
        }
        
        if (augmented) continue;
        
        // Этап 5: коррекция потенциалов
        if (verbose) {
            cout << "\n=== ЭТАП 5: Коррекция потенциалов (алгоритм Егервари) ===\n";
        }
        
        // 5.1: поиск достижимых вершин
        vector<bool> visCol(N, false), visRow(M, false);
        findReachableVertices(visCol, visRow);
        
        vector<int> I, J;
        for (int i = 0; i < M; ++i) if (visRow[i]) I.push_back(i);
        for (int j = 0; j < N; ++j) if (visCol[j]) J.push_back(j);
        
        if (verbose) {
            cout << "5.1. Достижимые вершины:\n";
            cout << "  I (строки-кандидаты): { ";
            for (int i : I) cout << i << " ";
            cout << "}\n";
            cout << "  J (столбцы-должности): { ";
            for (int j : J) cout << j << " ";
            cout << "}\n";
        }
        
        // 5.2: вычисление alpha
        double alpha = computeAlpha(visCol, visRow);
        if (verbose) {
            cout << "5.2. alpha = " << alpha << "\n";
        }
        
        // 5.3: обновление потенциалов и матриц
        updatePotentials(visCol, visRow, alpha);
        
        if (verbose) {
            cout << "5.3. Обновлённые потенциалы:\n";
            cout << "  u: ";
            for (int i = 0; i < M; ++i) cout << u[i] << " ";
            cout << "\n  v: ";
            for (int j = 0; j < N; ++j) cout << v[j] << " ";
            cout << "\n";
        }
        
        updateMatrices();
        
        if (verbose) {
            printMatrix(R, "Обновлённая приведённая матрица R");
            printBinaryMatrix(B, "Обновлённая бинарная матрица B");
        }
    }
    
    // Этап 6: вывод результата
    if (verbose) {
        cout << "\n=== ЭТАП 6: Итоговый результат ===\n";
    }
}
// Получение результатов
vector<int> EgervaryAlgorithm::getAssignment() const {
    return matchCol;
}
double EgervaryAlgorithm::getTotalUtility() const {
    double total = 0.0;
    for (int j = 0; j < N; ++j) {
        int i = matchCol[j];
        if (i != -1) {
            total += P[i][j];
        }
    }
    return total;
}
void EgervaryAlgorithm::printResult() const {
    cout << "\n============================================\n";
    cout << "        РЕЗУЛЬТАТ НАЗНАЧЕНИЯ\n";
    cout << "============================================\n";
    cout << "Назначения (Должность -> Кандидат):\n";
    
    for (int j = 0; j < N; ++j) {
        int i = matchCol[j];
        cout << "  Должность " << j << " -> Кандидат " << i;
        if (i != -1) {
            cout << " (полезность: " << P[i][j] << ")";
        }
        cout << "\n";
    }
    
    double totalUtility = getTotalUtility();
    cout << "\nСуммарная полезность: " << totalUtility << "\n";
    
    // Проверка оптимальности
    cout << "\nПроверка оптимальности:\n";
    bool optimal = true;
    for (int i = 0; i < M; ++i) {
        for (int j = 0; j < N; ++j) {
            if (fabs(R[i][j] + EPS) < 0) {
                cout << "  Внимание: отрицательное значение в R[" 
                     << i << "][" << j << "] = " << R[i][j] << "\n";
                optimal = false;
            }
        }
    }
    
    if (optimal) {
        cout << "  Решение оптимально (все R[i][j] >= 0).\n";
    }
    
    cout << "============================================\n";
}