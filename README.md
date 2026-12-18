# Unrolled List

Двусвязный список на C++23. Каждый узел хранит несколько элементов, вместимость задаётся вторым параметром шаблона `unrolled_list<T, NodeMaxSize, Allocator>`. Контейнер поддерживает двунаправленные итераторы, вставку и удаление элементов, а также пользовательские аллокаторы.

Решение учебной задачи ИТМО. Реализация находится в [lib/unrolled_list.h](lib/unrolled_list.h).

## Сборка и запуск примера

Нужны CMake 3.20+ и компилятор C++23.

```sh
cmake -S . -B build
cmake --build build
./build/unrolled-list
```

Пример заполняет список с тремя элементами на узел, удаляет первый элемент и вставляет в начало число 10. Вывод — `10 2 3 4 5 6`.

## Тесты

Для сборки тестов установите GoogleTest с GoogleMock так, чтобы CMake находил пакет `GTest`.

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build --output-on-failure
```
