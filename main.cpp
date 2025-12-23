#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include <vector>
#include <fstream>
#include <string>
#include <iomanip>
#include <Windows.h>
#include <algorithm>
#include <random>
#include <ctime>
#include <sstream>

using namespace std;

const int inf = 1000000000;

class BellmanFord {
private:
    int vertices;
    vector<vector<int>> graph;
    vector<int> distance;
    vector<int> predecessor;
    int source;
    bool isDirected;
    bool hasNegativeCycleFlag;
    vector<bool> affectedByCycle;

public:
    BellmanFord(int v, bool directed = true) : vertices(v), graph(v, vector<int>(v, inf)),
        distance(v, inf), predecessor(v, -1), source(0), isDirected(directed),
        hasNegativeCycleFlag(false), affectedByCycle(v, false) {
        for (int i = 0; i < v; i++) {
            graph[i][i] = 0;
        }
    }

    BellmanFord(const string& filename) {
        ifstream file(filename);
        if (!file.is_open()) {
            throw runtime_error("Не удалось открыть файл");
        }

        string line;
        getline(file, line);
        if (line.find("Количество вершин:") != string::npos) {
            size_t pos = line.find(":");
            vertices = stoi(line.substr(pos + 1));
        }
        else {
            vertices = stoi(line);
        }

        graph = vector<vector<int>>(vertices, vector<int>(vertices, inf));
        distance = vector<int>(vertices, inf);
        predecessor = vector<int>(vertices, -1);
        source = 0;
        isDirected = true;
        hasNegativeCycleFlag = false;
        affectedByCycle = vector<bool>(vertices, false);

        while (getline(file, line) && line.find("Матрица смежности:") == string::npos) {
        }

        for (int i = 0; i < vertices; i++) {
            if (!getline(file, line)) break;

            stringstream ss(line);
            for (int j = 0; j < vertices; j++) {
                string val;
                ss >> val;
                if (val == "inf" || val == "INF" || val == "-") {
                    graph[i][j] = inf;
                }
                else {
                    graph[i][j] = stoi(val);
                }
            }
        }

        file.close();
    }

    void addEdge(int u, int v, int weight) {
        graph[u][v] = weight;
        if (!isDirected && u != v) {
            graph[v][u] = weight;
        }
    }

    void generateRandomGraph(int minWeight = -10, int maxWeight = 20) {
        random_device rd;
        mt19937 gen(rd());
        uniform_int_distribution<> weightDist(minWeight, maxWeight);
        uniform_int_distribution<> probDist(0, 100);

        const int densityPercent = 40;

        for (int u = 0; u < vertices; u++) {
            for (int v = 0; v < vertices; v++) {
                if (u == v) {
                    graph[u][v] = 0;
                }
                else {
                    if (isDirected) {
                        if (probDist(gen) <= densityPercent) {
                            graph[u][v] = weightDist(gen);
                        }
                        else {
                            graph[u][v] = inf;
                        }
                    }
                    else {
                        if (u < v) {
                            if (probDist(gen) <= densityPercent) {
                                int weight = weightDist(gen);
                                graph[u][v] = weight;
                                graph[v][u] = weight;
                            }
                            else {
                                graph[u][v] = inf;
                                graph[v][u] = inf;
                            }
                        }
                    }
                }
            }
        }
    }

