//
// ФАЙЛ gold.hpp
//
#pragma once

#include <compare>
#include <ostream>

namespace game
{

// Значимый класс: количество золота.
// Золото складывают, вычитают, умножают на число и сравнивают как обычные числа
class Gold
{
private:
    int m_amount{ 0 };

public:
    Gold() = default;

    // explicit: число не превращается в золото незаметно (Gold g = 10; не скомпилируется)
    explicit Gold(int amount)
        : m_amount{ amount }
    {}

    [[nodiscard]] int GetAmount() const
    {
        return m_amount;
    }

    // Составные операторы: методы, меняют сам объект и возвращают ссылку на него
    Gold& operator+=(Gold other)
    {
        m_amount += other.m_amount;
        return *this;
    }

    Gold& operator-=(Gold other)
    {
        m_amount -= other.m_amount;
        return *this;
    }

    Gold& operator*=(int count)
    {
        m_amount *= count;
        return *this;
    }

    // Обычные бинарные операторы: свободные функции-друзья, выражены через составные.
    // Левый и правый операнд в них равноправны
    friend Gold operator+(Gold left, Gold right)
    {
        left += right;
        return left;
    }

    friend Gold operator-(Gold left, Gold right)
    {
        left -= right;
        return left;
    }

    friend Gold operator*(Gold price, int count)
    {
        price *= count;
        return price;
    }

    // Чтобы работало и 3 * price
    friend Gold operator*(int count, Gold price)
    {
        return price * count;
    }

    // Все шесть сравнений: ==, !=, <, <=, >, >= (== компилятор создаёт сам)
    auto operator<=>(const Gold&) const = default;

    // Свободная функция: слева у << стоит поток, а не золото.
    // Ей нужно закрытое поле m_amount, поэтому класс объявляет её другом
    friend std::ostream& operator<<(std::ostream& out, Gold gold)
    {
        return out << gold.m_amount << " зол.";
    }
};

} // namespace game
