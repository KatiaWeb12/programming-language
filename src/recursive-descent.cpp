size_t position = 0;

Node* parseProgram(stack_t* tokens){

    assert(tokens);

    position = 0;

    Node* root = NULL;

    while(!checkType(tokens, TOKEN_END)){

        Node* statement = parseStatement(tokens);
        if (statement == NULL) return NULL;

        root = appendChain(root, statement);
    }

    return root;
}

Node* parseStatement(stack_t* tokens){

    assert(tokens);

    if(match(tokens, "положить шпаргалку")) return getVar(tokens);

    if(match(tokens, "сдать задание")) return getPrint(tokens);

    if(match(tokens, "получить задание")) return getConsoleInput(tokens);

    if(match(tokens, "вернуть матпомощью")) return getReturn(tokens);

    if(match(tokens, "пока не отчислился")) return getWhile(tokens);

    if(match(tokens, "если повезёт")) return getCondition(tokens);

    if(match(tokens, "начать семестр")) return getFunction(tokens);

    if(match(tokens, "вызвать")) return parseCall(tokens);

    if(match(tokens, "открыть общагу")) return getShowWindow(tokens);

    if(match(tokens, "показать конспект")) return getDraw(tokens);

    if(match(tokens, "записать в конспект")) return getRamWrite(tokens);

    printf("Unknown instruction '%s'\n", currentToken(tokens)->text);
    abort();
}

static Node* parseAddSub(stack_t* tokens){

    assert(tokens);

    Node* left = parseMulDiv(tokens);

    while(true){

        OperatorType op;

        if(match(tokens, "добавить к стипендии")) op = OP_ADD;
        else if(match(tokens, "отнять у студента")) op = OP_SUB;
        else break;

        Node* right = parseMulDiv(tokens);

        left = createOperator(op, left, right);
    }

    return left;
}

static Node* parseMulDiv(stack_t* tokens){

    assert(tokens);

    Node* left = parsePrimary(tokens);

    while(true){

        OperatorType op;

        if (match(tokens, "умножить на долги")) op = OP_MUL;
        else if (match(tokens, "разделить между одногруппниками")) op = OP_DIV;
        else break;

        Node* right = parsePrimary(tokens);

        left = createOperator(op, left, right);
    }

    return left;
}

static Node* parsePrimary(stack_t* tokens){

    assert(tokens);

    if(match(tokens, "вызвать")) return parseCall(tokens);

    if(match(tokens, "подсмотреть в конспекте")) return getRamRead(tokens);

    if(match(tokens, "возвести в квадрат")) return parseMathFunction(tokens, OP_SQUARE);

    if(match(tokens, "синус")) return parseMathFunction(tokens, OP_SIN);

    if(match(tokens, "косинус")) return parseMathFunction(tokens, OP_COS);

    if(checkType(tokens, TOKEN_LBRACKET)){

        position++;

        Node* expression = parseAddSub(tokens);

        expectType(tokens, TOKEN_RBRACKET);

        return expression;
    }

    if(checkType(tokens, TOKEN_NUMBER)){

        Node* node = createNode(NODE_LITERAL);

        node->value = currentToken(tokens)->value;

        position++;

        return node;
    }

    if(checkType(tokens, TOKEN_IDENTIFIER)){

        Node* node = createNode(NODE_VARIABLE);

        strcpy(node->name, currentToken(tokens)->text);

        position++;

        return node;
    }

    printf("Expected number, variable or function call, got: %s\n", currentToken(tokens)->text);
    abort();
}

static Node* parseCall(stack_t* tokens){

    assert(tokens);

    Node* node = createNode(NODE_CALL);
    if(node == NULL) return NULL;

    readIdentifier(tokens, node->name);

    expect(tokens, "отмазки");

    node->left = parseArguments(tokens);

    expect(tokens, "закрыть сессию");

    return node;
}

static Node* parseArguments(stack_t* tokens){

    assert(tokens);

    Node* arguments = NULL;

    if(checkText(tokens, "закрыть сессию")) return NULL;

    arguments = appendChain(arguments, parseAddSub(tokens));

    while(checkType(tokens, TOKEN_COMMA)){

        position++;

        arguments = appendChain(arguments, parseAddSub(tokens));
    }

    return arguments;
}

