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
    TOKEN_IDENTIFIER,
    TOKEN_KEYWORD,

    TOKEN_LBRACKET,     // (
    TOKEN_RBRACKET,     // )
    TOKEN_COMMA,

    TOKEN_LSQUARE,        // [
    TOKEN_RSQUARE,        // ]

    TOKEN_END
};

struct Token{
    int type;
    char text[TOKEN_TEXT_SIZE]; // for string
    long long value; // for value
};

typedef Token* stackElem_t;
#define STACK_POISON NULL
#include "../../../../../../DED-C_Tasks/Task5 stack/stack.cpp"

#include "../../../../../../DED-C_Tasks/universal-features/error.h"
#include "../../../../../../DED-C_Tasks/universal-features/colors.h"
#include "../../../../../../DED-C_Tasks/universal-features/useful-functions.h"


ErrorCode lexicalAnalysis(const char* sourceText, stack_t* tokens);

static ErrorCode addToken(stack_t* tokens, int type, const char *text, long long value);
static void skipSpaces(const char* sourceText, size_t* i);
static void skipComments(const char* sourceText, size_t* i);
static bool readBrackets(stack_t* tokens, const char* sourceText, size_t* i);
static void readComma(stack_t* tokens, const char* sourceText, size_t* i);
static ErrorCode readDigit(stack_t* tokens, const char* sourceText, size_t* i);
ErrorCode readWord(stack_t* tokens, const char* sourceText, size_t* i);
bool isWordChar(const char c);
void dumpTokensArr(stack_t* tokens);