    bool execute(int start) {
        source = start;
        fill(distance.begin(), distance.end(), inf);
        fill(predecessor.begin(), predecessor.end(), -1);
        fill(affectedByCycle.begin(), affectedByCycle.end(), false);
        distance[start] = 0;
        hasNegativeCycleFlag = false;

        for (int i = 0; i < vertices - 1; i++) {
            bool changed = false;
            for (int u = 0; u < vertices; u++) {
                for (int v = 0; v < vertices; v++) {
                    if (graph[u][v] != inf && distance[u] != inf &&
                        distance[u] + graph[u][v] < distance[v]) {
                        distance[v] = distance[u] + graph[u][v];
                        predecessor[v] = u;
                        changed = true;
                    }
                }
            }
            if (!changed) break;
        }

        hasNegativeCycleFlag = false;
        vector<int> check_dist = distance;

        for (int u = 0; u < vertices; u++) {
            for (int v = 0; v < vertices; v++) {
                if (graph[u][v] != inf && check_dist[u] != inf &&
                    check_dist[u] + graph[u][v] < check_dist[v]) {
                    affectedByCycle[v] = true;
                    hasNegativeCycleFlag = true;
                    check_dist[v] = check_dist[u] + graph[u][v];
                }
            }
        }

        if (hasNegativeCycleFlag) {
            vector<int> temp_dist(vertices, inf);
            vector<int> temp_pred(vertices, -1);
            temp_dist[source] = 0;

            for (int i = 0; i < vertices - 1; i++) {
                bool changed = false;

                vector<vector<bool>> reachable(vertices, vector<bool>(vertices, false));

                for (int u = 0; u < vertices; u++) {
                    if (temp_dist[u] == inf) continue;

                    for (int v = 0; v < vertices; v++) {
                        if (graph[u][v] != inf && temp_dist[u] != inf &&
                            temp_dist[u] + graph[u][v] < temp_dist[v]) {

                            bool createsCycle = false;

                            int current = u;
                            while (current != -1) {
                                if (current == v) {
                                    createsCycle = true;
                                    break;
                                }
                                current = temp_pred[current];
                            }

                            if (!createsCycle) {
                                temp_dist[v] = temp_dist[u] + graph[u][v];
                                temp_pred[v] = u;
                                changed = true;
                            }
                        }
                    }
                }

                if (!changed) break;
            }

            distance = temp_dist;
            predecessor = temp_pred;

            for (int k = 0; k < vertices; k++) {
                for (int u = 0; u < vertices; u++) {
                    if (affectedByCycle[u]) {
                        for (int v = 0; v < vertices; v++) {
                            if (graph[u][v] != inf) {
                                affectedByCycle[v] = true;
                            }
                        }
                    }
                }
            }
        }

        return true;
    }

    vector<int> getPath(int target) {
        vector<int> path;

        if (target == source) {
            path.push_back(source);
            return path;
        }

        if (distance[target] == inf) {
            return path;
        }

        vector<bool> visited(vertices, false);
        int current = target;

        while (current != -1 && !visited[current]) {
            path.push_back(current);
            visited[current] = true;

            if (current == source) {
                reverse(path.begin(), path.end());
                return path;
            }

            current = predecessor[current];
        }

        reverse(path.begin(), path.end());

        if (!path.empty() && path[0] == source) {
            return path;
        }

        return vector<int>();
    }

    int getDistance(int v) {
        return distance[v];
    }

    bool hasNegativeCycle() const {
        return hasNegativeCycleFlag;
    }

    void printGraph() {
        cout << "\nМатрица смежности графа (" << vertices << " вершин):\n";
        cout << "Тип графа: " << (isDirected ? "Ориентированный" : "Неориентированный") << "\n";
        cout << "     ";
        for (int i = 0; i < vertices; i++) {
            cout << setw(4) << i << " ";
        }
        cout << "\n";

        for (int i = 0; i < vertices; i++) {
            cout << setw(4) << i << " ";
            for (int j = 0; j < vertices; j++) {
                if (i == j) {
                    cout << setw(4) << "-" << " ";
                }
                else if (graph[i][j] == inf) {
                    cout << setw(4) << "-" << " ";
                }
                else {
                    cout << setw(4) << graph[i][j] << " ";
                }
            }
            cout << "\n";
        }
    }

    void printResults() {
        cout << "\nРезультаты алгоритма Форда-Беллмана:\n";
        cout << "Тип графа: " << (isDirected ? "Ориентированный" : "Неориентированный") << "\n";
        cout << "Стартовая вершина: " << source << "\n";

        if (hasNegativeCycleFlag) {
            cout << "Обнаружен отрицательный цикл, для вершин в отрицательном цикле показано последнее вычисленное расстояние\n";
        }

        cout << "-------------------------------------------------\n";
        cout << "Вершина | Расстояние  | Путь и примечания\n";
        cout << "-------------------------------------------------\n";

        for (int i = 0; i < vertices; i++) {
            cout << setw(7) << i << " | ";

            if (i == source) {
                cout << setw(11) << "0";
            }
            else if (distance[i] == inf) {
                cout << setw(11) << "inf";
            }
            else if (affectedByCycle[i]) {
                cout << setw(5) << distance[i] << " (цикл)";
            }
            else {
                cout << setw(11) << distance[i];
            }

            cout << " | ";

            if (i == source) {
                cout << source << " (начальная вершина)";
            }
            else if (distance[i] == inf) {
                cout << "Недостижима из вершины " << source;
            }
            else {
                vector<int> path = getPath(i);
                if (path.empty() || (!path.empty() && path[0] != source)) {
                    if (affectedByCycle[i]) {
                        cout << "Достижима через отрицательный цикл (путь бесконечен)";
                    }
                    else {
                        cout << "Ошибка построения пути";
                    }
                }
                else {
                    for (size_t j = 0; j < path.size(); j++) {
                        cout << path[j];
                        if (j != path.size() - 1) {
                            cout << " -> ";
                        }
                    }

                    if (affectedByCycle[i]) {
                        cout << " -> ... (отрицательный цикл)";
                    }
                }
            }
            cout << "\n";
        }
    }

