#ifndef EGERVARY_H
#define EGERVARY_H

#include <vector>
#include <string>
#include <functional>

class EgervaryAlgorithm {
private:
    int M; // количество кандидатов (строки)
    int N; // количество должностей (столбцы)

    std::vector<std::vector<double>> P; // матрица приоритетов
    std::vector<std::vector<double>> C; // матрица двойственной задачи
    std::vector<std::vector<double>> R; // приведённая матрица
    std::vector<std::vector<int>> B;    // бинарная матрица

    std::vector<double> u; // потенциалы строк
    std::vector<double> v; // потенциалы столбцов

    std::vector<int> matchCol; // паросочетание: для каждого столбца - строка
    std::vector<int> matchRow; // паросочетание: для каждой строки - столбец

    bool verbose; // флаг для вывода промежуточных результатов

    // Вспомогательные функции вывода
    void printMatrix(const std::vector<std::vector<double>>& matrix,
                     const std::string& title, int precision = 2) const;
    void printBinaryMatrix(const std::vector<std::vector<int>>& matrix,
                          const std::string& title) const;

    // Этап 1: вычисление матрицы двойственной задачи
    void computeDualMatrix();

    // Этап 2: приведение матрицы и построение начального паросочетания
    void reduceMatrix();
    void buildInitialMatching();

    // Этапы 3-4: поиск аугментирующего пути и увеличение паросочетания
    bool findAugmentingPath(int startCol);
    bool dfsAugment(int col, std::vector<bool>& visCol,
                   std::vector<bool>& visRow,
                   std::vector<int>& predRow,
                   std::vector<int>& predCol,
                   int& lastUnmatchedRow);
    void augmentMatching(int startCol, int lastUnmatchedRow,
                        const std::vector<int>& predRow,
                        const std::vector<int>& predCol);

    // Этап 5: алгоритм Егервари (коррекция потенциалов)
    void findReachableVertices(std::vector<bool>& visCol,
                              std::vector<bool>& visRow) const;
    double computeAlpha(const std::vector<bool>& visCol,
                       const std::vector<bool>& visRow) const;
    void updatePotentials(const std::vector<bool>& visCol,
                         const std::vector<bool>& visRow, double alpha);
    void updateMatrices();

public:
    EgervaryAlgorithm(int rows, int cols, bool verbose_output = true);

    // Загрузка данных
    void loadFromMatrix(const std::vector<std::vector<double>>& priorities);
    bool loadFromFile(const std::string& filename);
    void inputFromKeyboard();

    // Выполнение алгоритма
    void run();

    // Получение результатов
    std::vector<int> getAssignment() const; // назначение: должность -> кандидат
    double getTotalUtility() const;
    void printResult() const;
};

#endif // EGERVARY_H