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

//DSL

#define ASM(...) ((void)fprintf(context->output, __VA_ARGS__))

#define PUSH(arg) ASM("PUSH " #arg "\n")
#define POP(arg)  ASM("POP "  #arg "\n")

#define PUSH_VALUE(value) ASM("PUSH %I64d\n", (long long)(value))

#define PUSH_FRAME(offset) ASM("PUSH [RBX+%I64d]\n", (long long)(offset))
#define POP_FRAME(offset) ASM("POP [RBX+%I64d]\n", (long long)(offset))

#define ADD() ASM("ADD\n")
#define SUB() ASM("SUB\n")
#define MUL() ASM("MUL\n")
#define DIV() ASM("DIV\n")

#define SQUARE() ASM("SQUARE\n")
#define SIN()    ASM("SIN\n")
#define COS()    ASM("COS\n")

#define INPUT()  ASM("IN\n")
#define OUTPUT() ASM("OUT\n")

#define JMP(arg) ASM("JMP " #arg "\n")
#define JA(arg)  ASM("JA "  #arg "\n")
#define JB(arg)  ASM("JB "  #arg "\n")
#define JAE(arg) ASM("JAE " #arg "\n")
#define JBE(arg) ASM("JBE " #arg "\n")
#define JE(arg)  ASM("JE "  #arg "\n")
#define JNE(arg) ASM("JNE " #arg "\n")


#define LABEL(name) ASM(":" #name "\n")
#define NUMBERED_LABEL(label) ASM(":L%u\n", (size_t)(label))
#define NUMBERED_JUMP(command, label) ASM("%s L%u\n", (command), (size_t)(label))

#define CALL(arg) ASM("CALL " #arg "\n")
#define RET() ASM("RET\n")

#define FUNCTION_LABEL(index) ASM(":F_%I64d\n", (long long)(index))
#define CALL_FUNCTION(index) ASM("CALL F_%I64d\n", (long long)(index))

#define SHOWWINDOW() ASM("SHOWWINDOW\n")
#define DRAW()       ASM("DRAW\n")

#define TO_FP()  ASM("TO_FP\n")
#define TO_INT() ASM("TO_INT\n")

#define HLT()   ASM("HLT\n")
#define BREAK() ASM("BREAK\n")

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

static ErrorCode collectFunctionsRecursive(BackendContext* context, BackendNode* node);
static ErrorCode writeCall(BackendContext* context, const BackendNode* node);
static ErrorCode writeWhile(BackendContext* context, const BackendNode* node);
static size_t countArguments(const BackendNode* node);
static ErrorCode collectParameters(BackendFunction* function, const BackendNode* node);
static ErrorCode writeArguments(BackendContext* context, const BackendNode* node);
static ErrorCode writeFramePrologue(BackendContext* context, BackendFunction* function);
static void writeFrameEpilogue(BackendContext* context);

ErrorCode dumpBinary(const char* inputFile);
static const char* getTypeName(PrimaryType type);
static const char* getOperatorName(OperatorType type);
static const char* getKeywordName(KeywordTypes type);
static const char* getFamilyName(FamilyStates state);
static void dumpBinaryNode(const BackendContext* context, const BackendNode* node, size_t depth, const char* branch);
