#include <iostream>
#include <fstream>
#include <string>
#include <limits>
#include "egervary.h"

using namespace std;

// Функция для ввода данных с клавиатуры
void inputFromKeyboard(EgervaryAlgorithm& algo, int M, int N) {
    cout << "\n=== ВВОД ДАННЫХ С КЛАВИАТУРЫ ===\n";
    algo.inputFromKeyboard();
}

// Функция для чтения данных из файла - создает новый объект
EgervaryAlgorithm* loadFromFile(const string& filename) {
    cout << "\n=== ЧТЕНИЕ ДАННЫХ ИЗ ФАЙЛА: " << filename << " ===\n";

    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Ошибка: не удалось открыть файл " << filename << endl;
        return nullptr;
    }

    int M, N;
    file >> M >> N;
    file.close();

    // Проверка условия
    if (M <= N) {
        cerr << "Ошибка: В файле M должно быть больше N (M=" << M << ", N=" << N << ")" << endl;
        return nullptr;
    }

    // Создаем новый объект с правильными размерами
    EgervaryAlgorithm* algo = new EgervaryAlgorithm(M, N, true);

    if (!algo->loadFromFile(filename)) {
        delete algo;
        return nullptr;
    }

    cout << "Данные успешно загружены. Кандидатов: " << M
         << ", Должностей: " << N << endl;
    return algo;
}

// Функция выбора режима ввода
int selectInputMode() {
    int choice;
    cout << "\n============================================\n";
    cout << "  АЛГОРИТМ ЕГЕРВАРИ ДЛЯ ЗАДАЧИ О НАЗНАЧЕНИЯХ\n";
    cout << "============================================\n";
    cout << "Выберите режим ввода данных:\n";
    cout << "1. Ввод с клавиатуры\n";
    cout << "2. Загрузка из файла\n";
    cout << "0. Выход\n";
    cout << "Ваш выбор: ";

    while (!(cin >> choice) || choice < 0 || choice > 2) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Неверный ввод. Выберите 0-2: ";
    }

    return choice;
}

// Функция ввода размеров с клавиатуры
void inputDimensions(int& M, int& N) {
    cout << "Введите количество кандидатов (M): ";
    while (!(cin >> M) || M <= 0) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Неверный ввод. Введите положительное число: ";
    }

    cout << "Введите количество должностей (N): ";
    while (!(cin >> N) || N <= 0 || N >= M) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        if (N >= M) {
            cout << "Количество должностей должно быть меньше количества кандидатов. ";
        }
        cout << "Введите положительное число (< " << M << "): ";
    }
}

int main() {
    setlocale(LC_ALL, "Russian");

    while (true) {
        int choice = selectInputMode();

        if (choice == 0) {
            cout << "\nПрограмма завершена.\n";
            break;
        }

        EgervaryAlgorithm* algo = nullptr;
        string filename;

        try {
            switch (choice) {
                case 1: {
                    // Ввод с клавиатуры
                    int M, N;
                    inputDimensions(M, N);

                    algo = new EgervaryAlgorithm(M, N, true);
                    inputFromKeyboard(*algo, M, N);
                    break;
                }

                case 2: {
                    // Загрузка из файла
                    cout << "Введите имя файла: ";
                    cin >> filename;

                    algo = loadFromFile(filename);
                    if (!algo) {
                        continue;
                    }
                    break;
                }
            }

            algo->run();
            algo->printResult();

            cout << "\n=== РЕЗУЛЬТАТЫ ===\n";
            vector<int> assignment = algo->getAssignment();
            cout << "Вектор назначений (должность -> кандидат): ";
            for (int j = 0; j < assignment.size(); ++j) {
                cout << assignment[j] << " ";
            }
            cout << "\nОбщая полезность: " << algo->getTotalUtility() << "\n";

            delete algo;

        } catch (const exception& e) {
            cerr << "\nОшибка: " << e.what() << endl;
            if (algo) delete algo;
        }

        cout << "\nНажмите Enter для продолжения...";
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cin.get();
    }

    return 0;
}