ErrorCode frontend(BinaryTree_t* tree, const char* filename) {

    assert(tree);
    assert(filename);

    if (tree->root == NULL){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "ERR_INVALID_ARGUMENT", ERR_INVALID_ARGUMENT);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_ARGUMENT;
    }

    FrontendContext context = {};

    ErrorCode error = collectNames(&context, tree->root);
    if (error != ERR_OK) return error;

    FILE* file = NULL;
    FOPEN(file, filename, "wb");

    error = createFrontendFileHeader(file, &context);
    if(error != ERR_OK){
        FCLOSE(file);
        return error;
    }

    error = writeNames(file, &context);
    if(error != ERR_OK){
        FCLOSE(file);
        return error;
    }

    error = writeTree(file, tree->root, &context);

    // dumpTable(&context);

    FCLOSE(file);

    return error;
}

static ErrorCode collectNames(FrontendContext* context, const Node* node){

    assert(context);

    if(node == NULL) return ERR_OK;

    size_t index = 0;

    if(node->name[0] != '\0'){

        ErrorCode error = addName(context, node->name, &index);
        if(error != ERR_OK) return error;
    }

    ErrorCode error = collectNames(context, node->left);
    if(error != ERR_OK) return error;

    return collectNames(context, node->right);
}

static ErrorCode addName(FrontendContext* context, const char* name, size_t* index){

    assert(context);
    assert(name);
    assert(index);

    if (strlen(name) >= MAX_NAME_LENGTH){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "FRONTEND: fwrite error", ERR_INVALID_ARGUMENT);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_ARGUMENT;
    }

    for (size_t i = 0; i < context->namesCount; i++){

        if (strcmp(context->names[i], name) == 0){
            *index = i;
            return ERR_OK;
        }
    }

    if (context->namesCount >= MAX_NAMES){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "FRONTEND: fwrite error", ERR_INVALID_ARGUMENT);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_ARGUMENT;
    }

    *index = context->namesCount;

    strcpy(context->names[*index], name);

    context->namesCount++;

    return ERR_OK;
}

static ErrorCode createFrontendFileHeader(FILE* file, FrontendContext* context){

    assert(file);
    assert(context);

    Header header = {};

    header.SIGNATURE = SIGNATURE_VALUE;
    header.version = CURRENT_VERSION;
    header.name_count = context->namesCount;

    if (fwrite(&header, sizeof(header), 1, file) != 1){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "ERR_INVALID_DATA", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    return ERR_OK;
}

static ErrorCode writeNames(FILE* file, const FrontendContext* context){

    assert(file);
    assert(context);

    for(size_t i = 0; i < context->namesCount; i++){

        uint32_t length = strlen(context->names[i]);

        if(fwrite(&length, sizeof(length), 1, file) != 1){
            error_debug debugLogInfo = {};
            ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "FRONTEND: fwrite error", ERR_INVALID_DATA);
            printErrorIntoConsole(&debugLogInfo);
            return ERR_INVALID_DATA;
        }

        if(fwrite(context->names[i], sizeof(char), length, file) != length){
            error_debug debugLogInfo = {};
            ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "FRONTEND: fwrite error", ERR_INVALID_DATA);
            printErrorIntoConsole(&debugLogInfo);
            return ERR_INVALID_DATA;
        }
    }

    return ERR_OK;
}

