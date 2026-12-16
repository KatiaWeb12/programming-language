const size_t MAX_NAMES = 1024;
const size_t MAX_NAME_LENGTH = 128;
const size_t MAX_FUNCTIONS = 256;
const size_t RESERVED_INDEXES = 16;
const size_t MAX_DEPTH = 512;
const size_t MAX_NODES = 100000;

enum PrimaryType{
    PT_literal,
    PT_variable,
    PT_operator,
    PT_keyword,
    PT_chain,
    PT_call
};

enum OperatorType{
    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DIV,
    OP_ASSIGN,
    OP_RAM_READ,
    OP_RAM_WRITE,
    OP_SQUARE,
    OP_SIN,
    OP_COS
};

enum KeywordTypes{
    KT_if,
    KT_while,
    KT_fn,
    KT_var,
    KT_return,
    KT_branch,
    KT_showwindow,
    KT_draw
};

enum BuiltinFunction {
    FUNC_PRINT = 1,
    FUNC_INPUT = 2,
    FUNC_SQRT = 3,
    FUNC_TO_FP = 4,
    FUNC_TO_INT = 5
};

struct Node{
    int64_t value;
    uint32_t type, operation, family;
    struct Node* left;
    struct Node* right;
};

struct Function{
    int64_t index;
    char name[MAX_NAME_LENGTH];
};

struct DefrontendContext{

    FILE* input;
    FILE* output;

    char names[MAX_NAMES][MAX_NAME_LENGTH];
    unsigned char variables[MAX_NAMES];
    size_t namesCount, nodesCount, functionsCount;

    Function functions[MAX_FUNCTIONS];
};

ErrorCode defrontend(const char* inputFile, const char* outputFile);