static Node* parseBlock(stack_t* tokens, const char* endWord, const char* alternativeEndWord){

    assert(tokens);
    assert(endWord);

    Node* chain = NULL;

    while(!checkType(tokens, TOKEN_END)){

        if (checkText(tokens, endWord)) break;
        if (alternativeEndWord != NULL && checkText(tokens, alternativeEndWord)) break;

        Node* statement = parseStatement(tokens);
        if (statement == NULL) return NULL;

        chain = appendChain(chain, statement);
    }

    return chain;
}

static Node* parseMathFunction(stack_t* tokens, OperatorType op){

    assert(tokens);

    expectType(tokens, TOKEN_LBRACKET);

    Node* argument = parsePrimary(tokens);

    expectType(tokens, TOKEN_RBRACKET);

    return createOperator(op, argument, NULL);
}

static Node* getVar(stack_t* tokens){

    assert(tokens);

    Node* node = createNode(NODE_OPERATOR);

    node->op = OP_ASSIGN;

    node->left = parseAddSub(tokens);

    expect(tokens, "в");
    expect(tokens, "карман");

    readIdentifier(tokens, node->name);

    return node;
}

static Node* getPrint(stack_t* tokens){

    assert(tokens);

    Node* node = createNode(NODE_KEYWORD);

    node->keyword = KEYWORD_PRINT;

    node->left = parseAddSub(tokens);

    return node;
}

static Node* getConsoleInput(stack_t* tokens){

    assert(tokens);

    Node* node = createNode(NODE_KEYWORD);

    node->keyword = KEYWORD_INPUT;

    readIdentifier(tokens, node->name);

    return node;
}

static Node* getReturn(stack_t* tokens){

    assert(tokens);

    Node* node = createNode(NODE_KEYWORD);

    node->keyword = KEYWORD_RETURN;

    node->left = parseAddSub(tokens);

    return node;
}

static Node* getWhile(stack_t* tokens){

    assert(tokens);

    Node* node = createNode(NODE_KEYWORD);
    if(node == NULL) return NULL;

    node->keyword = KEYWORD_WHILE;

    Node* condition = parseAddSub(tokens);

    expect(tokens, "ботай");

    Node* body = parseBlock(tokens, "каникулы", NULL);

    expect(tokens, "каникулы");

    node->left = body;
    node->right = condition;

    return node;
}

static Node* getCondition(stack_t* tokens){

    assert(tokens);

    Node* node = createNode(NODE_KEYWORD);
    if (node == NULL) return NULL;

    node->keyword = KEYWORD_IF;

    Node* condition = parseAddSub(tokens);

    expect(tokens, "тогда");

    Node* trueBlock = parseBlock(tokens, "каникулы", "иначе");

    Node* falseBlock = NULL;

    if (match(tokens, "иначе")){

        falseBlock = parseBlock(tokens, "каникулы", NULL);
    }

    expect(tokens, "каникулы");

    if (falseBlock != NULL){

        Node* branch = createNode(NODE_KEYWORD);
        if (branch == NULL) return NULL;

        branch->keyword = KEYWORD_BRANCH;

        branch->left = trueBlock;
        branch->right = falseBlock;

        node->left = branch;
    }
    else{

        node->left = trueBlock;
    }

    node->right = condition;

    return node;
}

static Node* getFunction(stack_t* tokens){

    assert(tokens);

    Node* node = createNode(NODE_FUNCTION);
    if (node == NULL) return NULL;

    readIdentifier(tokens, node->name);

    expect(tokens, "задавальники");

    Node* parameters = NULL;

    if(!checkText(tokens, "ботай")){

        while(true){

            if(node->paramCount >= MAX_PARAMS){
                printf("Too many parameters in function\n");
                abort();
            }

            Node* parameter = createNode(NODE_VARIABLE);
            if(parameter == NULL) return NULL;

            readIdentifier(tokens, parameter->name);

            strcpy(node->params[node->paramCount], parameter->name);

            node->paramCount++;

            parameters = appendChain(parameters, parameter);

            if (!checkType(tokens, TOKEN_COMMA)) break;

            position++;
        }
    }

    expect(tokens, "ботай");

    node->left = parameters;
    node->right = parseBlock(tokens, "закрыть сессию", NULL);

    expect(tokens, "закрыть сессию");

    return node;
}

