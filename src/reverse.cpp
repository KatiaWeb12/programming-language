#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "../headers/reverse.h"

int main(int argc, char** argv){

    if(argc != 3){

        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "REVERSE: Invalid argument", ERR_INVALID_ARGUMENT);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_ARGUMENT;
    }

    return defrontend(argv[1], argv[2]);
}

ErrorCode defrontend(const char* inputFile, const char* outputFile){

    assert(inputFile);
    assert(outputFile);

    DefrontendContext* context = (DefrontendContext*)calloc(1, sizeof(DefrontendContext));
    if(context == NULL){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "REVERSE: Cannot allocate memory", ERR_OUT_OF_MEMORY);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_OUT_OF_MEMORY;
    }

    FILE* file = NULL;
    FOPEN(file, inputFile, "rb");

    Header header = {};

    ErrorCode error = readHeader(file, &header);
    if(error != ERR_OK){
        fclose(file);
        free(context);
        return error;
    }

    context->namesCount = header.name_count;

    error = readNames(file, context);
    if(error != ERR_OK){
        fclose(file);
        free(context);
        return error;
    }

    Node* root = NULL;
    error = readNode(file, context, &root, 0);
    if(error != ERR_OK){
        fclose(file);
        free(context);
        return error;
    }

    FCLOSE(file);

    error = collectFunctions(context, root);
    if(error != ERR_OK){
        destroyNode(root);
        free(context);
        return error;
    }

    error = mapFunctions(context);
    if(error != ERR_OK){
        destroyNode(root);
        free(context);
        return error;
    }

    context->output = NULL;
    FOPEN(context->output, outputFile, "wb");

    error = writeStatement(context, root, 0);
    if(error != ERR_OK){
        fclose(context->output);
        destroyNode(root);
        free(context);
        return error;
    }

    destroyNode(root);
    free(context);

    return ERR_OK;
}

static ErrorCode readHeader(FILE* file, Header* header){

    assert(file);
    assert(header);

    if(fread(header, sizeof(*header), 1, file) != 1){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "REVERSE: Invalid binary format", ERR_INVALID_FORMAT);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_FORMAT;
    }

    if(header->SIGNATURE != 1488 || header->version != 0x10 || header->name_count > MAX_NAMES){
           error_debug debugLogInfo = {};
           ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "REVERSE: Invalid data", ERR_INVALID_DATA);
           printErrorIntoConsole(&debugLogInfo);
           return ERR_INVALID_DATA;
       }

    return ERR_OK;
}

static ErrorCode readNames(FILE* file, DefrontendContext* context){

    assert(file);
    assert(context);

    for(size_t i = 0; i < context->namesCount; i++){

        uint32_t length = 0;
        if(fread(&length, sizeof(length), 1, file) != 1){
            error_debug debugLogInfo = {};
            ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "REVERSE: Invalid binary format", ERR_INVALID_FORMAT);
            printErrorIntoConsole(&debugLogInfo);
            return ERR_INVALID_FORMAT;
        }

        if(length == 0 || length >= MAX_NAME_LENGTH){
            error_debug debugLogInfo = {};
            ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "REVERSE: Invalid data", ERR_INVALID_DATA);
            printErrorIntoConsole(&debugLogInfo);
            return ERR_INVALID_DATA;
        }

        if(fread(context->names[i], sizeof(char), length, file) != length){
            error_debug debugLogInfo = {};
            ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "REVERSE: Invalid binary format", ERR_INVALID_FORMAT);
            printErrorIntoConsole(&debugLogInfo);
            return ERR_INVALID_FORMAT;
        }

        context->names[i][length] = '\0';
    }

    return ERR_OK;
}

