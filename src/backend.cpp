ErrorCode backend(const BinaryTree_t* tree, const char* outputFile){

    assert(tree);
    assert(outputFile);

    BackendContext context = {};

    context.labelCounter = 0;
    context.variablesCount = 0;
    context.functionsCount = 0;
    context.loopCount = 0;

    ErrorCode error = collectFunctions(&context, tree->root);
    if(error != ERR_OK) return error;

    if(findFunction(&context, "main") == NULL){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "NULL main-function", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    for(size_t i = 0; i < context.functionsCount; i++){

        context.currentFunction = context.functions[i];

        error = registerVariables(&context, context.functions[i]);
        if(error != ERR_OK) return error;
    }

    context.output = NULL;
    FOPEN(context.output, outputFile, "w");

    error = generateProgram(&context);
    if(error != ERR_OK) return error;

    FCLOSE(context.output);

    printf("BACKEND: ASM generated successfully\n");

    return ERR_OK;
}

static size_t newLabel(BackendContext* context){

    return context->labelCounter++;
}

static void writeLabel(BackendContext* context, size_t label){

    fprintf(context->output, ":L%u\n", label);
}

static void writeCommand(BackendContext* context, const char* command){

    fprintf(context->output, "%s\n", command);
}

static void writeJump(BackendContext* context, const char* command, size_t label){

    fprintf(context->output, "%s L%u\n", command, label);
}

static size_t countChain(const Node* node){

    if(node == NULL) return 0;

    if(node->type != NODE_CHAIN) return 1;

    return countChain(node->left) + countChain(node->right);
}

static const Node* findFunction(const BackendContext* context, const char* name){

    assert(context);
    assert(name);

    for(size_t i = 0; i < context->functionsCount; i++){

        if(strcmp(context->functions[i]->name, name) == 0) return context->functions[i];
    }

    return NULL;
}

static ErrorCode collectFunctions(BackendContext* context, const Node* node){

    assert(context);

    if(node == NULL) return ERR_OK;

    if(node->type == NODE_CHAIN){

        ErrorCode error = collectFunctions(context, node->left);
        if(error != ERR_OK) return error;

        return collectFunctions(context, node->right);
    }

    if(node->type != NODE_FUNCTION){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "node->type != NODE_FUNCTION", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    if(context->functionsCount >= BACKEND_MAX_FUNCTIONS){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "Unknown function", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    if(findFunction(context, node->name) != NULL){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "Unknown function", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    context->functions[context->functionsCount++] = node;

    return ERR_OK;
}

static long long findVariable(const BackendContext* context, const char* name){

    for(size_t i = 0; i < context->variablesCount; i++){

        if(strcmp(context->variables[i].functionName, context->currentFunction->name) == 0 &&
            strcmp(context->variables[i].variableName, name) == 0){

            return (long long)context->variables[i].index;
        }
    }

    return -1;
}

static ErrorCode addVariable(BackendContext* context, const char* name){

    assert(context);
    assert(name);

    if(findVariable(context, name) >= 0) return ERR_OK;

    if(context->variablesCount >= BACKEND_MAX_VARIABLES){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "more than BACKEND_MAX_VARIABLES", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    BackendVariable* variable = &context->variables[context->variablesCount];

    strcpy(variable->functionName, context->currentFunction->name);
    strcpy(variable->variableName, name);

    variable->index = context->variablesCount + 1;
    context->variablesCount++;

    return ERR_OK;
}

static ErrorCode registerVariables(BackendContext* context, const Node* node){

    assert(context);

    if(node == NULL) return ERR_OK;

    ErrorCode error = ERR_OK;

    if(node->type == NODE_VARIABLE){

        error = addVariable(context, node->name);
        if(error != ERR_OK) return error;
    }

    if(node->type == NODE_OPERATOR && node->op == OP_ASSIGN){

        error = addVariable(context, node->name);
        if(error != ERR_OK) return error;
    }

    if(node->type == NODE_KEYWORD && node->keyword == KEYWORD_INPUT){

        error = addVariable(context, node->name);
        if(error != ERR_OK) return error;
    }

    if(node->type == NODE_FUNCTION){

        for(size_t i = 0; i < node->paramCount; i++){

            error = addVariable(context, node->params[i]);
            if(error != ERR_OK) return error;
        }
    }

    error = registerVariables(context, node->left);
    if(error != ERR_OK) return error;

    return registerVariables(context, node->right);
}

static ErrorCode getVariableOffset(const BackendContext* context, const char* name, long long* offset){

    assert(context);
    assert(name);
    assert(offset);

    long long index = findVariable(context, name);

    if (index < 0){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "Unknown function", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    *offset = index;

    return ERR_OK;
}

static ErrorCode loadVariable(BackendContext* context, const char* name){

    long long offset = 0;

    ErrorCode error = getVariableOffset(context, name, &offset);
    if(error != ERR_OK) return error;

    fprintf(context->output, "PUSH [RAX+%I64d]\n", offset);

    return ERR_OK;
}

static ErrorCode storeVariable(BackendContext* context, const char* name){

    assert(context);
    assert(name);

    long long offset = 0;

    ErrorCode error = getVariableOffset(context, name, &offset);
    if(error != ERR_OK) return error;

    fprintf(context->output, "POP [RAX+%I64d]\n", offset);

    return ERR_OK;
}

static ErrorCode writeArguments(BackendContext* context, const Node* node){

    assert(context);

    if(node == NULL) return ERR_OK;

    if(node->type == NODE_CHAIN){

        ErrorCode error = writeArguments(context, node->left);
        if(error != ERR_OK)return error;

        return writeArguments(context, node->right);
    }

    return writeExpression(context, node);
}

static ErrorCode writeCall(BackendContext* context, const Node* node){

    assert(context);
    assert(node);

    if(strcmp(node->name, "input") == 0){

        if(node->left != NULL){
            error_debug debugLogInfo = {};
            ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "NULL left child", ERR_INVALID_DATA);
            printErrorIntoConsole(&debugLogInfo);
            return ERR_INVALID_DATA;
        }

        writeCommand(context, "IN");

        return ERR_OK;
    }

    if(strcmp(node->name, "sqrt") == 0 || strcmp(node->name, "to_fp") == 0 || strcmp(node->name, "to_int") == 0){

        if(countChain(node->left) != 1){
            error_debug debugLogInfo = {};
            ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "ERR_INVALID_DATA", ERR_INVALID_DATA);
            printErrorIntoConsole(&debugLogInfo);
            return ERR_INVALID_DATA;
        }

        ErrorCode error = writeArguments(context, node->left);
        if(error != ERR_OK) return error;

        if(strcmp(node->name, "sqrt") == 0) writeCommand(context, "SQRT");

        else if(strcmp(node->name, "to_fp") == 0) writeCommand(context, "TO_FP");

        else writeCommand(context, "TO_INT");

        return ERR_OK;
    }

    const Node* function = findFunction(context, node->name);

    if(function == NULL){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "ERR_INVALID_DATA", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    if(countChain(node->left) != function->paramCount){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "ERR_INVALID_DATA", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    ErrorCode error = writeArguments(context, node->left);
    if(error != ERR_OK) return error;

    fprintf(context->output, "CALL F_%s\n", node->name);

    return ERR_OK;
}

static ErrorCode writeExpression(BackendContext* context, const Node* node){

    assert(context);
    assert(node);

    switch(node->type){

        case NODE_LITERAL:{
            fprintf(context->output, "PUSH %I64d\n", node->value);
            return ERR_OK;
        }

        case NODE_VARIABLE:
            return loadVariable(context, node->name);

        case NODE_CALL:
            return writeCall(context, node);

        case NODE_OPERATOR: {

            if(node->op == OP_ASSIGN){
                error_debug debugLogInfo = {};
                ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "node->op == OP_ASSIGN", ERR_INVALID_DATA);
                printErrorIntoConsole(&debugLogInfo);
                return ERR_INVALID_DATA;
            }

            if(node->left == NULL || node->right == NULL){
                error_debug debugLogInfo = {};
                ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "NULL left/right", ERR_INVALID_DATA);
                printErrorIntoConsole(&debugLogInfo);
                return ERR_INVALID_DATA;
            }

            ErrorCode error = writeExpression(context, node->right);
            if(error != ERR_OK) return error;

            error = writeExpression(context, node->left);
            if(error != ERR_OK) return error;

            switch(node->op){

                case OP_ADD:
                    writeCommand(context, "ADD");
                    break;

                case OP_SUB:
                    writeCommand(context, "SUB");
                    break;
                case OP_MUL:
                    writeCommand(context, "MUL");
                    break;

                case OP_DIV:
                    writeCommand(context, "DIV");
                    break;

                case OP_ASSIGN:
                    return ERR_INVALID_DATA;
                default:
                    return ERR_INVALID_DATA;
            }
            return ERR_OK;
        }
        case NODE_CHAIN:
        case NODE_KEYWORD:
        case NODE_FUNCTION:
            return ERR_INVALID_DATA;

        default:
            return ERR_INVALID_DATA;
    }
}

static ErrorCode writeAssignment(BackendContext* context, const Node* node){

    assert(context);
    assert(node);

    if(node->left == NULL){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "NULL left child", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    ErrorCode error = writeExpression(context, node->left);
    if(error != ERR_OK) return error;

    return storeVariable(context, node->name);
}

static ErrorCode writeIf(BackendContext* context, const Node* node){

    assert(context);
    assert(node);

    if(node->right == NULL){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "NULL right child", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    size_t elseLabel = newLabel(context);
    size_t endLabel = newLabel(context);

    ErrorCode error = writeExpression(context, node->right);
    if(error != ERR_OK) return error;

    writeCommand(context, "PUSH 0");
    writeJump(context, "JE", elseLabel);

    const Node* trueBlock = node->left;
    const Node* falseBlock = NULL;

    if(trueBlock != NULL && trueBlock->type == NODE_KEYWORD && trueBlock->keyword == KEYWORD_BRANCH){

        falseBlock = trueBlock->right;
        trueBlock = trueBlock->left;
    }

    error = writeStatement(context, trueBlock);
    if(error != ERR_OK) return error;

    if(falseBlock != NULL){

        writeJump(context, "JMP", endLabel);
        writeLabel(context, elseLabel);

        error = writeStatement(context, falseBlock);
        if(error != ERR_OK) return error;

        writeLabel(context, endLabel);
    }
    else writeLabel(context, elseLabel);

    return ERR_OK;
}

static ErrorCode writeWhile(BackendContext* context, const Node* node){

    assert(context);
    assert(node);

    if(node->right == NULL){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "NULL right child", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    size_t startLabel = newLabel(context);
    size_t endLabel = newLabel(context);

    writeLabel(context, startLabel);

    ErrorCode error = writeExpression(context, node->right);
    if(error != ERR_OK) return error;

    writeCommand(context, "PUSH 0");
    writeJump(context, "JE", endLabel);

    if(context->loopCount >= BACKEND_MAX_LOOPS){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, ">= BACKEND_MAX_LOOPS", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    context->loopStart[context->loopCount] = startLabel;
    context->loopEnd[context->loopCount] = endLabel;

    context->loopCount++;

    error = writeStatement(context, node->left);
    if(error != ERR_OK)return error;

    context->loopCount--;

    writeJump(context, "JMP", startLabel);
    writeLabel(context, endLabel);

    return ERR_OK;
}

static ErrorCode writeStatement(BackendContext* context, const Node* node){

    assert(context);

    if(node == NULL) return ERR_OK;

    switch(node->type){

        case NODE_CHAIN: {

            ErrorCode error = writeStatement(context, node->left);
            if(error != ERR_OK) return error;

            return writeStatement(context, node->right);
        }

        case NODE_OPERATOR:

            if(node->op == OP_ASSIGN) return writeAssignment(context, node);
            return ERR_INVALID_DATA;

        case NODE_CALL: {

            ErrorCode error = writeCall(context, node);
            if(error != ERR_OK) return error;

            writeCommand(context, "POP RBX");

            return ERR_OK;
        }

        case NODE_KEYWORD:

            switch(node->keyword){

                case KEYWORD_PRINT: {

                    ErrorCode error = writeExpression(context, node->left);
                    if(error != ERR_OK) return error;

                    writeCommand(context, "OUT");

                    return ERR_OK;
                }

                case KEYWORD_INPUT: {

                    writeCommand(context, "IN");

                    return storeVariable(context, node->name);
                }

                case KEYWORD_RETURN: {

                    if(node->left == NULL){
                        error_debug debugLogInfo = {};
                        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "NULL left child", ERR_INVALID_DATA);
                        printErrorIntoConsole(&debugLogInfo);
                        return ERR_INVALID_DATA;
                    }

                    ErrorCode error = writeExpression(context, node->left);
                    if(error != ERR_OK) return error;

                    writeCommand(context, "RET");

                    return ERR_OK;
                }

                case KEYWORD_IF:
                    return writeIf(context, node);

                case KEYWORD_WHILE:
                    return writeWhile(context, node);

                case KEYWORD_BRANCH:{
                    error_debug debugLogInfo = {};
                    ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "Unknown function", ERR_INVALID_DATA);
                    printErrorIntoConsole(&debugLogInfo);
                    return ERR_INVALID_DATA;
                }

                case KEYWORD_VAR: {

                    if(node->left == NULL){
                        error_debug debugLogInfo = {};
                        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "NULL left child", ERR_INVALID_DATA);
                        printErrorIntoConsole(&debugLogInfo);
                        return ERR_INVALID_DATA;
                    }

                    if(node->left->type != NODE_VARIABLE){
                        error_debug debugLogInfo = {};
                        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "!= NODE_VARIABLE", ERR_INVALID_DATA);
                        printErrorIntoConsole(&debugLogInfo);
                        return ERR_INVALID_DATA;
                    }

                    if(node->right == NULL){
                        error_debug debugLogInfo = {};
                        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "NULL right child", ERR_INVALID_DATA);
                        printErrorIntoConsole(&debugLogInfo);
                        return ERR_INVALID_DATA;
                    }

                    ErrorCode error = writeExpression(context, node->right);
                    if(error != ERR_OK) return error;

                    return storeVariable(context, node->left->name);
                }
                case KEYWORD_FUNCTION:
                    return ERR_INVALID_DATA;
                default:
                    return ERR_INVALID_DATA;
            }
        case NODE_LITERAL:
        case NODE_VARIABLE:
        case NODE_FUNCTION:
            return ERR_INVALID_DATA;
        default:
            return ERR_INVALID_DATA;
    }
}

static ErrorCode writeParameters(BackendContext* context, const Node* function){

    assert(context);
    assert(function);

    for(size_t i = function->paramCount; i > 0; i--){

        ErrorCode error = storeVariable(context, function->params[i - 1]);
        if(error != ERR_OK) return error;
    }

    return ERR_OK;
}

static ErrorCode writeFunction(BackendContext* context, const Node* function){

    assert(context);
    assert(function);
    assert(function->type == NODE_FUNCTION);

    context->currentFunction = function;

    fprintf(context->output, ":F_%s\n", function->name);

    ErrorCode error = writeParameters(context, function);
    if(error != ERR_OK) return error;

    error = writeStatement(context, function->right);
    if(error != ERR_OK) return error;

    writeCommand(context, "PUSH 0");
    writeCommand(context, "RET");

    return ERR_OK;
}

static ErrorCode generateProgram(BackendContext* context){

    assert(context);

    writeCommand(context, "JMP __start");

    for(size_t i = 0; i < context->functionsCount; i++){

        const Node* function = context->functions[i];

        ErrorCode error = writeFunction(context, function);
        if(error != ERR_OK) return error;
    }

    fprintf(context->output, ":__start\n");

    writeCommand(context, "PUSH 0");
    writeCommand(context, "POP RAX");

    writeCommand(context, "CALL F_main");

    writeCommand(context, "HLT");

    return ERR_OK;
}
