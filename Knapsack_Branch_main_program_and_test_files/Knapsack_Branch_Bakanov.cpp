/*
Задача дискретной оптимизации

Автор: Баканов И. П. ФКИ 202
Версия от: 29.03.26
*/

#include <iostream>
#include <vector>
#include <fstream>
#include <algorithm>
#include <cmath>
#include <string>
#include <numeric>
#include <queue>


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
        return (total_weight <= capacity) ? total_value : 0;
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
        return sol;
    }

    int get_n() const { return n; }
    int get_capacity() const { return capacity; }
    const std::vector<Item>& get_items() const { return items; }
};

// Узел дерева для метода ветвей и границ
struct Node {
    int level;              // Текущий индекс предмета
    int profit;             // Текущая ценность
    int weight;             // Текущий вес
    double bound;           // Верхняя граница
    std::vector<int> sol;   // Текущий набор предметов
};

class BranchAndBoundSolver {
private:
    struct InternalItem {
        int id;
        int value;
        int weight;
        double ratio;
    };
    
    // оценка сверху: добираем дробной частью максимальной удельной ценности
    double calculate_bound(const Node& u, int n, int W, const std::vector<InternalItem>& items) {
        if (u.weight >= W) return 0;

        double profit_bound = (double)u.profit;
        int j = u.level + 1;
        int totweight = u.weight;

        while ((j < n) && (totweight + items[j].weight <= W)) {
            totweight += items[j].weight;
            profit_bound += items[j].value;
            j++;
        }

        if (j < n) {
            profit_bound += (double)(W - totweight) * items[j].ratio;
        }

        return profit_bound;
    }

public:
    std::vector<int> solve(const Knapsack& task) {
        int n = task.get_n();
        int W = task.get_capacity();
        const std::vector<Item>& raw_items = task.get_items();

        // Подготовка данных для сортировки
        std::vector<InternalItem> items(n);
        for (int i = 0; i < n; ++i) {
            items[i] = { i, raw_items[i].value, raw_items[i].weight, (double)raw_items[i].value / raw_items[i].weight };
        }

        // Сортировка по удельной ценности
        std::sort(items.begin(), items.end(), [](const InternalItem& a, const InternalItem& b) {
            return a.ratio > b.ratio;
        });

        // Очередь с приоритетом (выбираем узел с лучшей границей)
        auto cmp = [](const Node& a, const Node& b) { return a.bound < b.bound; };
        std::priority_queue<Node, std::vector<Node>, decltype(cmp)> pq(cmp);

        Node u, v;
        u.level = -1;
        u.profit = u.weight = 0;
        u.sol.assign(n, 0);
        u.bound = calculate_bound(u, n, W, items);
        pq.push(u);

        int maxProfit = 0;
        std::vector<int> best_sol(n, 0);

        while (!pq.empty()) {
            u = pq.top();
            pq.pop();

            // Если потенциал ветки меньше уже найденного максимума - игнорируем
            if (u.bound <= maxProfit || u.level == n - 1) continue;

            v.level = u.level + 1;

            // ВЕТКА 1: Берем предмет
            v.weight = u.weight + items[v.level].weight;
            v.profit = u.profit + items[v.level].value;
            v.sol = u.sol;
            v.sol[items[v.level].id] = 1;

            if (v.weight <= W) {
                if (v.profit > maxProfit) {
                    maxProfit = v.profit;
                    best_sol = v.sol;
                }
                v.bound = calculate_bound(v, n, W, items);
                if (v.bound > maxProfit) pq.push(v);
            }

            // ВЕТКА 2: Не берем предмет
            v.weight = u.weight;
            v.profit = u.profit;
            v.sol = u.sol;
            v.sol[items[v.level].id] = 0;
            v.bound = calculate_bound(v, n, W, items);

            if (v.bound > maxProfit) pq.push(v);
        }

        return best_sol;
    }
};

int main() {
    Knapsack task;
    BranchAndBoundSolver solver;

    if (!task.load_data("KS_test_50.txt")) {
        std::cerr << "Ошибка при загрузке файла" << std::endl;
        return 1;
    }

    std::vector<int> solution = solver.solve(task);
    double total_value = task.estimate(solution);

    std::cout << "\n========================================" << std::endl;
    std::cout << "BRANCH AND BOUND SOLUTION" << std::endl;
    std::cout << "Total value: " << total_value << std::endl;
    std::cout << "========================================" << std::endl;

    return 0;
}