    void saveToFile(const string& filename) {
        ofstream file(filename);
        if (!file.is_open()) {
            cout << "Ошибка открытия файла для записи.\n";
            return;
        }

        file << "-----------------------------------------\n";
        file << "Файл графа для алгоритма Форда-Беллмана\n";
        file << "-----------------------------------------\n";

        file << "Количество вершин: " << vertices << "\n";
        file << "Тип графа: " << (isDirected ? "Ориентированный" : "Неориентированный") << "\n";
        file << "Стартовая вершина: " << source << "\n";

        if (hasNegativeCycleFlag) {
            file << "Обнаружен отрицательный цикл!\n";
        }

        file << "\nМатрица смежности:\n";
        for (int i = 0; i < vertices; i++) {
            for (int j = 0; j < vertices; j++) {
                if (i == j) {
                    file << "- ";
                }
                else if (graph[i][j] == inf) {
                    file << "- ";
                }
                else {
                    file << graph[i][j] << " ";
                }
            }
            file << "\n";
        }

        file << "\n\nРезультаты:\n";
        file << "-----------------------------------------\n";
        file << "Вершина | Расстояние  | Путь и примечания\n";
        file << "-----------------------------------------\n";

        for (int i = 0; i < vertices; i++) {
            file << setw(7) << i << " | ";

            if (i == source) {
                file << setw(11) << "0";
            }
            else if (distance[i] == inf) {
                file << setw(11) << "inf";
            }
            else if (affectedByCycle[i]) {
                file << setw(5) << distance[i] << " (цикл)";
            }
            else {
                file << setw(11) << distance[i];
            }

            file << " | ";

            if (i == source) {
                file << source << " (начальная вершина)";
            }
            else if (distance[i] == inf) {
                file << "Недостижима из вершины " << source;
            }
            else {
                vector<int> path = getPath(i);
                bool first = true;
                for (size_t j = 0; j < path.size(); j++) {
                    if (!first) file << " -> ";
                    first = false;

                    if (path[j] == -999) {
                        file << "... (отрицательный цикл)";
                    }
                    else {
                        file << path[j];
                    }
                }

                if (affectedByCycle[i]) {
                    bool hasCycleMarker = false;
                    for (size_t j = 0; j < path.size(); j++) {
                        if (path[j] == -999) {
                            hasCycleMarker = true;
                            break;
                        }
                    }

                    if (!hasCycleMarker) {
                        file << " -> ... (отрицательный цикл)";
                    }
                }
            }
            file << "\n";
        }
        file.close();
        cout << "\nРезультаты сохранены в файл: " << filename << "\n";
    }

    void saveMatrixToFile(const string& filename) {
        ofstream file(filename);
        if (!file.is_open()) {
            cout << "Ошибка открытия файла для записи.\n";
            return;
        }

        file << vertices << "\n";

        for (int i = 0; i < vertices; i++) {
            for (int j = 0; j < vertices; j++) {
                if (i == j) {
                    file << "-";
                }
                else if (graph[i][j] == inf) {
                    file << "-";
                }
                else {
                    file << graph[i][j];
                }
                if (j != vertices - 1) {
                    file << " ";
                }
            }
            file << "\n";
        }

        file.close();
        cout << "\nМатрица графа сохранена в файл: " << filename << "\n";
    }

