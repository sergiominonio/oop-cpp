#include <iostream>
#include <iomanip>
#include <list>
#include <unordered_map>
#include <vector>
#include <string>
#include <utility>
#include <optional>
#include <cmath>
#include <cassert>
#include <clocale>

// Константи правил R1–R5
constexpr int MIN_CACHE_CAPACITY = 1;
constexpr int MAX_CACHE_CAPACITY = 100;
constexpr double PERCENT_MULTIPLIER = 100.0;

// Структура LRU-кешу зі зв'язаними контейнерами (containers.md)
struct LruCache {
    using Entry = std::pair<std::string, int>;
    using ListIterator = std::list<Entry>::iterator;

    std::size_t capacity = 0;
    std::list<Entry> items;
    std::unordered_map<std::string, ListIterator> index;
    long long hits = 0;
    long long misses = 0;
};

// Прототипи всіх функцій варіанта 12 вгорі файлу
bool isValidCapacity(int capacity);
bool create(LruCache& cache, int capacity);
std::optional<int> get(LruCache& cache, const std::string& key);
bool put(LruCache& cache, const std::string& key, int value);
bool erase(LruCache& cache, const std::string& key);
std::vector<std::string> keysByRecency(const LruCache& cache);
double hitRate(const LruCache& cache);
void printCache(const LruCache& cache);
bool isCacheConsistent(const LruCache& cache);
void runTests();

int main() {
    setlocale(LC_ALL, "");

    // 1. Запуск модульних тестів для всіх рядків підсумкової таблиці
    runTests();
    std::cout << "Усі модульні тести (assert) успішно пройдено.\n\n";

    // 2. Сценарій 1: коректна робота LRU-кешу (додавання, звернення, витіснення, видалення)
    std::cout << "=== Сценарій 1: Коректна робота LRU-кешу (місткість 3) ===\n";
    LruCache cache;
    if (create(cache, 3)) {
        put(cache, "user:101", 500);
        put(cache, "user:102", 750);
        put(cache, "user:103", 920);

        // Звернення до "user:101" піднімає його на початок списку
        auto val = get(cache, "user:101");
        if (val.has_value()) {
            std::cout << "Прочитано user:101 = " << *val << " (переміщено на початок).\n";
        }
        get(cache, "user:999"); // Промах

        // Додавання нового запису при повному кеші витісняє найдавніший ("user:102")
        put(cache, "user:104", 1100);
        std::cout << "Після додавання user:104 (найдавніший user:102 витіснено):\n";
        printCache(cache);

        // Явне видалення ключа
        if (erase(cache, "user:103")) {
            std::cout << "\nПісля видалення ключа user:103:\n";
            printCache(cache);
        }
    }

    // 3. Сценарій 2: некоректні дані (неприпустима місткість, порожній ключ, неініціалізований кеш)
    std::cout << "\n=== Сценарій 2: Некоректні дані ===\n";
    LruCache bad_cache;
    if (!create(bad_cache, 0)) {
        std::cout << "[Помилка R1] Відхилено створення кешу з місткістю 0 (дозволено 1..100).\n";
    }
    if (!create(bad_cache, 105)) {
        std::cout << "[Помилка R1] Відхилено створення кешу з місткістю 105 (дозволено 1..100).\n";
    }
    if (!put(bad_cache, "key", 1)) {
        std::cout << "[Помилка R3] Заборонено запис у неініціалізований кеш.\n";
    }
    if (!put(cache, "", 42)) {
        std::cout << "[Помилка R3] Відхилено запис із порожнім ключем.\n";
    }
    if (!erase(cache, "non_existent")) {
        std::cout << "[Контроль R4] Видалення відсутнього ключа повернуло false.\n";
    }

    return 0;
}

// Допоміжна перевірка діапазону місткості (1..100)
bool isValidCapacity(int capacity) {
    return capacity >= MIN_CACHE_CAPACITY && capacity <= MAX_CACHE_CAPACITY;
}

