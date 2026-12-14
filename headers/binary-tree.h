const size_t MAX_PARAMS = 16;
const size_t MAX_NAME_LENGTH = 128;

enum NodeType{

    NODE_LITERAL,
    NODE_VARIABLE,
    NODE_OPERATOR,
    NODE_CHAIN,
    NODE_CALL,
    NODE_KEYWORD,
    NODE_FUNCTION

};

enum OperatorType{
    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DIV,

    OP_ASSIGN,
};


enum KeywordType{
    KEYWORD_IF       = 0,
    KEYWORD_WHILE    = 1,
    KEYWORD_FUNCTION = 2,
    KEYWORD_VAR      = 3,
    KEYWORD_RETURN   = 4,
    KEYWORD_BRANCH   = 5,

    KEYWORD_INPUT = 6,
    KEYWORD_PRINT = 7,
};

// struct Variables{
//     size_t variablesCount;
//     char *varArr[MAX_VARIABLES_COUNT];
// };

struct Node{
    NodeType type;
    OperatorType op;
    KeywordType keyword;

    long long value;
    char name[MAX_NAME_LENGTH];

    Node *left;
    Node *right;
    Node *parent;

    char params[MAX_PARAMS][MAX_NAME_LENGTH];
    size_t paramCount;
};

struct BinaryTree_t{
    Node *root;
    size_t dim;
};

void initBinaryTree(BinaryTree_t* binaryTree);
static ErrorCode allocateMemoryForNode(Node** treeNode);
void destroyBinaryTree(BinaryTree_t* binaryTree);
static void destroyTreeNode(Node* node);
Node* createNode(NodeType type);
static const char* getNodeName(NodeType type);
