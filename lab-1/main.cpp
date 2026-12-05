#include <iostream>
#include <fstream>
#include <string>
#include <sstream>
#include <random>
#include <algorithm>
#include <iomanip>
#include <cstdio>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

// Правитель Египта - клон игры Хаммурапи.
const char* SAVE_FILE = "save.txt";
constexpr int YEARS = 10;
constexpr int FOOD_PER_PERSON = 20;
constexpr int ACRES_PER_PERSON = 10;
constexpr double SEED_PER_ACRE = 0.5;

struct GameState {
    int year = 1;
    int population = 100;
    double wheat = 2800; //бушели пшеницы
    int land = 1000;
    int landPrice = 0;

    // Результаты предыдущего года для доклада советника.
    int starved = 0; // Количество умерших от голода
    int arrived = 0; // Количество прибывших в город
    int yield = 0; // Урожайность (бушели на акр)
    int harvest = 0; // Собранный урожай (бушели)
    int rats = 0; // Количество сожранных крысами бушелей
    bool plague = false; // Наличие чумы

    // Сумма годовых процентов умерших от голода для итоговой оценки.
    double starvationPercentSum = 0;
};

int randomInt(int low, int high) {
    static std::mt19937 generator(std::random_device{}()); // mt19937 генератор. random_device{}() случайное значение обычно от ОС
    return std::uniform_int_distribution<int>(low, high)(generator); //распределение чисел от low до high
}

// Читает целое число в заданных пределах. false означает конец ввода.
// Некорректный ввод не изменяет состояние игры.
bool readNumber(const std::string& prompt, int low, int high, int& value) {
    while (true) {
        std::cout << prompt;
        std::string line;
        if (!std::getline(std::cin, line)) {
            return false;
        }
        std::istringstream input(line); // Создаем поток из строки
        int number;
        char extra; // Проверка на лишние символы после числа 12abc
        if ((input >> number) && !(input >> extra)
                && number >= low && number <= high) {
            value = number;
            return true;
        }
        // Не раскрываем скрытые коэффициенты экономической модели.
        std::cout << "О, повелитель, это недопустимое количество! "
                     "Введите подходящее целое число.\n";
    }
}

bool saveGame(const GameState& game) {
    std::ofstream file(SAVE_FILE); //Поток записи в файл, по умолячанию std::ios::trunc, обрезает файл до нуля
    if (!file) return false; // Не удалось открыть файл для записи
    file << std::setprecision(17) // Точность до 17 знаков
         << game.year << ' ' << game.population << ' ' << game.wheat << ' '
         << game.land << ' ' << game.landPrice << '\n'
         << game.starved << ' ' << game.arrived << ' ' << game.yield << ' '
         << game.harvest << ' ' << game.rats << ' ' << game.plague << '\n'
         << game.starvationPercentSum << '\n';
    file.close(); // Вызовет запись данных в файл и закроет поток
    return !file.fail(); // Проверка на ошибки записи
}

bool loadGame(GameState& game) {
    std::ifstream file(SAVE_FILE); //Поток чтения из файла
    GameState saved;
    if (!(file >> saved.year >> saved.population >> saved.wheat // Читаем поля
          >> saved.land >> saved.landPrice >> saved.starved >> saved.arrived
          >> saved.yield >> saved.harvest >> saved.rats >> saved.plague
          >> saved.starvationPercentSum)) {
        return false;
    }
    if (saved.year < 1 || saved.year > YEARS || saved.population <= 0
        || saved.wheat < 0 || saved.land < 0 || saved.landPrice < 17
        || saved.landPrice > 26 || saved.starved < 0 || saved.arrived < 0
        || saved.arrived > 50 || saved.yield < 0 || saved.yield > 6
        || saved.harvest < 0 || saved.rats < 0 || saved.starvationPercentSum < 0
        || saved.starvationPercentSum > 45.0 * (saved.year - 1)) {
        return false;
    }
    game = saved;
    return true;
}

void report(const GameState& game) {
    std::cout << "\nМой повелитель, соизволь поведать тебе\n"
              << "Год " << game.year << " твоего высочайшего правления.\n";
    if (game.starved > 0)
        std::cout << "Умерли от голода: " << game.starved << " чел.\n";
    if (game.arrived > 0)
        std::cout << "Прибыли в город: " << game.arrived << " чел.\n";
    if (game.year > 1) {
        std::cout << (game.plague ? "Чума сократила население наполовину.\n"
                                  : "Чумы не было.\n");
    }
    std::cout << "Население города: " << game.population << " чел.\n";
    if (game.year > 1 || game.yield > 0) {
        std::cout << "Собрано пшеницы: " << game.harvest
                  << " бушелей, по " << game.yield << " с акра.\n"
                  << "Крысы уничтожили: " << game.rats << " бушелей.\n";
    } else {
        std::cout << "Первый год: данных о предыдущем урожае нет.\n";
    }
    std::cout << "Пшеница в амбарах: " << game.wheat << " бушелей.\n"
              << "Земля города: " << game.land << " акров.\n";
    if (game.year <= YEARS)
        std::cout << "Цена акра: " << game.landPrice << " бушелей.\n";
}

