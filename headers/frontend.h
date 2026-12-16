const size_t MAX_NAMES = 1024;
const size_t KEYWORD_COUNT = 8;
const size_t OPERATOR_COUNT = 10;
const size_t RESERVED_INDEXES = 16;

enum PrimaryType{
    PT_literal  = 0,
    PT_variable = 1,
    PT_operator = 2,
    PT_keyword  = 3,
    PT_chain    = 4,
    PT_call     = 5
};

enum KeywordTypes{
    KT_if     = 0,
    KT_while  = 1,
    KT_fn     = 2,
    KT_var    = 3,
    KT_return = 4,
    KT_branch = 5,

    KT_showwindow = 6,
    KT_draw       = 7
};

enum FamilyStates{
    childfree  = 0,
    childright = 1,
    childleft  = 2,
    childboth  = 3
};

enum BuiltinFunction{
    FUNC_UNKNOWN = -1,
    FUNC_PRINT   = 1,
    FUNC_INPUT   = 2,
    FUNC_SQRT    = 3,
    FUNC_TO_FP   = 4,
    FUNC_TO_INT  = 5
};

struct NodeData{

    int64_t value;
    PrimaryType type;
    union {
        OperatorType op_type;
        KeywordTypes kw_type;
    };
    FamilyStates family_state;
};

struct Header{
    uint64_t SIGNATURE;
    uint16_t version;
    uint32_t name_count;
};

struct FrontendContext{

    char names[MAX_NAMES][MAX_NAME_LENGTH];
    size_t namesCount;
};

struct FunctionContext{

    bool initialized[MAX_NAMES];
    const FrontendContext* frontend;
};

const uint64_t SIGNATURE_VALUE = 1488;
const uint16_t CURRENT_VERSION = 0x10;

static_assert(sizeof(NodeData) == 24, "Invalid NodeData size");

ErrorCode frontend(BinaryTree_t* tree, const char* filename);

static ErrorCode writeTree(FILE* file, Node* root, FrontendContext* context);
static Node* readNode(FILE* file, ErrorCode* error);
static void destroyNode(Node* node);
static ErrorCode writeProgram(FILE* file, const Node* root);
static ErrorCode writeFunction(FILE* file, const Node* node);
static ErrorCode writeStatements(FILE* file, const Node* node, size_t indent);
static ErrorCode writeStatement(FILE* file, const Node* node, size_t indent);
static ErrorCode writeExpression(FILE* file, const Node* node);
static ErrorCode writeCall(FILE* file, const Node* node);
static ErrorCode writeArguments(FILE* file, const Node* node, bool* first);
static ErrorCode writeAssignment(FILE* file, const Node* node, size_t indent);
static ErrorCode writeCondition(FILE* file, const Node* node, size_t indent);
static ErrorCode writeWhile(FILE* file, const Node* node, size_t indent);
static ErrorCode writeParameters(FILE* file, const Node* node);
static void writeIndent(FILE* file, size_t indent);
static const char* getFunctionName(long long index);
static const char* getCallName(long long index);

static ErrorCode collectFunctions(stack_t* functions, Node* node);
static ErrorCode collectChain(stack_t* array, Node* node);
static ErrorCode writeNode(FILE* file, Node* node, const stack_t* functions, FunctionContext* context);
static ErrorCode writeNodeData(FILE* file, const NodeData* data);
static ErrorCode writeSequence(FILE* file, const stack_t* array, size_t count,
                                const stack_t* functions, FunctionContext* context);
static FamilyStates getFamilyState(const Node* node);
static long long getFunctionIndex(const stack_t* functions, const char* name);
static long long getCallIndex(const stack_t* functions, const char* name);
static ErrorCode registerParameters(const Node* node, FunctionContext* context);
static ErrorCode writeAssignment(FILE* file, const Node* node, const stack_t* functions, FunctionContext* context);
static ErrorCode writeInput(FILE* file, const Node* node, const stack_t* functions, FunctionContext* context);
static ErrorCode writeCall( FILE* file, long long index, Node* arguments,
                            const stack_t* functions, FunctionContext* context);
static ErrorCode searchForMainFunction(stack_t* functions);
static ErrorCode createFrontendFileHeader(FILE* file, FrontendContext* context);

static ErrorCode addName(FrontendContext* context, const char* name, size_t* index);
static ErrorCode writeNames(FILE* file, const FrontendContext* context);
static ErrorCode collectNames(FrontendContext* context, const Node* node);
static long long findNameIndex(const FrontendContext* context, const char* name);

static bool checkOperatorChildren(const Node* node);
static long long encodeFunctionIndex(size_t index);

static ErrorCode writeFunctions(FILE* file, stack_t* functions, const FrontendContext* frontend);
static ErrorCode writeVariable(FILE* file, long long index);

static ErrorCode writeLiteralNode(FILE* file, Node* node, NodeData* data);
static ErrorCode writeVariableNode(FILE* file, Node* node, FunctionContext* context);
static ErrorCode writeOperator(FILE* file, FunctionContext* context, NodeData* data,
                                Node* node, const stack_t* functions);
static ErrorCode writeChain(FILE* file, FunctionContext* context, Node* node, const stack_t* functions);
static ErrorCode writeCallNode(FILE* file, FunctionContext* context, Node* node, const stack_t* functions);
static ErrorCode writeFuncNode(FILE* file, FunctionContext* context, Node* node,
                            const stack_t* functions, NodeData* data);
static ErrorCode writeKeywordNode(FILE* file, FunctionContext* context, Node* node,
                                const stack_t* functions, NodeData* data);

static void dumpTable(FrontendContext* context);
