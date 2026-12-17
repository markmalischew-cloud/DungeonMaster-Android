#include "ui.hpp"

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <thread>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <io.h>
#else
#include <unistd.h>
#endif

namespace game
{
namespace
{
bool g_tty = false;
}

namespace ui
{
void Init()
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(out, &mode))
    {
        SetConsoleMode(out, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
    SetConsoleTitleW(L"Dungeon Master");
    g_tty = _isatty(_fileno(stdin)) && _isatty(_fileno(stdout));
#else
    g_tty = isatty(STDIN_FILENO) && isatty(STDOUT_FILENO);
#endif
}

void Say(const std::string& text, const char* color)
{
    if (!quiet)
    {
        std::cout << color << text << RESET << '\n';
    }
}

void Story(const std::string& text, const char* color)
{
    if (quiet)
    {
        return;
    }
    if (!slow || !g_tty)
    {
        Say(text, color);
        return;
    }
    std::cout << color;
    for (const char c : text)
    {
        std::cout << c;
        // пауза только после целого символа UTF-8
        if ((static_cast<unsigned char>(c) & 0xC0) != 0x80)
        {
            std::cout << std::flush;
            std::this_thread::sleep_for(std::chrono::milliseconds(9));
        }
    }
    std::cout << RESET << '\n';
}

void Title(const std::string& text, const char* color)
{
    Say("\n══════════ " + text + " ══════════", color);
}

void Clear()
{
    if (!quiet && g_tty)
    {
        std::cout << "\033[2J\033[H";
    }
}

std::string ReadLine()
{
#ifdef _WIN32
    // std::cin в консоли Windows портит кириллицу, поэтому читаем через WinAPI
    HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(in, &mode))
    {
        std::cout << std::flush;
        wchar_t buffer[256];
        DWORD count = 0;
        if (!ReadConsoleW(in, buffer, 255, &count, nullptr) || count == 0)
        {
            std::exit(0);
        }
        while (count > 0 && (buffer[count - 1] == L'\n' || buffer[count - 1] == L'\r'))
        {
            --count;
        }
        const int size = WideCharToMultiByte(CP_UTF8, 0, buffer, static_cast<int>(count), nullptr, 0, nullptr, nullptr);
        std::string result(static_cast<std::size_t>(size), '\0');
        WideCharToMultiByte(CP_UTF8, 0, buffer, static_cast<int>(count), result.data(), size, nullptr, nullptr);
        return result;
    }
#endif
    std::string line;
    if (!std::getline(std::cin, line))
    {
        std::exit(0);       // ввод закрыт: выходим, а не зацикливаемся
    }
    if (!line.empty() && line.back() == '\r')
    {
        line.pop_back();
    }
    return line;
}

void Pause()
{
    if (!quiet)
    {
        std::cout << DIM << "\n[Enter — дальше]" << RESET << std::flush;
        (void)ReadLine();
    }
}

std::string Bar(int value, int max, const char* color, int width)
{
    const int filled = max > 0 ? (value * width + max - 1) / max : 0;
    std::string bar = color;
    for (int i = 0; i < width; ++i)
    {
        bar += i < filled ? "█" : "░";
    }
    return bar + RESET + " " + std::to_string(value) + "/" + std::to_string(max);
}
} // namespace ui

std::string ConsoleController::Choose(const Menu& menu)
{
    for (std::size_t i = 0; i < menu.options.size(); ++i)
    {
        const Option& option = menu.options[i];
        std::cout << (option.enabled ? ui::BOLD : ui::DIM) << "  " << i + 1 << ") " << option.label << ui::RESET << '\n';
    }
    while (true)
    {
        std::cout << ui::YELLOW << "> " << ui::RESET << std::flush;
        const std::string line = ui::ReadLine();
        for (std::size_t i = 0; i < menu.options.size(); ++i)
        {
            if (line == std::to_string(i + 1))
            {
                if (menu.options[i].enabled)
                {
                    return menu.options[i].tag;
                }
                std::cout << "Сейчас это недоступно.\n";
            }
        }
        std::cout << "Введите номер действия из списка.\n";
    }
}
} // namespace game