// R1. Створення кешу з місткістю 1–100
bool create(LruCache& cache, int capacity) {
    cache.items.clear();
    cache.index.clear();
    cache.hits = 0;
    cache.misses = 0;

    if (!isValidCapacity(capacity)) {
        cache.capacity = 0;
        return false;
    }

    cache.capacity = static_cast<std::size_t>(capacity);
    return true;
}

// R2. Пошук запису за ключем, переміщення на початок (splice) та підрахунок hits/misses
std::optional<int> get(LruCache& cache, const std::string& key) {
    if (cache.capacity == 0 || key.empty()) {
        ++cache.misses;
        return std::nullopt;
    }

    auto map_it = cache.index.find(key);
    if (map_it == cache.index.end()) {
        ++cache.misses;
        return std::nullopt;
    }

    // Переміщуємо знайдений вузол на початок списку без інвалідації ітератора
    cache.items.splice(cache.items.begin(), cache.items, map_it->second);
    ++cache.hits;
    return map_it->second->second;
}

// R3. Додавання або оновлення запису на початок із витісненням найдавнішого при переповненні
bool put(LruCache& cache, const std::string& key, int value) {
    if (cache.capacity == 0 || key.empty()) {
        return false;
    }

    auto map_it = cache.index.find(key);
    if (map_it != cache.index.end()) {
        // Ключ уже існує: оновлюємо значення та переносимо вузол на початок
        map_it->second->second = value;
        cache.items.splice(cache.items.begin(), cache.items, map_it->second);
        return true;
    }

    // Якщо кеш заповнений, видаляємо найдавніший елемент з кінця списку та зі словника
    if (cache.items.size() >= cache.capacity) {
        if (!cache.items.empty()) {
            std::string oldest_key = cache.items.back().first;
            cache.index.erase(oldest_key);
            cache.items.pop_back();
        }
    }

    cache.items.emplace_front(key, value);
    cache.index[key] = cache.items.begin();
    return true;
}

// R4. Видалення запису з обох контейнерів за ключем
bool erase(LruCache& cache, const std::string& key) {
    if (cache.capacity == 0 || key.empty()) {
        return false;
    }

    auto map_it = cache.index.find(key);
    if (map_it == cache.index.end()) {
        return false;
    }

    auto list_it = map_it->second;
    cache.index.erase(map_it);
    cache.items.erase(list_it);
    return true;
}

// R5 (частина 1). Перелік ключів від найновішого до найдавнішого
std::vector<std::string> keysByRecency(const LruCache& cache) {
    std::vector<std::string> keys;
    keys.reserve(cache.items.size());
    for (const auto& entry : cache.items) {
        keys.push_back(entry.first);
    }
    return keys;
}

// R5 (частина 2). Частка влучань у відсотках
double hitRate(const LruCache& cache) {
    long long total_requests = cache.hits + cache.misses;
    if (total_requests == 0) {
        return 0.0;
    }
    return (static_cast<double>(cache.hits) / static_cast<double>(total_requests)) * PERCENT_MULTIPLIER;
}

// Виведення поточного стану кешу
void printCache(const LruCache& cache) {
    if (cache.capacity == 0) {
        std::cout << "[Помилка] Кеш не ініціалізовано.\n";
        return;
    }

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "Місткість: " << cache.capacity
        << " | Зайнято: " << cache.items.size()
        << " | Влучань: " << cache.hits
        << " | Промахів: " << cache.misses
        << " | Частка влучань: " << hitRate(cache) << "%\n";

    std::cout << "Записи (від найновішого до найдавнішого): [";
    bool first = true;
    for (const auto& entry : cache.items) {
        if (!first) {
            std::cout << ", ";
        }
        std::cout << entry.first << "=" << entry.second;
        first = false;
    }
    std::cout << "]\n";
}