static Node* getRamWrite(stack_t* tokens){

    assert(tokens);

    expectType(tokens, TOKEN_LSQUARE);

    Node* address = parseAddSub(tokens);

    expectType(tokens, TOKEN_RSQUARE);

    expect(tokens, "значение");

    Node* value = parseAddSub(tokens);

    return createOperator(OP_RAM_WRITE, address, value);
}

static Node* getRamRead(stack_t* tokens){

    assert(tokens);

    expectType(tokens, TOKEN_LSQUARE);

    Node* address = parseAddSub(tokens);

    expectType(tokens, TOKEN_RSQUARE);

    return createOperator(OP_RAM_READ, address, NULL);
}

static Node* getShowWindow(stack_t* tokens){

    assert(tokens);

    Node* node = createNode(NODE_KEYWORD);
    if(node == NULL) return NULL;

    node->keyword = KEYWORD_SHOWWINDOW;

    return node;
}

static Node* getDraw(stack_t* tokens){

    assert(tokens);

    Node* node = createNode(NODE_KEYWORD);
    if(node == NULL) return NULL;

    node->keyword = KEYWORD_DRAW;

    return node;
}

static const Token* currentToken(stack_t* tokens){

    assert(tokens);

    return tokens->data[position];
}

static bool checkType(stack_t* tokens, int type){

    return currentToken(tokens)->type == type;
}

static bool checkText(stack_t* tokens, const char* word){

    assert(tokens);
    assert(word);

    size_t savedPosition = position;

    bool result = match(tokens, word);

    position = savedPosition;

    return result;
}

static bool match(stack_t* tokens, const char* phrase){

    assert(tokens);
    assert(phrase);

    size_t savedPosition = position;

    const char* ptr = phrase;

    while(*ptr != '\0'){

        while(*ptr && isspace(*ptr)) ptr++;

        if(*ptr == '\0') break;

        char word[TOKEN_TEXT_SIZE] = "";
        size_t j = 0;

        while (*ptr && !isspace(*ptr)){

            if (j >= TOKEN_TEXT_SIZE - 1){
                position = savedPosition;
                return false;
            }

            word[j++] = *ptr++;
        }

        word[j] = '\0';

        if (position >= tokens->size){
            position = savedPosition;
            return false;
        }

        Token* token = tokens->data[position];

        if (token == NULL || strcmp(token->text, word) != 0){

            position = savedPosition;
            return false;
        }

        position++;
    }

    return position > savedPosition;
}

static void expect(stack_t* tokens, const char* word){

    assert(tokens);
    assert(word);

    if(!match(tokens, word)){

        printf("Error: expected '%s', got '%s'\n", word, currentToken(tokens)->text);
        abort();
    }
}

static void expectType(stack_t* tokens, int type){

    if (!checkType(tokens, type)){

        printf("Error token type\n");
        abort();
    }

    position++;
}

static void readIdentifier(stack_t* tokens, char* destination){

    assert(tokens);

    expectType(tokens, TOKEN_IDENTIFIER);

    strcpy(destination, tokens->data[position - 1]->text);
}

static Node* createOperator(OperatorType op, Node* left, Node* right){

    Node* node = createNode(NODE_OPERATOR);

    node->op = op;

    node->left = left;
    node->right = right;

    return node;
}

static Node* appendChain(Node* chain, Node* itemValue){

    if (itemValue == NULL) return chain;
    if (chain == NULL) return itemValue;

    if (chain->type != NODE_CHAIN){

        Node* newChain = createNode(NODE_CHAIN);

        newChain->left = chain;
        newChain->right = itemValue;

        return newChain;
    }

    Node* current = chain;

    while (current->right != NULL && current->right->type == NODE_CHAIN){

        current = current->right;
    }

    if (current->right == NULL) current->right = itemValue;
    else{

        Node* newChain = createNode(NODE_CHAIN);

        newChain->left = current->right;
        newChain->right = itemValue;

        current->right = newChain;
    }

    return chain;
}