// Все решения сначала применяются к копии. При прерывании ввода
// сохранится исходное состояние на начало года, а не половина хода.
bool readDecisions(const GameState& game, GameState& next, int& food, int& planted) {
    next = game;
    int bought, sold;
    if (!readNumber("Сколько акров земли повелеваешь купить? ", 0,
                    static_cast<int>(next.wheat / next.landPrice), bought)) return false;
    next.land += bought;
    next.wheat -= static_cast<double>(bought) * next.landPrice;

    if (!readNumber("Сколько акров земли повелеваешь продать? ", 0,
                    next.land, sold)) return false;
    next.land -= sold;
    next.wheat += static_cast<double>(sold) * next.landPrice;

    if (!readNumber("Сколько бушелей пшеницы повелеваешь съесть? ", 0,
                    static_cast<int>(next.wheat), food)) return false;
    next.wheat -= food;

    int maxPlanted = std::min({next.land, next.population * ACRES_PER_PERSON,
                              static_cast<int>(next.wheat / SEED_PER_ACRE)});
    if (!readNumber("Сколько акров земли повелеваешь засеять? ", 0,
                    maxPlanted, planted)) return false;
    next.wheat -= planted * SEED_PER_ACRE;
    return true;
}

// Возвращает false при досрочном поражении.
bool finishYear(GameState& game, int food, int planted) {
    // Урожай и потери от крыс.
    game.yield = randomInt(1, 6);
    game.harvest = planted * game.yield;
    game.wheat += game.harvest;
    game.rats = randomInt(0, static_cast<int>(0.07 * game.wheat)); // Крысы после урожая
    game.wheat -= game.rats;

    // Голод. Процент считается от населения до голода.
    int oldPopulation = game.population;
    game.starved = std::max(0, oldPopulation - food / FOOD_PER_PERSON);
    game.population -= game.starved;
    game.starvationPercentSum += 100.0 * game.starved / oldPopulation;
    game.arrived = 0;
    game.plague = false;
    if (100LL * game.starved > 45LL * oldPopulation || game.population == 0) { //Long long на всякий случац
        std::cout << "\nОт голода умерли " << game.starved << " из "
                  << oldPopulation << " жителей. Ты лишился власти!\n";
        return false;
    }

    // Прибытие новых жителей по формуле задания.
    double immigrants = game.starved / 2.0
        + (5 - game.yield) * game.wheat / 600.0 + 1;
    game.arrived = static_cast<int>(std::clamp(immigrants, 0.0, 50.0)); // Ограничение 0, 50 иначе immigrants чел.
    game.population += game.arrived;

    // 4. Чума с вероятностью 15%. Целочисленное деление округляет вниз.
    game.plague = randomInt(1, 100) <= 15;
    if (game.plague) game.population /= 2;
    if (game.population == 0) {
        std::cout << "\nВсе жители погибли. Твое правление окончено.\n";
        return false;
    }
    ++game.year;
    return true;
}

void finalScore(const GameState& game) {
    double P = game.starvationPercentSum / YEARS;
    double L = static_cast<double>(game.land) / game.population;
    std::cout << "\nДесять лет правления завершены!\n"
              << "Население: " << game.population << " чел.\n"
              << "Земля: " << game.land << " акров.\n"
              << "Пшеница: " << game.wheat << " бушелей.\n"
              << std::fixed << std::setprecision(2)
              << "Среднегодовой процент умерших от голода (P): " << P << "%\n"
              << "Акров земли на одного жителя (L): " << L << '\n';
    if (P > 33 && L < 7) {
        std::cout << "Оценка: плохо. Народ изгнал тебя из города.\n";
    } else if (P > 10 && L < 9) {
        std::cout << "Оценка: удовлетворительно. Народ больше не желает видеть тебя правителем.\n";
    } else if (P > 3 && L < 10) {
        std::cout << "Оценка: хорошо. Многие хотели бы снова видеть тебя во главе города.\n";
    } else {
        std::cout << "Оценка: отлично. Фантастика! Ты стал великим правителем Египта.\n";
    }
}

void saveAndExit(const GameState& game) {
    if (saveGame(game)) {
        std::cout << "Прогресс сохранен в " << SAVE_FILE << ". До встречи, повелитель!\n";
    } else {
        std::cerr << "Ошибка: не удалось сохранить прогресс.\n";
    }
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8); // Отображение русских букв в консоли Windows. Установка кодировки
    SetConsoleCP(CP_UTF8); 
#endif
    std::cout << "=== Правитель Египта ===\n";
    GameState game;
    GameState saved;
    if (loadGame(saved)) {
        int choice;
        if (!readNumber("Найдено сохранение. 1 — продолжить, 2 — новая игра: ",
                        1, 2, choice)) return 0;
        if (choice == 1) game = saved;
    } else {
        std::ifstream file(SAVE_FILE); //Поток чтения из файла  
        if (file) std::cerr << "Сохранение повреждено. Начинается новая игра.\n";
    }
    if (game.landPrice == 0) game.landPrice = randomInt(17, 26);

    while (game.year <= YEARS) {
        report(game);
        int choice;
        if (!readNumber("1 — продолжить год, 0 — сохранить и выйти: ", 0, 1, choice)
            || choice == 0) {
            saveAndExit(game);
            return 0;
        }
        GameState next;
        int food, planted;
        if (!readDecisions(game, next, food, planted)) {
            saveAndExit(game);
            return 0;
        }
        if (!finishYear(next, food, planted)) {
            std::remove(SAVE_FILE);
            return 0;
        }
        game = next;
        if (game.year <= YEARS) game.landPrice = randomInt(17, 26);
    }
    // Итоговый доклад о событиях десятого года (без нового раунда).
    std::cout << "\nИтоги последнего года: умерли от голода — " << game.starved
              << ", прибыли — " << game.arrived << ", чума — "
              << (game.plague ? "да" : "нет") << ".\n"
              << "Урожай: " << game.harvest << " бушелей, по " << game.yield
              << " с акра. Крысы уничтожили: " << game.rats << " бушелей.\n";
    finalScore(game);
    std::remove(SAVE_FILE); // Удаляем файлс с сохранением
    return 0;
}
