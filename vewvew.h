typedef enum
{
    TOK_NUMBER,
    TOK_IDENTIFIER,

    TOK_TYPE,
    TOK_ASSIGN,
    TOK_OUTPUT,

    TOK_ADDOP,
    TOK_SUBOP,
    TOK_MULOP,
    TOK_DIVOP,
    TOK_MODOP,

    TOK_LPAREN,
    TOK_RPAREN,
    TOK_SEMICOLON,

    TOK_EOF

} TokenType;

typedef struct
{
    TokenType type;

    char text[MAX_TEXT];

    int value;

} Token;

Token tokens[MAX_TOKENS];

int token_count = 0;
int pos = 0;
