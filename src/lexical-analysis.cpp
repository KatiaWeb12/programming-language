ErrorCode lexicalAnalysis(const char* sourceText, stack_t* tokens){

    assert(sourceText);
    assert(tokens);

    size_t i = 0;

    ErrorCode error = ERR_OK;

    while(sourceText[i] != '\0'){

        skipSpaces(sourceText, &i);

        if (sourceText[i] == '\0') break;

        if(sourceText[i] == '#'){
            skipComments(sourceText, &i);
            continue;
        }

        if(sourceText[i] == ','){
            readComma(tokens, sourceText, &i);
            continue;
        }

        if(readBrackets(tokens, sourceText, &i)) continue;

        if(isdigit(sourceText[i]) || (sourceText[i] == '-' && isdigit(sourceText[i + 1]))){

            error = readDigit(tokens, sourceText, &i);
            if(error != ERR_OK) return error;

            continue;
        }

        if(isWordChar(sourceText[i])){

            error = readWord(tokens, sourceText, &i);
            if(error != ERR_OK) return error;

            continue;
        }

        printf("Unknown symbol: %c\n", sourceText[i]);
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "ERR_INVALID_DATA", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    return addToken(tokens, TOKEN_END, "end", 0);
}

static ErrorCode addToken(stack_t* tokens, int type, const char *text, long long value){

    assert(tokens);
    assert(text);

    Token* memory = (Token*)calloc(1, sizeof(Token));
    if (memory == NULL){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "ERR_OUT_OF_MEMORY", ERR_OUT_OF_MEMORY);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_OUT_OF_MEMORY;
    }

    Token* newToken = memory;

    newToken->type = type;
    newToken->value = value;

    sprintf(newToken->text, "%s", text);

    ErrorCode error = stackPush(tokens, newToken);
    if (error != ERR_OK) return error;

    return ERR_OK;
}

static void skipSpaces(const char* sourceText, size_t* i){

    assert(sourceText);
    assert(i);

    while(sourceText[*i] && isspace(sourceText[*i])) (*i)++;
}

static void skipComments(const char* sourceText, size_t* i){

    assert(sourceText);
    assert(i);

    while(sourceText[*i] && sourceText[*i] != '\n') (*i)++;

    if(sourceText[*i] == '\n') (*i)++;
}

static bool readBrackets(stack_t* tokens, const char* sourceText, size_t* i){

    assert(tokens);
    assert(sourceText);
    assert(i);

    switch(sourceText[*i]){

        case '(':
            addToken(tokens, TOKEN_LBRACKET, "(", 0);
            break;

        case ')':
            addToken(tokens, TOKEN_RBRACKET, ")", 0);
            break;

        case '[':
            addToken(tokens, TOKEN_LSQUARE, "[", 0);
            break;

        case ']':
            addToken(tokens, TOKEN_RSQUARE, "]", 0);
            break;

        default:
            return false;
    }

    (*i)++;

    return true;
}

static void readComma(stack_t* tokens, const char* sourceText, size_t* i){

    assert(tokens);
    assert(sourceText);
    assert(i);

    addToken(tokens, TOKEN_COMMA, ",", 0);

    (*i)++;
}

static ErrorCode readDigit(stack_t* tokens, const char* sourceText, size_t* i){

    assert(tokens);
    assert(sourceText);
    assert(i);

    char* end = NULL;

    long long value = strtoll(sourceText + *i, &end, 10);

    if(isWordChar(*end)){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "Number with letters in the end", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    addToken(tokens, TOKEN_NUMBER, "number", value);

    *i = (size_t)(end - sourceText);

    return ERR_OK;
}

ErrorCode readWord(stack_t* tokens, const char* sourceText, size_t* i){

    assert(sourceText);
    assert(i);

    char word[TOKEN_TEXT_SIZE] = "";

    skipSpaces(sourceText, i);

    size_t j = 0;

    while (sourceText[*i] && isWordChar(sourceText[*i])){

        if (j < TOKEN_TEXT_SIZE - 1){

            word[j] = sourceText[*i];
            j++;
        }

        (*i)++;
    }

    word[j] = '\0';

    return addToken(tokens, TOKEN_IDENTIFIER, word, 0);
}

bool isWordChar(const char c){

    return ((unsigned char)c >= 128 || isalnum(c) || c == '_');
}

void dumpTokensArr(stack_t* tokens){

    assert(tokens);

    for (size_t i = 0; i < tokens->size; i++) {

        Token* token = tokens->data[i];

        printf("TYPE: %d | TEXT: %s | VALUE: %I64d\n", token->type, token->text, token->value);
    }
}