    bool loadFromFile(const string& filename) {
        ifstream file(filename);
        if (!file.is_open()) {
            cout << "Ошибка открытия файла для чтения.\n";
            return false;
        }

        string line;
        if (!getline(file, line)) {
            cout << "Ошибка чтения файла.\n";
            return false;
        }

        int newVertices = stoi(line);
        vertices = newVertices;

        graph = vector<vector<int>>(vertices, vector<int>(vertices, inf));
        distance = vector<int>(vertices, inf);
        predecessor = vector<int>(vertices, -1);
        hasNegativeCycleFlag = false;
        affectedByCycle = vector<bool>(vertices, false);

        for (int i = 0; i < vertices; i++) {
            if (!getline(file, line)) {
                cout << "Ошибка чтения строки матрицы.\n";
                return false;
            }

            stringstream ss(line);
            for (int j = 0; j < vertices; j++) {
                string val;
                ss >> val;
                if (val == "inf" || val == "INF" || val == "-") {
                    graph[i][j] = inf;
                }
                else {
                    graph[i][j] = stoi(val);
                }
            }
        }

        for (int i = 0; i < vertices; i++) {
            graph[i][i] = 0;
        }

        file.close();
        return true;
    }

    int getVertices() const {
        return vertices;
    }

    bool getIsDirected() const {
        return isDirected;
    }

    void setIsDirected(bool directed) {
        isDirected = directed;
    }
};

int safeInputInt(const string& prompt, int minVal = -1000000, int maxVal = 1000000) {
    int value;
    while (true) {
        cout << prompt;
        cin >> value;
        if (cin.fail() || value < minVal || value > maxVal) {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "Ошибка ввода. Введите целое число";
            if (minVal != -1000000 || maxVal != 1000000) {
                cout << " от " << minVal << " до " << maxVal;
            }
            cout << ".\n";
        }
        else {
            cin.ignore(10000, '\n');
            return value;
        }
    }
}

bool safeInputBool(const string& prompt) {
    char choice;
    while (true) {
        cout << prompt;
        cin >> choice;
        cin.ignore(10000, '\n');

        if (choice == 'д' || choice == 'Д' || choice == 'y' || choice == 'Y' || choice == '1') {
            return true;
        }
        else if (choice == 'н' || choice == 'Н' || choice == 'n' || choice == 'N' || choice == '0') {
            return false;
        }
        else {
            cout << "Ошибка ввода. Введите 'д' или 'н' (y/n): ";
        }
    }
}

void displayMenu() {
    cout << "-------------------------------------------------\n";
    cout << "   АЛГОРИТМ ФОРДА-БЕЛЛМАНА\n";
    cout << "-------------------------------------------------\n";
    cout << "1. Ввести граф вручную\n";
    cout << "2. Сгенерировать случайный граф\n";
    cout << "3. Загрузить граф из файла\n";
    cout << "4. Показать текущий граф\n";
    cout << "5. Выполнить алгоритм\n";
    cout << "6. Сохранить граф в файл\n";
    cout << "7. Сохранить результаты в файл\n";
    cout << "8. Выход\n";
    cout << "\n";
    cout << "Выберите опцию (1-8): ";
}

