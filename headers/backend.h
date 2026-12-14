const size_t BACKEND_MAX_VARIABLES = 256;
const size_t BACKEND_MAX_FUNCTIONS = 256;
const size_t BACKEND_MAX_LOOPS = 64;

struct BackendVariable{
    char functionName[MAX_NAME_LENGTH];
    char variableName[MAX_NAME_LENGTH];
    size_t index;
};

struct BackendContext{

    FILE* output;

    const Node* functions[BACKEND_MAX_FUNCTIONS];
    size_t functionsCount;

    BackendVariable variables[BACKEND_MAX_VARIABLES];
    size_t variablesCount;

    const Node* currentFunction;

    size_t labelCounter;

    size_t loopStart[BACKEND_MAX_LOOPS];
    size_t loopEnd[BACKEND_MAX_LOOPS];
    size_t loopCount;

};

ErrorCode backend(const BinaryTree_t* tree, const char* outputFile);

static size_t newLabel(BackendContext* context);
static void writeLabel(BackendContext* context, size_t label);
static void writeCommand(BackendContext* context, const char* command);
static void writeJump(BackendContext* context, const char* command, size_t label);
static size_t countChain(const Node* node);
static const Node* findFunction(const BackendContext* context, const char* name);
static ErrorCode collectFunctions(BackendContext* context, const Node* node);

static long long findVariable(const BackendContext* context, const char* name);
static ErrorCode addVariable(BackendContext* context, const char* name);
static ErrorCode registerVariables(BackendContext* context, const Node* node);
static ErrorCode getVariableOffset(const BackendContext* context, const char* name, long long* offset);
static ErrorCode loadVariable(BackendContext* context, const char* name);
static ErrorCode storeVariable(BackendContext* context, const char* name);

static ErrorCode writeExpression(BackendContext* context, const Node* node);
static ErrorCode writeCall(BackendContext* context, const Node* node);
static ErrorCode writeAssignment(BackendContext* context, const Node* node);
static ErrorCode writeIf(BackendContext* context, const Node* node);
static ErrorCode writeWhile(BackendContext* context, const Node* node);
static ErrorCode writeStatement(BackendContext* context, const Node* node);
static ErrorCode writeParameters(BackendContext* context, const Node* function);
static ErrorCode writeFunction(BackendContext* context, const Node* function);

static ErrorCode generateProgram(BackendContext* context);