static ErrorCode readNode(FILE* file, DefrontendContext* context, Node** result, size_t depth){

    assert(file);
    assert(context);
    assert(result);

    *result = NULL;

    if(depth >= MAX_DEPTH || context->nodesCount >= MAX_NODES){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "REVERSE: Cannot read node", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    Node* memory = (Node*)calloc(1, sizeof(Node));
    if(memory == NULL){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "REVERSE: Cannot read node", ERR_OUT_OF_MEMORY);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_OUT_OF_MEMORY;
    }

    Node* node = memory;

    context->nodesCount++;

    if(fread(&node->data, sizeof(NodeData), 1, file) != 1){
        free(node);
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "REVERSE: Cannot read node", ERR_INVALID_FORMAT);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_FORMAT;
    }

    if(node->data.family_state & childleft){
        ErrorCode error = readNode(file, context, &node->left, depth + 1);
        if(error != ERR_OK){
            destroyNode(node);
            return error;
        }
    }

    if(node->data.family_state & childright){
        ErrorCode error = readNode(file, context, &node->right, depth + 1);
        if(error != ERR_OK){
            destroyNode(node);
            return error;
        }
    }

    *result = node;

    return ERR_OK;
}

static void destroyNode(Node* node){

    if(node == NULL) return;

    destroyNode(node->left);
    destroyNode(node->right);
    free(node);
}

static const char* getVariableName(const DefrontendContext* context, const Node* node){

    assert(context);

    if(node == NULL) return NULL;

    return context->names[node->data.value - RESERVED_INDEXES];
}

static ErrorCode collectFunctions(DefrontendContext* context, const Node* node){

    assert(context);
    if(node == NULL) return ERR_OK;

    if(node->data.type == PT_variable){
        if(getVariableName(context, node) == NULL){
            error_debug debugLogInfo = {};
            ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "REVERSE: Invalid data", ERR_INVALID_DATA);
            printErrorIntoConsole(&debugLogInfo);
            return ERR_INVALID_DATA;
        }
        context->variables[node->data.value - RESERVED_INDEXES] = 1;
    }

    if(node->data.type == PT_keyword && node->data.operation == KT_fn){

        context->functions[context->functionsCount++].index = node->data.value;
    }

    ErrorCode error = collectFunctions(context, node->left);
    if(error != ERR_OK) return error;

    return collectFunctions(context, node->right);
}

static const char* getFunctionName(const DefrontendContext* context, int64_t index){

    assert(context);

    for(size_t i = 0; i < context->functionsCount; i++){

        if(context->functions[i].index == index) return context->functions[i].name;
    }

    return NULL;
}

