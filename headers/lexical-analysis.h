ErrorCode lexicalAnalysis(const char* sourceText, stack_t* tokens);

static ErrorCode addToken(stack_t* tokens, int type, const char *text, long long value);
static void skipSpaces(const char* sourceText, size_t* i);
static void skipComments(const char* sourceText, size_t* i);
static bool readBrackets(stack_t* tokens, const char* sourceText, size_t* i);
static void readComma(stack_t* tokens, const char* sourceText, size_t* i);
static ErrorCode readDigit(stack_t* tokens, const char* sourceText, size_t* i);
void readWord(const char* sourceText, size_t* i, char* result);
bool isWordChar(const char c);
void dumpTokensArr(stack_t* tokens);



