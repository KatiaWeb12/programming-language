ErrorCode frontend(BinaryTree_t* tree, const char* filename){

    assert(tree);
    assert(filename);

    if (tree->root == NULL){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "NULL Tree-root", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    stack_t functions = {};

    ErrorCode error = STACK_INIT(&functions, INITIAL_TOKEN_CAPACITY);
    if (error != ERR_OK){
        stackDestroy(&functions);
        return error;
    }

    error = collectFunctions(&functions, tree->root);
    if (error != ERR_OK){
        stackDestroy(&functions);
        return error;
    }

    if (functions.size == 0){
        stackDestroy(&functions);
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "0 functions in your code", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    error = searchForMainFunction(&functions);
    if (error != ERR_OK) {
        stackDestroy(&functions);
        return error;
    }

    FILE* file = NULL;
    FOPEN(file, filename, "wb");

    Header header = {};

    error = createFrontendFileHeader(file, &header);
    if (error != ERR_OK){
        FCLOSE(file);
        stackDestroy(&functions);
        return error;
    }

    error = writeFunctions(file, &functions, 0);

    FCLOSE(file);
    stackDestroy(&functions);

    return error;
}

static ErrorCode collectFunctions(stack_t* functions, Node* node){

    assert(functions);

    if (node == NULL) return ERR_OK;

    if (node->type == NODE_CHAIN){

        ErrorCode error = collectFunctions(functions, node->left);
        if (error != ERR_OK) return error;

        return collectFunctions(functions, node->right);
    }

    // На верхнем уровне разрешены только функции
    if (node->type != NODE_FUNCTION){

        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "FRONTEND: unexpected top-level node", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    return stackPush(functions, (Token*)node);
}

static ErrorCode collectChain(stack_t* array, Node* node){

    assert(array);

    if (node == NULL) return ERR_OK;

    if (node->type == NODE_CHAIN){

        ErrorCode error = collectChain(array, node->left);
        if (error != ERR_OK) return error;

        return collectChain(array, node->right);
    }

    return stackPush(array, (Token*)node);
}

static ErrorCode writeNodeData(FILE* file, const NodeData* data){

    assert(file);
    assert(data);

    if (fwrite(data, sizeof(NodeData), 1, file) != 1){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "Can't execute fwrite", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    return ERR_OK;
}

static FamilyStates getFamilyState(const Node* node){

    assert(node);

    bool hasLeft = node->left != NULL;
    bool hasRight = node->right != NULL;

    if (hasLeft && hasRight) return childboth;
    if (hasLeft) return childleft;
    if (hasRight) return childright;

    return childfree;
}

static long long findVariable(const FunctionContext* context, const char* name){

    assert(context);
    assert(name);

    for (size_t i = 0; i < context->variablesCount; i++){

        if (strcmp(context->variables[i], name) == 0) return (long long)i;
    }

    return -1;
}

static long long addVariable(FunctionContext* context, const char* name, bool initialized){

    assert(context);
    assert(name);

    long long existing = findVariable(context, name);

    if (existing >= 0){

        if (initialized) context->initialized[existing] = true;
        return existing;
    }

    if (context->variablesCount >= MAX_FRONTEND_VARIABLES) return -1;

    size_t index = context->variablesCount;

    sprintf(context->variables[index], "%s", name);

    context->initialized[index] = initialized;
    context->variablesCount++;

    return (long long)index;
}

static ErrorCode registerParameters(const Node* node, FunctionContext* context){

    assert(context);

    if (node == NULL) return ERR_OK;

    if (node->type == NODE_CHAIN){

        ErrorCode error = registerParameters(node->left, context);
        if (error != ERR_OK) return error;

        return registerParameters(node->right, context);
    }

    if (node->type != NODE_VARIABLE){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "NULL right child", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    if (addVariable(context, node->name, true) < 0){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "NULL right child", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }
    return ERR_OK;
}

static long long getFunctionIndex(const stack_t* functions, const char* name){

    assert(functions);
    assert(name);

    for (size_t i = 0; i < functions->size; i++){

        Node* function = (Node*)functions->data[i];

        if (strcmp(function->name, name) == 0) return (long long)i;
    }

    return -1;
}

static long long getCallIndex(const stack_t* functions, const char* name){

    assert(name);

    if (strcmp(name, "print") == 0) return 100;

    if (strcmp(name, "input") == 0) return 101;

    if (strcmp(name, "sqrt") == 0) return 102;

    if (strcmp(name, "to_fp") == 0) return 103;

    if (strcmp(name, "to_int") == 0) return 104;

    return getFunctionIndex(functions, name);
}

static ErrorCode writeVariable(FILE* file, long long index){

    assert(file);

    if (index < 0){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "Unknown variable", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    NodeData data = {};

    data.type = PT_variable;
    data.value = index;
    data.family_state = childfree;

    return writeNodeData(file, &data);
}

static ErrorCode writeCall(FILE* file, long long index, Node* arguments,
                            const stack_t* functions, FunctionContext* context){

    if (index < 0){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "Unknown function", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    NodeData data = {};

    data.type = PT_call;
    data.value = index;
    data.family_state = arguments != NULL ? childleft : childfree;

    ErrorCode error = writeNodeData(file, &data);
    if (error != ERR_OK) return error;

    if (arguments != NULL) return writeNode(file, arguments, functions, context);

    return ERR_OK;
}

static ErrorCode writeAssignment(FILE* file, const Node* node, const stack_t* functions, FunctionContext* context){

    assert(node);
    assert(context);
    assert(functions);

    if (node->left == NULL || node->name[0] == '\0'){

        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "NULL left child", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    long long index = findVariable(context, node->name);

    if (index < 0) index = addVariable(context, node->name, false);

    if (index < 0){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "Variable don't exist", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    bool declaration = !context->initialized[index];
    context->initialized[index] = true;

    NodeData data = {};

    data.family_state = childboth;

    if (declaration){

        data.type = PT_keyword;
        data.kw_type = KT_var;
    }
    else{

        data.type = PT_operator;
        data.op_type = OT_assign;
    }

    ErrorCode error = writeNodeData(file, &data);
    if (error != ERR_OK) return error;

    error = writeVariable(file, index);
    if (error != ERR_OK) return error;

    return writeNode(file, node->left, functions, context);
}

static ErrorCode writeInput(FILE* file, const Node* node, const stack_t* functions, FunctionContext* context){

    assert(node);
    assert(context);

    if (node->name[0] == '\0'){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "node->name[0] == '\0'", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    long long index = findVariable(context, node->name);

    if (index < 0) index = addVariable(context, node->name, false);

    if (index < 0){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "Variable don't exist", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    bool declaration = !context->initialized[index];
    context->initialized[index] = true;

    NodeData data = {};
    data.family_state = childboth;

    if (declaration){

        data.type = PT_keyword;
        data.kw_type = KT_var;
    }
    else{

        data.type = PT_operator;
        data.op_type = OT_assign;
    }

    ErrorCode error = writeNodeData(file, &data);
    if (error != ERR_OK) return error;

    error = writeVariable(file, index);
    if (error != ERR_OK) return error;

    return writeCall(file, 101, NULL, functions, context);
}

static ErrorCode writeSequence(FILE* file, const stack_t* array, size_t currentIndex, size_t count,
                                const stack_t* functions, FunctionContext* context){

    assert(file);
    assert(array);
    assert(functions);
    assert(context);

    if (count == 0) return ERR_OK;

    if (count == 1) return writeNode(file, (Node*)array->data[currentIndex], functions, context);

    NodeData data = {};

    data.type = PT_chain;
    data.family_state = childboth;

    ErrorCode error = writeNodeData(file, &data);
    if (error != ERR_OK) return error;

    error = writeNode(file, (Node*)array->data[currentIndex], functions, context);
    if (error != ERR_OK) return error;

    return writeSequence( file, array, currentIndex + 1, count - 1, functions, context);
}

static ErrorCode writeFunctions(FILE* file, stack_t* functions, size_t currentIndex){

    assert(file);
    assert(functions);

    size_t count = functions->size;

    if (currentIndex >= count) return ERR_OK;

    if (currentIndex == count - 1){

        return writeNode(file, (Node*)functions->data[currentIndex], functions, NULL);
    }

    NodeData data = {};

    data.type = PT_chain;
    data.family_state = childboth;

    ErrorCode error = writeNodeData(file, &data);
    if (error != ERR_OK) return error;

    error = writeNode(file, (Node*)functions->data[currentIndex], functions, NULL);
    if (error != ERR_OK) return error;

    return writeFunctions(file, functions, currentIndex + 1);
}

static ErrorCode writeNode(FILE* file, Node* node, const stack_t* functions, FunctionContext* context){

    assert(file);
    assert(functions);

    if (node == NULL) return ERR_OK;

    NodeData data = {};

    ErrorCode error = ERR_OK;

    switch (node->type){

        case NODE_LITERAL:

            data.type = PT_literal;
            data.value = node->value;
            data.family_state = childfree;
            return writeNodeData(file, &data);

        case NODE_VARIABLE: {

            if (context == NULL){
                error_debug debugLogInfo = {};
                ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "NULL variable context", ERR_INVALID_DATA);
                printErrorIntoConsole(&debugLogInfo);
                return ERR_INVALID_DATA;
            }

            long long index = findVariable(context, node->name);

            if (index < 0) index = addVariable(context, node->name, false);

            return writeVariable(file, index);
        }

        case NODE_OPERATOR:

            if (context == NULL){
                error_debug debugLogInfo = {};
                ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "NULL operator context", ERR_INVALID_DATA);
                printErrorIntoConsole(&debugLogInfo);
                return ERR_INVALID_DATA;
            }

            if (node->op == OP_ASSIGN) return writeAssignment(file,node,functions,context);

            data.type = PT_operator;
            data.family_state = childboth;

            data.op_type = (OpTypes)node->op;


            if (node->left == NULL || node->right == NULL){
                error_debug debugLogInfo = {};
                ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__,
                                    "OP node with null left/right", ERR_INVALID_DATA);
                printErrorIntoConsole(&debugLogInfo);
                return ERR_INVALID_DATA;
            }


            error = writeNodeData(file, &data);
            if (error != ERR_OK) return error;


            error = writeNode(file, node->left, functions, context);
            if (error != ERR_OK) return error;


            return writeNode(file, node->right, functions, context);

        case NODE_CHAIN: {

            stack_t sequence = {};

            error = STACK_INIT(&sequence, INITIAL_TOKEN_CAPACITY);
            if (error != ERR_OK) return error;

            error = collectChain(&sequence, node);

            if (error == ERR_OK){

                error = writeSequence(file, &sequence, 0, sequence.size, functions, context);
            }

            stackDestroy(&sequence);
            return error;
        }

        case NODE_CALL: {

            long long index = getCallIndex(functions, node->name);

            if (index < 0){

                printf("FRONTEND: unknown function %s\n", node->name);
                error_debug debugLogInfo = {};
                ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "", ERR_INVALID_DATA);
                printErrorIntoConsole(&debugLogInfo);
                return ERR_INVALID_DATA;
            }


            return writeCall(file, index, node->left, functions, context);
        }

        case NODE_FUNCTION: {

            FunctionContext localContext = {};

            error = registerParameters(node->left, &localContext);
            if (error != ERR_OK) return error;

            long long index = getFunctionIndex(functions, node->name);

            if (index < 0){
                error_debug debugLogInfo = {};
                ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "Unknown function", ERR_INVALID_DATA);
                printErrorIntoConsole(&debugLogInfo);
                return ERR_INVALID_DATA;
            }

            data.type = PT_keyword;
            data.kw_type = KT_fn;
            data.value = index;
            data.family_state = getFamilyState(node);

            error = writeNodeData(file, &data);
            if (error != ERR_OK) return error;

            if (node->left != NULL){

                error = writeNode(file, node->left, functions, &localContext);
                if (error != ERR_OK) return error;
            }

            if (node->right != NULL){

                error = writeNode(file, node->right, functions, &localContext);
                if (error != ERR_OK) return error;
            }

            return ERR_OK;
        }

        case NODE_KEYWORD:

            if (context == NULL){
                error_debug debugLogInfo = {};
                ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "NULL context", ERR_INVALID_DATA);
                printErrorIntoConsole(&debugLogInfo);
                return ERR_INVALID_DATA;
            }

            switch (node->keyword){

                case KEYWORD_IF:

                    if (node->right == NULL){
                        error_debug debugLogInfo = {};
                        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "NULL right node", ERR_INVALID_DATA);
                        printErrorIntoConsole(&debugLogInfo);
                        return ERR_INVALID_DATA;
                    }

                    data.type = PT_keyword;
                    data.kw_type = KT_if;
                    data.family_state = getFamilyState(node);

                    error = writeNodeData(file, &data);
                    if (error != ERR_OK) return error;

                    error = writeNode(file, node->left, functions, context);
                    if (error != ERR_OK) return error;

                    return writeNode(file, node->right, functions, context);

                case KEYWORD_WHILE:

                    if (node->right == NULL){
                        error_debug debugLogInfo = {};
                        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "NULL right child", ERR_INVALID_DATA);
                        printErrorIntoConsole(&debugLogInfo);
                        return ERR_INVALID_DATA;
                    }

                    data.type = PT_keyword;
                    data.kw_type = KT_while;
                    data.family_state = getFamilyState(node);

                    error = writeNodeData(file, &data);
                    if (error != ERR_OK) return error;

                    error = writeNode(file, node->left, functions, context);
                    if (error != ERR_OK) return error;

                    return writeNode(file, node->right, functions, context);

                case KEYWORD_RETURN:

                    if (node->left == NULL){
                        error_debug debugLogInfo = {};
                        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "NULL left child", ERR_INVALID_DATA);
                        printErrorIntoConsole(&debugLogInfo);
                        return ERR_INVALID_DATA;
                    }

                    data.type = PT_keyword;
                    data.kw_type = KT_return;
                    data.family_state = childleft;

                    error = writeNodeData(file, &data);
                    if (error != ERR_OK) return error;

                    return writeNode(file, node->left, functions, context);

                case KEYWORD_BRANCH:

                    data.type = PT_keyword;
                    data.kw_type = KT_branch;
                    data.family_state = getFamilyState(node);

                    error = writeNodeData(file, &data);
                    if (error != ERR_OK) return error;

                    error = writeNode(file, node->left, functions, context);
                    if (error != ERR_OK) return error;

                    return writeNode(file, node->right, functions, context);

                case KEYWORD_INPUT:

                    return writeInput(file, node, functions, context);

                case KEYWORD_PRINT:

                    return writeCall(file, 100, node->left, functions, context);

                case KEYWORD_FUNCTION:
                case KEYWORD_VAR: {
                    printf("FRONTEND: unsupported keyword %d\n", (int)node->keyword);
                    error_debug debugLogInfo = {};
                    ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "", ERR_INVALID_DATA);
                    printErrorIntoConsole(&debugLogInfo);
                    return ERR_INVALID_DATA;
                }

                default: {
                    printf("FRONTEND: unsupported keyword %d\n", (int)node->keyword);
                    error_debug debugLogInfo = {};
                    ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "", ERR_INVALID_DATA);
                    printErrorIntoConsole(&debugLogInfo);
                    return ERR_INVALID_DATA;
                }
            }

        default:
            printf("FRONTEND: unsupported node type %d\n", (int)node->type);
            error_debug debugLogInfo = {};
            ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "NULL right child", ERR_INVALID_DATA);
            printErrorIntoConsole(&debugLogInfo);
            return ERR_INVALID_DATA;
    }
}

static ErrorCode searchForMainFunction(stack_t* functions){

    assert(functions);

    size_t mainIndex = functions->size;

    for (size_t i = 0; i < functions->size; i++){

        Node* function = (Node*)functions->data[i];
        if (strcmp(function->name, "main") == 0){
            mainIndex = i;
            break;
        }
    }

    // Without main, the program does not meet the standard
    if (mainIndex == functions->size){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "FRONTEND: main not found", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    Node* mainFunction = (Node*)functions->data[mainIndex];

    // Main should not accept parameters
    if (mainFunction->paramCount != 0){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__,
                            "FRONTEND: main cannot have parameters", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    stackElem_t temp = functions->data[0];
    functions->data[0] = functions->data[mainIndex];
    functions->data[mainIndex] = temp;

    return ERR_OK;
}

static ErrorCode createFrontendFileHeader(FILE* file, Header* header){

    assert(header);
    assert(file);

    header->SIGNATURE = SIGNATURE_VALUE;
    header->version = CURRENT_VERSION;

    if (fwrite(header, sizeof(*header), 1, file) != 1){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "FRONTEND: fwrite error", ERR_INVALID_ARGUMENT);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_ARGUMENT;
    }

    return ERR_OK;
}