static ErrorCode writeTree(FILE* file, Node* root, FrontendContext* context){

    assert(file);
    assert(root);
    assert(context);

    stack_t functions = {};

    ErrorCode error = STACK_INIT(&functions, INITIAL_TOKEN_CAPACITY);
    if(error != ERR_OK) return error;

    error = collectFunctions(&functions, root);
    if(error != ERR_OK){
        stackDestroy(&functions);
        return error;
    }

    error = searchForMainFunction(&functions);
    if(error != ERR_OK){
        stackDestroy(&functions);
        return error;
    }

    error = writeFunctions(file, &functions, context);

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

static ErrorCode searchForMainFunction(stack_t* functions){

    assert(functions);

    size_t mainIndex = functions->size;

    for(size_t i = 0; i < functions->size; i++){

        Node* function = (Node*)functions->data[i];
        if(strcmp(function->name, "main") == 0){
            mainIndex = i;
            break;
        }
    }

    if(mainIndex == functions->size){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "FRONTEND: main not found", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    Node* mainFunction = (Node*)functions->data[mainIndex];

    if(mainFunction->paramCount != 0){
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

static ErrorCode writeFunctions(FILE* file, stack_t* functions, const FrontendContext* frontend){

    assert(file);
    assert(functions);
    assert(frontend);

    size_t count = functions->size;

    for(size_t i = 0; i < count; i++){

        FunctionContext context = {};
        context.frontend = frontend;

        if(i != count - 1){

            NodeData data = {};

            data.type = PT_chain;
            data.family_state = childboth;

            ErrorCode error = writeNodeData(file, &data);
            if(error != ERR_OK) return error;
        }

        ErrorCode error = writeNode(file, (Node*)functions->data[i], functions, &context);
        if(error != ERR_OK) return error;
    }

    return ERR_OK;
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

static ErrorCode registerParameters(const Node* node, FunctionContext* context){

    assert(context);

    if(node == NULL) return ERR_OK;

    if(node->type == NODE_CHAIN){

        ErrorCode error = registerParameters(node->left, context);
        if(error != ERR_OK) return error;

        return registerParameters(node->right, context);
    }

    if(node->type != NODE_VARIABLE){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__,"Invalid parameter", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    long long index = findNameIndex(context->frontend, node->name);

    if(index < 0){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__,"Invalid parameter", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    context->initialized[index] = true;

    return ERR_OK;
}

static long long getFunctionIndex(const stack_t* functions, const char* name){

    assert(functions);
    assert(name);

    for (size_t i = 0; i < functions->size; i++){

        Node* function = (Node*)functions->data[i];

        if (strcmp(function->name, name) == 0) return encodeFunctionIndex(i);
    }

    return -1;
}

static ErrorCode writeNode(FILE* file, Node* node, const stack_t* functions, FunctionContext* context){

    assert(file);
    assert(functions);

    if (node == NULL) return ERR_OK;

    NodeData data = {};

    switch (node->type){

        case NODE_LITERAL:
            return writeLiteralNode(file, node, &data);

        case NODE_VARIABLE:
            return writeVariableNode(file, node, context);

        case NODE_OPERATOR:
            return writeOperator(file, context, &data, node, functions);

        case NODE_CHAIN:
            return writeChain(file, context, node, functions);

        case NODE_CALL:
            return writeCallNode(file, context, node, functions);

        case NODE_FUNCTION:
            return writeFuncNode(file, context, node, functions, &data);

        case NODE_KEYWORD:
            return writeKeywordNode(file, context, node, functions, &data);

        default:
            printf("FRONTEND: unsupported node type %d\n", (int)node->type);
            error_debug debugLogInfo = {};
            ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "NULL right child", ERR_INVALID_DATA);
            printErrorIntoConsole(&debugLogInfo);
            return ERR_INVALID_DATA;
    }
}

static ErrorCode writeLiteralNode(FILE* file, Node* node, NodeData* data){

    assert(data);
    assert(node);
    assert(file);

    data->type = PT_literal;
    data->value = node->value;
    data->family_state = childfree;
    return writeNodeData(file, data);
}

static ErrorCode writeVariableNode(FILE* file, Node* node, FunctionContext* context){

    assert(file);
    assert(node);
    assert(context);

    long long index = findNameIndex(context->frontend, node->name);

    if (index < 0 || !context->initialized[index]){

        printf("FRONTEND: uninitialized variable '%s'\n", node->name);
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "Uninitialized variable", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    return writeVariable(file, index);
}

static ErrorCode writeVariable(FILE* file, long long index){

    assert(file);

    if (index < 0){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "ERR_INVALID_DATA", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    NodeData data = {};

    data.type = PT_variable;
    data.value = index + RESERVED_INDEXES;
    data.family_state = childfree;

    return writeNodeData(file, &data);
}

static ErrorCode writeOperator(FILE* file, FunctionContext* context, NodeData* data,
                                Node* node, const stack_t* functions){

    assert(context);
    assert(data);
    assert(node);
    assert(functions);
    assert(file);

    if (node->op == OP_ASSIGN) return writeAssignment(file, node, functions, context);

    if(!checkOperatorChildren(node)){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "Invalid operator children", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    data->type = PT_operator;
    data->op_type = node->op;
    data->family_state = getFamilyState(node);

    ErrorCode error = writeNodeData(file, data);
    if (error != ERR_OK) return error;

    error = writeNode(file, node->left, functions, context);
    if (error != ERR_OK) return error;

    return writeNode(file, node->right, functions, context);
}

static ErrorCode writeChain(FILE* file, FunctionContext* context, Node* node, const stack_t* functions){

    assert(context);
    assert(node);
    assert(functions);
    assert(file);

    stack_t sequence = {};

    ErrorCode error = STACK_INIT(&sequence, INITIAL_TOKEN_CAPACITY);
    if (error != ERR_OK) return error;

    error = collectChain(&sequence, node);
    if (error == ERR_OK) error = writeSequence(file, &sequence, sequence.size, functions, context);

    stackDestroy(&sequence);
    return error;
}

static ErrorCode writeSequence(FILE* file, const stack_t* array, size_t count,
                                const stack_t* functions, FunctionContext* context){

    assert(file);
    assert(array);
    assert(functions);
    assert(context);

    for(size_t i = 0; i < count; i++){

        if(i != count - 1){

            NodeData data = {};

            data.type = PT_chain;
            data.family_state = childboth;

            ErrorCode error = writeNodeData(file, &data);
            if(error != ERR_OK) return error;
        }

        ErrorCode error = writeNode(file, (Node*)array->data[i], functions, context);

        if(error != ERR_OK) return error;
    }

    return ERR_OK;
}

static ErrorCode collectChain(stack_t* array, Node* node){

    assert(array);

    if(node == NULL) return ERR_OK;

    if(node->type == NODE_CHAIN){

        ErrorCode error = collectChain(array, node->left);
        if (error != ERR_OK) return error;

        return collectChain(array, node->right);
    }

    return stackPush(array, (Token*)node);
}

static ErrorCode writeCallNode(FILE* file, FunctionContext* context, Node* node, const stack_t* functions){

    assert(context);
    assert(node);
    assert(functions);
    assert(file);

    long long index = getCallIndex(functions, node->name);

    if (index == -1){

        printf("FRONTEND: unknown function %s\n", node->name);
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    return writeCall(file, index, node->left, functions, context);
}

static ErrorCode writeFuncNode(FILE* file, FunctionContext* context, Node* node,
                            const stack_t* functions, NodeData* data){

    assert(context);
    assert(node);
    assert(functions);
    assert(file);
    assert(data);

    FunctionContext localContext = {};
    localContext.frontend = context->frontend;

    ErrorCode error = registerParameters(node->left, &localContext);
    if (error != ERR_OK) return error;

    long long index = getFunctionIndex(functions, node->name);

    if (index < 0){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "Unknown function", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    data->type = PT_keyword;
    data->kw_type = KT_fn;
    data->value = index;
    data->family_state = getFamilyState(node);

    error = writeNodeData(file, data);
    if (error != ERR_OK) return error;

    error = writeNode(file, node->left, functions, &localContext);
    if(error != ERR_OK) return error;

    return writeNode(file, node->right, functions, &localContext);
}

static ErrorCode writeKeywordNode(FILE* file, FunctionContext* context, Node* node,
                                const stack_t* functions, NodeData* data){

    assert(context);
    assert(node);
    assert(functions);
    assert(file);
    assert(data);

    ErrorCode error = ERR_OK;

    switch(node->keyword){

        case KEYWORD_IF:

            assert(node->right);

            data->type = PT_keyword;
            data->kw_type = KT_if;
            data->family_state = getFamilyState(node);

            error = writeNodeData(file, data);
            if (error != ERR_OK) return error;

            error = writeNode(file, node->left, functions, context);
            if (error != ERR_OK) return error;

            return writeNode(file, node->right, functions, context);

        case KEYWORD_WHILE:

            assert(node->right);

            data->type = PT_keyword;
            data->kw_type = KT_while;
            data->family_state = getFamilyState(node);

            error = writeNodeData(file, data);
            if (error != ERR_OK) return error;

            error = writeNode(file, node->left, functions, context);
            if (error != ERR_OK) return error;

            return writeNode(file, node->right, functions, context);

        case KEYWORD_RETURN:

            assert(node->left);

            data->type = PT_keyword;
            data->kw_type = KT_return;
            data->family_state = childleft;

            error = writeNodeData(file, data);
            if (error != ERR_OK) return error;

            return writeNode(file, node->left, functions, context);

        case KEYWORD_BRANCH:

            data->type = PT_keyword;
            data->kw_type = KT_branch;
            data->family_state = getFamilyState(node);

            error = writeNodeData(file, data);
            if (error != ERR_OK) return error;

            error = writeNode(file, node->left, functions, context);
            if (error != ERR_OK) return error;

            return writeNode(file, node->right, functions, context);

        case KEYWORD_INPUT:

            return writeInput(file, node, functions, context);

        case KEYWORD_PRINT:

            return writeCall(file, FUNC_PRINT, node->left, functions, context);

        case KEYWORD_SHOWWINDOW:

            data->type = PT_keyword;
            data->kw_type = KT_showwindow;
            data->family_state = childfree;

            return writeNodeData(file, data);

        case KEYWORD_DRAW:

            data->type = PT_keyword;
            data->kw_type = KT_draw;
            data->family_state = childfree;

            return writeNodeData(file, data);

        case KEYWORD_FUNCTION:
        case KEYWORD_VAR:
        default: {
            printf("FRONTEND: unsupported keyword %d\n", (int)node->keyword);
            error_debug debugLogInfo = {};
            ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "", ERR_INVALID_DATA);
            printErrorIntoConsole(&debugLogInfo);
            return ERR_INVALID_DATA;
        }
    }
}

static ErrorCode writeCall(FILE* file, long long index, Node* arguments,
                            const stack_t* functions, FunctionContext* context){

    if(index == -1){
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
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__,
                            "Invalid assignment", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);

        return ERR_INVALID_DATA;
    }

    long long index = findNameIndex(context->frontend, node->name);

    if (index < 0) return ERR_INVALID_DATA;

    bool declaration = !context->initialized[index];

    NodeData data = {};

    data.family_state = childboth;

    if (declaration){

        data.type = PT_keyword;
        data.kw_type = KT_var;
    }
    else{

        data.type = PT_operator;
        data.op_type = OP_ASSIGN;
    }

    ErrorCode error = writeNodeData(file, &data);
    if (error != ERR_OK) return error;

    error = writeVariable(file, index);
    if (error != ERR_OK) return error;

    error = writeNode(file, node->left, functions, context);
    if (error != ERR_OK) return error;

    context->initialized[index] = true;

    return ERR_OK;
}

static ErrorCode writeInput(FILE* file, const Node* node, const stack_t* functions, FunctionContext* context){

    assert(node);
    assert(context);

    if (node->name[0] == '\0'){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "ERR_INVALID_DATA", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    long long index = findNameIndex(context->frontend, node->name);

    if (index < 0){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "ERR_INVALID_DATA", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    bool declaration = !context->initialized[index];

    NodeData data = {};

    data.family_state = childboth;

    if(declaration){

        data.type = PT_keyword;
        data.kw_type = KT_var;
    }
    else{

        data.type = PT_operator;
        data.op_type = OP_ASSIGN;
    }

    ErrorCode error = writeNodeData(file, &data);
    if(error != ERR_OK) return error;

    error = writeVariable(file, index);
    if(error != ERR_OK) return error;

    error = writeCall(file, FUNC_INPUT, NULL, functions, context);
    if(error != ERR_OK) return error;

    context->initialized[index] = true;

    return ERR_OK;
}

static long long getCallIndex(const stack_t* functions, const char* name){

    assert(functions);
    assert(name);

    if (strcmp(name, "print") == 0) return FUNC_PRINT;
    if (strcmp(name, "input") == 0) return FUNC_INPUT;
    if (strcmp(name, "sqrt") == 0) return FUNC_SQRT;
    if (strcmp(name, "to_fp") == 0) return FUNC_TO_FP;
    if (strcmp(name, "to_int") == 0) return FUNC_TO_INT;

    return getFunctionIndex(functions, name);
}

static long long findNameIndex(const FrontendContext* context, const char* name){

    assert(context);
    assert(name);

    for(size_t i = 0; i < context->namesCount; i++) {

        if (strcmp(context->names[i], name) == 0) return (long long)i;
    }

    return -1;
}

static bool checkOperatorChildren(const Node* node){

    assert(node);

    switch(node->op){

        case OP_SQUARE:
        case OP_SIN:
        case OP_COS:
        case OP_RAM_READ:

            return node->left != NULL && node->right == NULL;

        case OP_ADD:
        case OP_SUB:
        case OP_MUL:
        case OP_DIV:
        case OP_RAM_WRITE:

            return node->left != NULL && node->right != NULL;

        case OP_ASSIGN:
            return false;
        default:
            return false;
    }
}

static long long encodeFunctionIndex(size_t index){

    if(index == 0) return 0;

    return (long long)(RESERVED_INDEXES + index - 1);
}

static void dumpTable(FrontendContext* context){

    assert(context);

    printf("Names table\n");

    for(size_t i = 0; i < context->namesCount; i++){

        printf("%u %s\n", i, context->names[i]);
    }

    putchar('\n');
}
