#pragma once
#include <string>
#include <vector>

namespace game
{

class Hero;
class Monster;

// Все решения игрока проходят через Controller: так игру можно
// проходить и человеком, и ботом (бот нужен для проверки баланса)
struct Option
{
    std::string label;          // что видит игрок
    std::string tag;            // что означает выбор для программы
    bool        enabled{ true };
};

struct Menu
{
    std::string         kind;   // battle, door, shop, ...
    std::vector<Option> options;
    const Hero*         hero{ nullptr };
    const Monster*      monster{ nullptr };
};

class Controller
{
public:
    virtual ~Controller() = default;
    virtual std::string Choose(const Menu& menu) = 0;   // возвращает tag
};

class ConsoleController final : public Controller
{
public:
    std::string Choose(const Menu& menu) override;
};

namespace ui
{
inline bool quiet = false;      // для тестов: ничего не печатать
inline bool slow  = true;       // эффект печатной машинки

inline constexpr const char* RESET  = "\033[0m";
inline constexpr const char* BOLD   = "\033[1m";
inline constexpr const char* DIM    = "\033[2m";
inline constexpr const char* RED    = "\033[91m";
inline constexpr const char* GREEN  = "\033[92m";
inline constexpr const char* YELLOW = "\033[93m";
inline constexpr const char* BLUE   = "\033[94m";
inline constexpr const char* PURPLE = "\033[95m";
inline constexpr const char* CYAN   = "\033[96m";

void Init();
void Say(const std::string& text, const char* color = "");
void Story(const std::string& text, const char* color = "");   // медленный вывод
void Title(const std::string& text, const char* color = YELLOW);
void Clear();
void Pause();
std::string ReadLine();
std::string Bar(int value, int max, const char* color, int width = 18);
} // namespace ui
} // namespace game
