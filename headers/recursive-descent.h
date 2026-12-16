Node* parseProgram(stack_t* tokens);

Node* parseExpression(stack_t* token);
static void expect(stack_t* tokens, const char* word);
static bool match(stack_t* tokens, const char* word);
static bool checkText(stack_t* tokens, const char* word);
static bool checkType(stack_t* tokens, int type);
static void expectType(stack_t* tokens, int type);
static const Token* currentToken(stack_t* tokens);

static Node* parseMulDiv(stack_t* tokens);
static Node* parseAddSub(stack_t* tokens);
static Node* parsePrimary(stack_t* tokens);
static Node* parseCall(stack_t* tokens);
static Node* parseArguments(stack_t* tokens);
static void readIdentifier(stack_t* tokens, char* destination);
static Node* parseBlock(stack_t* tokens, const char* endWord, const char* alternativeEndWord);
static Node* createOperator(OperatorType op, Node* left, Node* right);
Node* parseStatement(stack_t* tokens);
static Node* appendChain(Node* chain, Node* itemValue);

static Node* getVar(stack_t* tokens);
static Node* getPrint(stack_t* tokens);
static Node* getConsoleInput(stack_t* tokens);
static Node* getReturn(stack_t* tokens);
static Node* getWhile(stack_t* tokens);
static Node* getCondition(stack_t* tokens);
static Node* getFunction(stack_t* tokens);

static Node* getRamWrite(stack_t* tokens);
static Node* getRamRead(stack_t* tokens);
static Node* getShowWindow(stack_t* tokens);
static Node* getDraw(stack_t* tokens);
static Node* parseMathFunction(stack_t* tokens, OperatorType op);
