#pragma once
const size_t BACKEND_MAX_NODES = 100000;
const size_t BACKEND_MAX_NAMES = 1024;
const size_t BACKEND_MAX_FUNCTIONS = 256;
const size_t BACKEND_MAX_DEPTH = 512;
const size_t BACKEND_MAX_LOOPS = 64;

const size_t BACKEND_FRAME_BASE = 800 * 600;
const size_t BACKEND_FRAME_LIMIT = BACKEND_FRAME_BASE + 65536;


struct BackendNode{

    NodeData data;

    BackendNode* left;
    BackendNode* right;
};

struct BackendFunction{

    long long index;

    BackendNode* node;

    size_t variablesCount;

    size_t parametersCount;
    long long parameters[MAX_PARAMS];

    char name[MAX_NAME_LENGTH];
};

struct BackendContext{

    FILE* output;

    char names[BACKEND_MAX_NAMES][MAX_NAME_LENGTH];
    size_t namesCount;

    BackendNode* root;

    BackendFunction functions[BACKEND_MAX_FUNCTIONS];
    size_t functionsCount;

    size_t labelCounter;
    size_t loopStart[BACKEND_MAX_LOOPS];
    size_t loopEnd[BACKEND_MAX_LOOPS];
    size_t loopCount;
};

ErrorCode backend(const char* inputFile, const char* outputFile);

static ErrorCode generateProgram(BackendContext* context);
static ErrorCode readHeader(FILE* file, Header* header);
static ErrorCode readNames(FILE* file, BackendContext* context);
static BackendNode* readNode(FILE* file, ErrorCode* error, size_t depth);
static void destroyBackendTree(BackendNode* node);
static BackendFunction* findFunction(BackendContext* context, long long index);
static size_t newLabel(BackendContext* context);
static ErrorCode writeExpression(BackendContext* context, const BackendNode* node);
static ErrorCode storeVariable(BackendContext* context, long long index);
static ErrorCode loadVariable(BackendContext* context, long long index);
static size_t countVariables(const BackendNode* node);

static void writeLabel(BackendContext* context, size_t label);
static void writeJump(BackendContext* context, const char* command, size_t label);
static ErrorCode writeIf(BackendContext* context, const BackendNode* node);
static ErrorCode writeStatement(BackendContext* context, const BackendNode* node);
static ErrorCode writeFunction(BackendContext* context, BackendFunction* function);

static ErrorCode collectFunctionsRecursive(BackendContext* context);
static ErrorCode writeCall(BackendContext* context, const BackendNode* node);
static ErrorCode writeWhile(BackendContext* context, const BackendNode* node);
static size_t countArguments(const BackendNode* node);
static ErrorCode collectParameters(BackendFunction* function, const BackendNode* node);
static ErrorCode writeArguments(BackendContext* context, const BackendNode* node);
static ErrorCode writeFramePrologue(BackendContext* context, BackendFunction* function);
static void writeFrameEpilogue(BackendContext* context);
