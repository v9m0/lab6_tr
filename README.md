# Лабораторная работа №6

Проект реализует анализатор для языка описания классов.

Семантика реализована через Visitor.

Вариант 16.1.2

## Грамматика

```ebnf
<Program> ::= <Class>
<Class>   ::= class id { <members> }
<members> ::= <member> <members> | ε
<member>  ::= <mod> <type> id ;
<mod>     ::= private | public | protected | ε
<type>    ::= int | float | str | id
```



## Сборка и запуск

```bash
cmake -B build
cmake --build build
```


Запуск на файле с примером:

```bash
./build/main ./examples/valid/basic.example
```


## Проверка примеров


Автоматическая проверка примеров из папки `examples/`:

```bash
chmod +x examples/run_tests.sh
./examples/run_tests.sh ./build/main
```

В директории `examples/valid/` находятся корректные примеры, а в `examples/invalid/` — примеры с ошибками.

## Сборка и запуск через Docker

Если локальный запуск недоступен, проект можно запустить через Docker.

Сборка образа и запуск проверки:

```bash
docker compose -f docker/docker-compose.yml build tests
docker compose -f docker/docker-compose.yml run --rm tests
```

Запуск на конкретном файле:

```bash
docker compose -f docker/docker-compose.yml run --rm translator run /workspace/examples/valid/basic.example
```

---

#### Выполнил Витаев Абдул-Малик Ихванович
#### КМБО-05-23
