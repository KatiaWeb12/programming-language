const size_t MAX_FRONTEND_VARIABLES = 256;

enum PrimaryType {
    PT_literal  = 0,
    PT_variable = 1,
    PT_operator = 2,
    PT_keyword  = 3,
    PT_chain    = 4,
    PT_call     = 5
};

enum OpTypes {
    OT_plus   = 0,
    OT_minus  = 1,
    OT_mult   = 2,
    OT_divide = 3,
    OT_assign = 4
};

enum KeywordTypes {
    KT_if     = 0,
    KT_while  = 1,
    KT_fn     = 2,
    KT_var    = 3,
    KT_return = 4,
    KT_branch = 5
};

enum FamilyStates {
    childfree  = 0,
    childright = 1,
    childleft  = 2,
    childboth  = 3
};


struct NodeData {

    int64_t value;
    PrimaryType type;
    union {
        OpTypes op_type;
        KeywordTypes kw_type;
    };
    FamilyStates family_state;
};


struct Header{
    uint64_t SIGNATURE;
    uint16_t version;
};

struct FunctionContext{
    char variables[MAX_FRONTEND_VARIABLES][MAX_NAME_LENGTH];
    bool initialized[MAX_FRONTEND_VARIABLES];
    size_t variablesCount;
};


const uint64_t SIGNATURE_VALUE = 1488;
const uint16_t CURRENT_VERSION = 0x06;

static_assert(sizeof(NodeData) == 24, "Invalid NodeData size");
static_assert(sizeof(Header) == 16, "Invalid Header size");


ErrorCode frontend(BinaryTree_t* tree, const char* filename);

static ErrorCode collectFunctions(stack_t* functions, Node* node);
static ErrorCode collectChain(stack_t* array, Node* node);
static ErrorCode writeFunctions(FILE* file, stack_t* functions, size_t currentIndex);
static ErrorCode writeNode(FILE* file, Node* node, const stack_t* functions, FunctionContext* context);
static ErrorCode writeNodeData(FILE* file, const NodeData* data);
static ErrorCode writeSequence(FILE* file, const stack_t* array, size_t currentIndex, size_t count,
                                const stack_t* functions, FunctionContext* context);
static FamilyStates getFamilyState(const Node* node);
static long long findVariable(const FunctionContext* context, const char* name);
static long long addVariable(FunctionContext* context, const char* name, bool initialized);
static long long getFunctionIndex(const stack_t* functions, const char* name);
static long long getCallIndex(const stack_t* functions, const char* name);
static ErrorCode registerParameters(const Node* node, FunctionContext* context);
static ErrorCode writeAssignment(FILE* file, const Node* node, const stack_t* functions, FunctionContext* context);
static ErrorCode writeInput(FILE* file, const Node* node, const stack_t* functions, FunctionContext* context);
static ErrorCode writeCall( FILE* file, long long index, Node* arguments,
                            const stack_t* functions, FunctionContext* context);
static ErrorCode searchForMainFunction(stack_t* functions);
static ErrorCode createFrontendFileHeader(FILE* file, Header* header);
