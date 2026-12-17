#include <stdio.h>
#include <stdint.h>
#include <time.h>
#include <stddef.h>

#include "../../../../../../DED-C_Tasks/universal-features/error.h"
#include "../../../../../../DED-C_Tasks/universal-features/colors.h"
#include "../../../../../../DED-C_Tasks/universal-features/useful-functions.h"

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

enum BuiltinFunction{
    FUNC_PRINT = 1,
    FUNC_INPUT = 2,
    FUNC_SQRT = 3,
    FUNC_TO_FP = 4,
    FUNC_TO_INT = 5
};

enum FamilyStates{
    childfree,
    childright,
    childleft,
    childboth
};

struct Header{
    uint64_t SIGNATURE;
    uint16_t version;
    uint32_t name_count;
};

struct NodeData{
    int64_t value;
    uint32_t type;
    uint32_t operation;
    uint32_t family_state;
    uint32_t padding;
};

struct Node{
    NodeData data;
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
    size_t namesCount;
    size_t nodesCount;
    size_t functionsCount;

    Function functions[MAX_FUNCTIONS];
};

ErrorCode defrontend(const char* inputFile, const char* outputFile);

static ErrorCode readHeader(FILE* file, Header* header);
static ErrorCode readNames(FILE* file, DefrontendContext* context);
static ErrorCode readNode(FILE* file, DefrontendContext* context, Node** result, size_t depth);
static void destroyNode(Node* node);
static ErrorCode collectFunctions(DefrontendContext* context, const Node* node);
static ErrorCode mapFunctions(DefrontendContext* context);
static ErrorCode writeStatement(DefrontendContext* context, const Node* node, size_t indent);
static ErrorCode writeExpression(DefrontendContext* context, const Node* node);
static ErrorCode writeArguments(DefrontendContext* context, const Node* node);
static ErrorCode writeCall(DefrontendContext* context, const Node* node);
