/*
Задача дискретной оптимизации

Автор: Баканов И. П. ФКИ 202
Версия от: 29.03.26
*/

#include <iostream>
#include <vector>
#include <fstream>
#include <algorithm>
#include <string>
#include <numeric>
#include <random>
#include <ctime>

struct Item {
    int value;
    int weight;
};

class Task {
public:
    virtual double estimate(const std::vector<int>& solution) const = 0;
    virtual std::vector<int> get_greedy_start() = 0;
    virtual std::vector<int> get_random_start() = 0;
    virtual bool load_data(const std::string& filename) = 0;
    virtual ~Task() = default;
};

class Knapsack : public Task {
private:
    int n;
    int capacity;
    std::vector<Item> items;

public:
    bool load_data(const std::string& filename) override {
        std::ifstream input(filename);
        if (!input.is_open()) return false;
        input >> n >> capacity;
        items.resize(n);
        for (int i = 0; i < n; ++i) {
            input >> items[i].value >> items[i].weight;
        }
        return true;
    }

    double estimate(const std::vector<int>& solution) const override {
        int total_weight = 0;
        int total_value = 0;
        for (int i = 0; i < n; ++i) {
            if (solution[i] == 1) {
                total_weight += items[i].weight;
                total_value += items[i].value;
            }
        }
        return (total_weight <= capacity) ? (double)total_value : 0.0;
    }

    std::vector<int> get_greedy_start() override {
        std::vector<int> solution(n, 0);
        std::vector<int> indices(n);
        std::iota(indices.begin(), indices.end(), 0);
        std::sort(indices.begin(), indices.end(), [&](int a, int b) {
            return (double)items[a].value / items[a].weight > (double)items[b].value / items[b].weight;
        });
        int current_weight = 0;
        for (int idx : indices) {
            if (current_weight + items[idx].weight <= capacity) {
                solution[idx] = 1;
                current_weight += items[idx].weight;
            }
        }
        return solution;
    }

    std::vector<int> get_random_start() override {
        std::vector<int> sol(n);
        for (int i = 0; i < n; ++i) sol[i] = rand() % 2;
        
        if (estimate(sol) == 0) {
            for(int i = 0; i < n && estimate(sol) == 0; ++i) sol[i] = 0;
        }
        return sol;
    }

    int get_n() const { return n; }
};

class GeneticSolver {
private:
    int pop_size = 100;      // Размер популяции
    int generations = 500;   // Количество поколений
    double mutation_rate = 0.05; // Вероятность мутации каждого бита

public:
    std::vector<int> solve(Task& task) {
        srand(static_cast<unsigned int>(time(0)));
        int n = ((Knapsack&)task).get_n();

        // 1. Создание начальной популяции
        std::vector<std::vector<int>> population(pop_size);
        population[0] = task.get_greedy_start(); // Добавляем жадное решение
        for (int i = 1; i < pop_size; ++i) {
            population[i] = task.get_random_start();
        }

        std::vector<int> best_solution = population[0];
        double best_val = task.estimate(best_solution);

        // Основной цикл эволюции
        for (int gen = 0; gen < generations; ++gen) {
            std::vector<std::vector<int>> next_generation;

            // Сохраняем лучшую особь без изменений
            next_generation.push_back(best_solution);

            while (next_generation.size() < pop_size) {
                // 2. Отбор
                auto parent1 = selection(population, task);
                auto parent2 = selection(population, task);

                // 3. Скрещивание
                auto offspring = crossover(parent1, parent2);

                // 4. Мутация
                mutate(offspring, mutation_rate);

                next_generation.push_back(offspring);

                // Обновление глобального рекорда
                double current_val = task.estimate(offspring);
                if (current_val > best_val) {
                    best_val = current_val;
                    best_solution = offspring;
                }
            }
            population = next_generation;
        }

        return best_solution;
    }

private:
    // Отбор: выбираем двух случайных и берем лучшего
    std::vector<int> selection(const std::vector<std::vector<int>>& pop, const Task& task) {
        int i = rand() % pop.size();
        int j = rand() % pop.size();
        return (task.estimate(pop[i]) > task.estimate(pop[j])) ? pop[i] : pop[j];
    }

    // Скрещивание
    std::vector<int> crossover(const std::vector<int>& p1, const std::vector<int>& p2) {
        int point = rand() % p1.size();
        std::vector<int> child = p1;
        for (int i = point; i < p1.size(); ++i) {
            child[i] = p2[i];
        }
        return child;
    }

    // Мутация: инверсия бита с заданной вероятностью
    void mutate(std::vector<int>& ind, double rate) {
        for (int i = 0; i < ind.size(); ++i) {
            if ((double)rand() / RAND_MAX < rate) {
                ind[i] = 1 - ind[i];
            }
        }
    }
};

int main() {
    Knapsack task;
    GeneticSolver solver;

    if (!task.load_data("KS_test_50.txt")) {
        std::cerr << "Ошибка при загрузке файла" << std::endl;
        return 1;
    }

    std::vector<int> solution = solver.solve(task);
    double total_value = task.estimate(solution);

    std::cout << "\n========================================" << std::endl;
    std::cout << "GENETIC ALGORITHM SOLUTION" << std::endl;
    std::cout << "Total value: " << total_value << std::endl;
    std::cout << "========================================" << std::endl;

    return 0;
}