int main() {
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);

    BellmanFord* bf = nullptr;
    int choice;
    bool graphCreated = false;
    bool algorithmExecuted = false;

    do {
        displayMenu();
        choice = safeInputInt("", 1, 8);

        switch (choice) {
        case 1: {
            int vertices = safeInputInt("Введите количество вершин в графе (1-100): ", 1, 100);

            cout << "\nВыберите тип графа:\n";
            cout << "1. Ориентированный (направленный)\n";
            cout << "2. Неориентированный (ненаправленный)\n";

            int graphType;
            do {
                graphType = safeInputInt("Выберите (1 или 2): ", 1, 2);
            } while (graphType != 1 && graphType != 2);

            bool isDirected = (graphType == 1);

            delete bf;
            bf = new BellmanFord(vertices, isDirected);
            graphCreated = true;
            algorithmExecuted = false;

            cout << "\nВведите рёбра графа.\n";
            cout << "Для завершения ввода введите -1.\n";

            while (true) {
                int u = safeInputInt("\nНачальная вершина (0-" + to_string(vertices - 1) + ", -1 для завершения): ", -1, vertices - 1);
                if (u == -1) break;

                int v = safeInputInt("Конечная вершина (0-" + to_string(vertices - 1) + "): ", 0, vertices - 1);
                int weight = safeInputInt("Вес ребра (целое число): ");

                bf->addEdge(u, v, weight);
                cout << "Ребро " << u;
                if (isDirected) {
                    cout << " -> ";
                }
                else {
                    cout << " <-> ";
                }
                cout << v << " с весом " << weight << " добавлено.\n";
            }

            cout << "\nГраф создан.\n";
            break;
        }

        case 2: {
            int vertices = safeInputInt("Введите количество вершин для случайного графа (1-100): ", 1, 100);

            cout << "\nВыберите тип графа:\n";
            cout << "1. Ориентированный (направленный)\n";
            cout << "2. Неориентированный (ненаправленный)\n";

            int graphType;
            do {
                graphType = safeInputInt("Выберите (1 или 2): ", 1, 2);
            } while (graphType != 1 && graphType != 2);

            bool isDirected = (graphType == 1);

            int minWeight = safeInputInt("Введите минимальный вес ребра: ", -1000, 1000);
            int maxWeight = safeInputInt("Введите максимальный вес ребра: ", minWeight, 1000);

            delete bf;
            bf = new BellmanFord(vertices, isDirected);

            bf->generateRandomGraph(minWeight, maxWeight);

            graphCreated = true;
            algorithmExecuted = false;

            cout << "\nСлучайный граф сгенерирован.\n";
            cout << "Тип графа: " << (isDirected ? "Ориентированный" : "Неориентированный") << "\n";
            cout << "Плотность графа: 40%\n";
            break;
        }

        case 3: {
            string filename;
            cout << "\nВведите имя файла для загрузки: ";
            getline(cin, filename);

            if (filename.empty()) {
                cout << "Имя файла не может быть пустым.\n";
                break;
            }

            try {
                delete bf;
                BellmanFord* temp = new BellmanFord(1, true);

                if (temp->loadFromFile(filename)) {
                    bf = temp;
                    graphCreated = true;
                    algorithmExecuted = false;
                    cout << "\nГраф успешно загружен из файла: " << filename << "\n";
                    cout << "Количество вершин: " << bf->getVertices() << "\n";
                }
                else {
                    delete temp;
                    bf = nullptr;
                    graphCreated = false;
                    cout << "\nОшибка при загрузке файла.\n";
                }
            }
            catch (const exception& e) {
                cout << "\nОшибка при загрузке файла: " << e.what() << "\n";
                delete bf;
                bf = nullptr;
                graphCreated = false;
            }
            break;
        }

        case 4: {
            if (!graphCreated) {
                cout << "\nГраф еще не создан.\n";
            }
            else {
                bf->printGraph();
            }
            break;
        }

        case 5: {
            if (!graphCreated) {
                cout << "\nГраф еще не создан.\n";
                break;
            }

            int startVertex = safeInputInt("Введите стартовую вершину (0-" + to_string(bf->getVertices() - 1) + "): ", 0, bf->getVertices() - 1);

            cout << "\nВыполнение алгоритма Форда-Беллмана.\n";
            bool success = bf->execute(startVertex);

            if (success) {
                cout << "Алгоритм выполнен.\n";
                bf->printResults();
                algorithmExecuted = true;
            }
            break;
        }

        case 6: {
            if (!graphCreated) {
                cout << "\nГраф еще не создан.\n";
                break;
            }

            string filename;
            cout << "\nВведите имя файла для сохранения графа (формат .txt): ";
            getline(cin, filename);

            if (filename.empty()) {
                filename = "graph.txt";
            }

            bf->saveMatrixToFile(filename);
            break;
        }

        case 7: {
            if (!graphCreated) {
                cout << "\nГраф еще не создан.\n";
                break;
            }

            if (!algorithmExecuted) {
                cout << "\nАлгоритм еще не выполнен, сначала выполните алгоритм.\n";
                break;
            }

            string filename;
            cout << "\nВведите имя файла для сохранения результатов (формат .txt): ";
            getline(cin, filename);

            if (filename.empty()) {
                filename = "bellman_ford_results.txt";
            }

            bf->saveToFile(filename);
            break;
        }

        case 8: {
            cout << "\nВыход из программы.\n";
            break;
        }

        default:
            cout << "\nНеверный выбор, попробуйте снова.\n";
        }

    } while (choice != 8);

    delete bf;
    return 0;
}
