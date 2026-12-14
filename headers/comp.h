#include "TXLib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <locale.h>

const size_t TOKEN_TEXT_SIZE = 128;
const size_t INITIAL_TOKEN_CAPACITY = 30;

enum TokenType{
    TOKEN_NUMBER,
    TOKEN_IDENTIFIER,   // Имя переменной или функции
    TOKEN_KEYWORD,      // Зарезервированное слово

    TOKEN_LBRACKET,     // (
    TOKEN_RBRACKET,     // )
    TOKEN_COMMA,

    TOKEN_END
};

struct Token{
    int type;
    char text[TOKEN_TEXT_SIZE];
    long long value;
};

typedef Token* stackElem_t;
#define STACK_POISON NULL
#define PRINT_ELEM_FORMAT "%p"
#include "../../../../../../DED-C_Tasks/Task5 stack/stack.cpp"

#include "../../../../../../DED-C_Tasks/universal-features/error.h"
#include "../../../../../../DED-C_Tasks/universal-features/colors.h"
#include "../../../../../../DED-C_Tasks/universal-features/useful-functions.h"