// Перевірка повної узгодженості std::list та std::unordered_map
bool isCacheConsistent(const LruCache& cache) {
    if (cache.items.size() != cache.index.size() || cache.items.size() > cache.capacity) {
        return false;
    }
    for (auto it = cache.items.begin(); it != cache.items.end(); ++it) {
        auto map_it = cache.index.find(it->first);
        if (map_it == cache.index.end() || map_it->second != it) {
            return false;
        }
    }
    return true;
}

// Перевірка всіх рядків таблиці тестів через assert
void runTests() {
    const double EPS = 1e-4;

    // Тест 1: межі місткості [1..100] при створенні (R1)
    LruCache c_bounds;
    assert(!create(c_bounds, 0));
    assert(!create(c_bounds, -5));
    assert(!create(c_bounds, 101));
    assert(create(c_bounds, 1) && c_bounds.capacity == 1 && isCacheConsistent(c_bounds));
    assert(create(c_bounds, 100) && c_bounds.capacity == 100 && isCacheConsistent(c_bounds));

    // Тест 2: порожній кеш після створення (R2, R4, R5)
    LruCache cache;
    assert(create(cache, 3));
    assert(!get(cache, "a").has_value());
    assert(cache.hits == 0 && cache.misses == 1);
    assert(!erase(cache, "a"));
    assert(keysByRecency(cache).empty());
    assert(std::abs(hitRate(cache) - 0.0) < EPS);
    assert(isCacheConsistent(cache));

    // Тест 3: додавання трьох записів та порядок свіжості (R3, R5)
    assert(put(cache, "k1", 10));
    assert(put(cache, "k2", 20));
    assert(put(cache, "k3", 30));
    assert((keysByRecency(cache) == std::vector<std::string>{"k3", "k2", "k1"}));
    assert(isCacheConsistent(cache));

    // Тест 4: читання get зі зсувом splice та розрахунок hitRate (R2, R5)
    auto v1 = get(cache, "k1");
    assert(v1.has_value() && *v1 == 10);
    assert(!get(cache, "missing").has_value());
    assert((keysByRecency(cache) == std::vector<std::string>{"k1", "k3", "k2"}));
    assert(cache.hits == 1 && cache.misses == 2);
    assert(std::abs(hitRate(cache) - (100.0 / 3.0)) < EPS);
    assert(isCacheConsistent(cache));

    // Тест 5: оновлення наявного ключа без витіснення при повному кеші (R3)
    assert(put(cache, "k2", 25));
    assert(cache.items.size() == 3);
    assert((keysByRecency(cache) == std::vector<std::string>{"k2", "k1", "k3"}));
    auto v2 = get(cache, "k2");
    assert(v2.has_value() && *v2 == 25);
    assert(isCacheConsistent(cache));

    // Тест 6: витіснення найдавнішого запису ("k3") при переповненні (R3)
    assert(put(cache, "k4", 40));
    assert(cache.items.size() == 3);
    assert((keysByRecency(cache) == std::vector<std::string>{"k4", "k2", "k1"}));
    assert(!get(cache, "k3").has_value());
    assert(isCacheConsistent(cache));

    // Тест 7: видалення за ключем erase з обох контейнерів (R4)
    assert(erase(cache, "k2"));
    assert(!erase(cache, "k2"));
    assert(cache.items.size() == 2);
    assert((keysByRecency(cache) == std::vector<std::string>{"k4", "k1"}));
    assert(isCacheConsistent(cache));

    // Тест 8: гранична місткість capacity = 1 (R1, R3)
    LruCache single;
    assert(create(single, 1));
    assert(put(single, "only", 1));
    assert(put(single, "next", 2));
    assert(single.items.size() == 1);
    assert((keysByRecency(single) == std::vector<std::string>{"next"}));
    assert(!get(single, "only").has_value());
    auto v_next = get(single, "next");
    assert(v_next.has_value() && *v_next == 2);
    assert(isCacheConsistent(single));
}