static ErrorCode mapFunctions(DefrontendContext* context){

    assert(context);

    size_t candidates[MAX_NAMES] = {};
    size_t candidateCount = 0;

    for(size_t i = 0; i < context->namesCount; i++){

        const char* name = context->names[i];

        if(!context->variables[i] && strcmp(name, "main") && strcmp(name, "print") &&
           strcmp(name, "input") && strcmp(name, "sqrt") && strcmp(name, "to_fp") && strcmp(name, "to_int")){

            candidates[candidateCount++] = i;
        }
    }

    for(size_t i = 0; i < context->functionsCount; i++){
        for(size_t j = i + 1; j < context->functionsCount; j++){

            if(context->functions[j].index < context->functions[i].index){

                Function temp = context->functions[i];
                context->functions[i] = context->functions[j];
                context->functions[j] = temp;
            }
        }
    }

    if(context->functionsCount == 0 || context->functions[0].index != 0){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "REVERSE: Invalid data", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    strcpy(context->functions[0].name, "main");

    for(size_t i = 1; i < context->functionsCount; i++){

        Function* function = &context->functions[i];

        if(candidateCount == context->functionsCount - 1){
            strcpy(function->name, context->names[candidates[i - 1]]);
        }
        else{
            sprintf(function->name, "restoredFunction%I64d", (long long)function->index);
        }
    }

    return ERR_OK;
}

static ErrorCode writeArguments(DefrontendContext* context, const Node* node){

    if(node == NULL) return ERR_OK;

    if(node->data.type == PT_chain){

        ErrorCode error = writeArguments(context, node->left);
        if(error != ERR_OK) return error;

        fprintf(context->output, ", ");

        return writeArguments(context, node->right);
    }

    return writeExpression(context, node);
}

static ErrorCode writeCall(DefrontendContext* context, const Node* node){

    assert(context);
    assert(node);

    const char* builtins[] = {"", "print", "input", "sqrt", "to_fp", "to_int"};
    const char* name = NULL;

    if(node->data.value >= FUNC_PRINT && node->data.value <= FUNC_TO_INT) name = builtins[node->data.value];

    else name = getFunctionName(context, node->data.value);
    if(name == NULL){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "REVERSE: Invalid data", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    fprintf(context->output, "вызвать %s отмазки ", name);

    ErrorCode error = writeArguments(context, node->left);
    if(error != ERR_OK) return error;

    fprintf(context->output, " закрыть сессию");

    return ERR_OK;
}

static ErrorCode writeExpression(DefrontendContext* context, const Node* node){

    assert(context);
    assert(node);

    FILE* file = context->output;

    const char* operators[] = {" добавить к стипендии ", " отнять у студента ",
                            " умножить на долги ", " разделить между одногруппниками "};
    const char* unary[] = {"возвести в квадрат ", "синус ", "косинус "};

    switch(node->data.type){
        case PT_literal:
            fprintf(file, "%I64d", (long long)node->data.value);
            return ERR_OK;

        case PT_variable: {
            const char* name = getVariableName(context, node);
            if(name == NULL){
                error_debug debugLogInfo = {};
                ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "REVERSE: Invalid data", ERR_INVALID_DATA);
                printErrorIntoConsole(&debugLogInfo);
                return ERR_INVALID_DATA;
            }
            fprintf(file, "%s", name);
            return ERR_OK;
        }

        case PT_call:
            return writeCall(context, node);

        case PT_operator:
            break;

        default:
            error_debug debugLogInfo = {};
            ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "REVERSE: Invalid data", ERR_INVALID_DATA);
            printErrorIntoConsole(&debugLogInfo);
            return ERR_INVALID_DATA;
    }

    if(node->data.operation <= OP_DIV){

        fprintf(file, "(");

        ErrorCode error = writeExpression(context, node->left);
        if(error != ERR_OK) return error;

        fprintf(file, "%s", operators[node->data.operation]);

        error = writeExpression(context, node->right);
        if(error != ERR_OK) return error;

        fprintf(file, ")");
    }
    else if(node->data.operation == OP_RAM_READ){

        fprintf(file, "подсмотреть в конспекте [");

        ErrorCode error = writeExpression(context, node->left);
        if(error != ERR_OK) return error;

        fprintf(file, "]");
    }
    else if(node->data.operation >= OP_SQUARE && node->data.operation <= OP_COS){

        fprintf(file, "%s(", unary[node->data.operation - OP_SQUARE]);

        ErrorCode error = writeExpression(context, node->left);
        if(error != ERR_OK) return error;

        fprintf(file, ")");
    }
    else{
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "REVERSE: Invalid data", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    return ERR_OK;
}

static void writeIndent(FILE* file, size_t indent){

    assert(file);
    for(size_t i = 0; i < indent; i++) fprintf(file, "    ");
}

static ErrorCode writeAssignment(DefrontendContext* context, const Node* node){

    assert(context);

    const char* name = getVariableName(context, node->left);
    if(name == NULL){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "REVERSE: Invalid data", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    if(node->right && node->right->data.type == PT_call && node->right->data.value == FUNC_INPUT){

        fprintf(context->output, "получить задание %s\n", name);
        return ERR_OK;
    }

    fprintf(context->output, "положить шпаргалку ");

    ErrorCode error = writeExpression(context, node->right);
    if(error != ERR_OK) return error;

    fprintf(context->output, " в карман %s\n", name);

    return ERR_OK;
}

static ErrorCode writeFunction(DefrontendContext* context, const Node* node, size_t indent){

    const char* name = getFunctionName(context, node->data.value);
    if(name == NULL){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "REVERSE: Invalid data", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    fprintf(context->output, "начать семестр %s задавальники ", name);

    ErrorCode error = writeArguments(context, node->left);
    if(error != ERR_OK) return error;

    fprintf(context->output, " ботай\n");

    error = writeStatement(context, node->right, indent + 1);
    if(error != ERR_OK) return error;

    writeIndent(context->output, indent);

    fprintf(context->output, "закрыть сессию\n\n");

    return ERR_OK;
}

static ErrorCode writeCondition(DefrontendContext* context, const Node* node, size_t indent){

    assert(context);

    FILE* file = context->output;

    fprintf(file, "если повезёт ");

    ErrorCode error = writeExpression(context, node->right);
    if(error != ERR_OK) return error;

    fprintf(file, " тогда\n");

    const Node* branch = node->left;

    if(branch && branch->data.type == PT_keyword && branch->data.operation == KT_branch){

        error = writeStatement(context, branch->left, indent + 1);
        if(error != ERR_OK) return error;

        writeIndent(file, indent);

        fprintf(file, "иначе\n");

        error = writeStatement(context, branch->right, indent + 1);
    }
    else error = writeStatement(context, branch, indent + 1);

    if(error != ERR_OK) return error;

    writeIndent(file, indent);

    fprintf(file, "каникулы\n");

    return ERR_OK;
}

static ErrorCode writeWhile(DefrontendContext* context, const Node* node, size_t indent){

    assert(context);

    FILE* file = context->output;

    fprintf(file, "пока не отчислился ");

    ErrorCode error = writeExpression(context, node->right);
    if(error != ERR_OK) return error;

    fprintf(file, " ботай\n");

    error = writeStatement(context, node->left, indent + 1);
    if(error != ERR_OK) return error;

    writeIndent(file, indent);

    fprintf(file, "каникулы\n");

    return ERR_OK;
}

static ErrorCode writeStatement(DefrontendContext* context, const Node* node, size_t indent){

    assert(context);
    if(node == NULL) return ERR_OK;

    FILE* file = context->output;
    if(node->data.type == PT_chain){

        ErrorCode error = writeStatement(context, node->left, indent);
        if(error != ERR_OK) return error;

        return writeStatement(context, node->right, indent);
    }

    writeIndent(file, indent);

    if((node->data.type == PT_keyword && node->data.operation == KT_var) ||
       (node->data.type == PT_operator && node->data.operation == OP_ASSIGN)) return writeAssignment(context, node);

    if(node->data.type == PT_call){

        ErrorCode error = ERR_OK;

        if(node->data.value == FUNC_PRINT){
            fprintf(file, "сдать задание ");
            error = writeExpression(context, node->left);
        }
        else error = writeCall(context, node);

        if(error != ERR_OK) return error;

        fprintf(file, "\n");
        return ERR_OK;
    }

    if(node->data.type == PT_operator && node->data.operation == OP_RAM_WRITE){

        fprintf(file, "записать в конспект [");

        ErrorCode error = writeExpression(context, node->left);
        if(error != ERR_OK) return error;

        fprintf(file, "] значение ");

        error = writeExpression(context, node->right);
        if(error != ERR_OK) return error;

        fprintf(file, "\n");
        return ERR_OK;
    }

    if(node->data.type != PT_keyword){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "REVERSE: Invalid data", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    switch(node->data.operation){

        case KT_fn: return writeFunction(context, node, indent);
        case KT_if: return writeCondition(context, node, indent);
        case KT_while: return writeWhile(context, node, indent);
        case KT_return: {
            fprintf(file, "вернуть матпомощью ");

            ErrorCode error = writeExpression(context, node->left);
            if(error != ERR_OK) return error;

            fprintf(file, "\n");
            return ERR_OK;
        }
        case KT_showwindow:
            fprintf(file, "открыть общагу\n");
            return ERR_OK;
        case KT_draw:
            fprintf(file, "показать конспект\n");
            return ERR_OK;
        default:
            error_debug debugLogInfo = {};
            ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "REVERSE: Invalid data", ERR_INVALID_DATA);
            printErrorIntoConsole(&debugLogInfo);
            return ERR_INVALID_DATA;
    }
}
