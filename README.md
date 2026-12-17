# Компилятор моего языка программирования

Проект реализует мой прототип компилятора, который позволяет компилировать код на моём студенческом языке.
Проект написан на языке программирования СИ.
## Автор: Екатерина Краева
## Ментор: Павел Тараканов

## Компиляция и запуск
```
.\g+++.bat main.

g++ -g -Wshadow -Winit-self -Wredundant-decls -Wcast-align -Wundef -Wfloat-equal -Winline -Wunreachable-code -Wmissing-declarations -Wmissing-include-dirs -Wswitch-enum -Wswitch-default -Weffc++ -Wmain -Wextra -Wall src\backend.cpp -o backend.exe

g++ -g -Wshadow -Winit-self -Wredundant-decls -Wcast-align -Wundef -Wfloat-equal -Winline -Wunreachable-code -Wmissing-declarations -Wmissing-include-dirs -Wswitch-enum -Wswitch-default -Weffc++ -Wmain -Wextra -Wall src\reverse.cpp -o reverse.exe
```
```
.\program.exe programs/kvadratka.txt

.\backend.exe program1.bin generated.asm

.\reverse.exe program1.bin nkt.txt
```

## Реализованный функционал

### Лексический анализ
Выполняется лексический анализ. Создаётся массив токенов (лексем). Мы проходимся по тексту программы и заполняем его лексемами.

### Синтаксический анализ
Синтаксический анализ реализован через алгоритм рекурсивного спуска. Из массива токенов создаётся бинарное дерево.

Грамматика моего языка:
```
Program ::= { Statement } EOF

Block ::= { Statement }

Statement ::= Assignment
            | Print
            | Input
            | Return
            | While
            | If
            | Function
            | FunctionCall
            | RamWrite
            | ShowWindow
            | Draw

Expression ::= AddSub

AddSub ::= MulDiv { AddSubOperator MulDiv }+

AddSubOperator ::= "добавить к стипендии" | "отнять у студента"

MulDiv ::= Primary { MulDivOperator Primary }+

MulDivOperator ::= "умножить на долги" | "разделить между одногруппниками"

Primary ::= Number
          | Identifier
          | FunctionCall
          | RamRead
          | Square
          | Sin
          | Cos
          | "(" Expression ")"


Square ::= "возвести в квадрат" "(" Expression ")"

Sin ::= "синус" "(" Expression ")"

Cos ::= "косинус" "(" Expression ")"

Assignment ::= "положить шпаргалку" Expression "в карман" Identifier


Input ::= "получить задание" Identifier

Print ::= "сдать задание" Expression

If ::= "если повезёт" Expression
       "тогда" Block
       [ "иначе" Block ]
       "каникулы"

While ::= "пока не отчислился" Expression
          "ботай"
                Block
          "каникулы"


Function ::= "начать семестр" Identifier "задавальники" [ Parameters ]
             "ботай"
                Block
             "закрыть сессию"

Parameters ::= Identifier { "," Identifier }*

FunctionCall ::= "вызвать" Identifier "отмазки" [ Arguments ] "закрыть сессию"

Arguments ::= Expression { "," Expression }

Return ::= "вернуть матпомощью" Expression

RamWrite ::= "записать в конспект" "[" Expression "]" "значение" Expression

RamRead ::= "подсмотреть в конспекте" "[" Expression "]"

ShowWindow ::= "открыть общагу"

Draw ::= "показать конспект"

Number ::= [ "-" ] Digit { Digit }

Identifier ::= ( Letter | "_" ) { Letter | Digit | "_" }*

Letter ::= letters

Digit ::= "0-9"

Comment ::= "#" line \n

Separator ::= "(" | ")" | "[" | "]" | ","

```

Пример одной из функций:
```
static Node* parseAddSub(stack_t* tokens){

    assert(tokens);

    Node* left = parseMulDiv(tokens);

    while (true){

        OperatorType op;

        if (match(tokens, "добавить к стипендии")) op = OP_ADD;
        else if (match(tokens, "отнять у студента")) op = OP_SUB;
        else break;

        Node* right = parseMulDiv(tokens);

        left = createOperator(op, left, right);
    }

    return left;
}
```

### Бинарное дерево

Структура бинарного дерева

```
struct BinaryTree_t{
    Node *root;
    size_t dim;
};
```
```
struct Node{
    NodeType type;
    OperatorType op;
    KeywordType keyword;

    long long value;
    char name[MAX_NAME_LENGTH];

    Node *left;
    Node *right;

    char params[MAX_PARAMS][MAX_NAME_LENGTH]; //for functions
    size_t paramCount;
};
```

## Frontend
Полученное дерево приводится к дереву стандартизированного формата.
Формат разработан совместно с группой МФТИ ФПМИ "Системное программирование".
Основной автор формата: Никита Коновалов.

Полученный файл представляет собой записанные в бинарном виде узлы дерева.

Структура:
- Сигнатура
- Версия
- Количество имён переменных и функций
- Таблица имён
- Узлы

## Backend
Из файла, сгенерированного frontend, формируется файл с ассемблерными командами.

### Использование виртуального процессора
Файл с ассемблерными командами превращается в исполняемый файл с помощью assembler.cpp. Он выполняется с помощью processor.cpp.

Репозиторий с реализацией: https://github.com/KatiaWeb12/Virtual-processor.git

## Студенческий язык
Создан мой язык типичного студента МФТИ, который постоянно ботает, решает и думает.

Все переменные - предметы, которые надо ботать.

Пример программы для поиска чисел Фиббоначи
```
начать семестр main задавальники ботай

    получить задание числоЧасовБезСна

    сдать задание вызвать студентОпятьПишетФиббоначи отмазки числоЧасовБезСна закрыть сессию

    вернуть матпомощью 0

закрыть сессию


начать семестр студентОпятьПишетФиббоначи задавальники n ботай

    если повезёт n тогда

        если повезёт (n отнять у студента 1) тогда

            вернуть матпомощью
                вызвать студентОпятьПишетФиббоначи отмазки n отнять у студента 1 закрыть сессию
                добавить к стипендии
                вызвать студентОпятьПишетФиббоначи отмазки n отнять у студента 2 закрыть сессию

        иначе

            вернуть матпомощью 1

        каникулы

    иначе

        вернуть матпомощью 0

    каникулы

закрыть сессию
```
Другие примеры можно найти в папке programs

## Кросстрансляция
Существует возможность кросстрансляции. Мой одногруппник с такой же структурой бинарного файла, формируемого frontend, может передать мне свой файл для своего языка. Я кросстранслирую в свой язык.
Таким образом, можно получить интересные конфигурации двух языков.


Пример:
```
```
