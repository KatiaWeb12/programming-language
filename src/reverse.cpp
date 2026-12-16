#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <inttypes.h>
#include <string.h>
#include "../headers/reverse.h"


int main(int argc, char** argv){

    if(argc < 3){
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "ERR_INVALID_ARGUMENT", ERR_INVALID_ARGUMENT);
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
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "Uninitialized variable", ERR_INVALID_DATA);
        printErrorIntoConsole(&debugLogInfo);
        return ERR_INVALID_DATA;
    }

    context->input = NULL;
    FOPEN(context->input, inputFile, "rb");

    Node* root = readTree(context);

    ErrorCode error = collectFunctions(context, root);
    if(error != ERR_OK) return error;

    error = mapFunctions(context, namesCount, functionNames);
    if(error != ERR_OK) return error;

    context->output = NULL;
    FOPEN(context->output, outputFile, "wb");

    error = writeStatement(context, root, 0);
    if(error != ERR_OK) return error;

    FCLOSE(context->output);

    destroyNode(root);
    free(context);

    return ERR_OK;
}

static uint64_t readNumber(DefrontendContext* context, size_t count){
    uint64_t value = 0;
    for(size_t i = 0; i < count; i++){
        int byte = fgetc(context->input);
        if(byte == EOF){ context->error = DF_INVALID_DATA; return 0; }
        value |= (uint64_t)byte << (8 * i);
    }
    return value;
}

static void destroyNode(Node* node){
    if(node == NULL) return;
    destroyNode(node->left);
    destroyNode(node->right);
    free(node);
}

static Node* readNode(DefrontendContext* context, size_t depth){
    if(context->error != DF_OK) return NULL;
    if(depth >= MAX_DEPTH || ++context->nodesCount > MAX_NODES){
        context->error = DF_INVALID_DATA; return NULL;
    }
    Node* node = (Node*)calloc(1, sizeof(Node));
    if(node == NULL){ context->error = DF_OUT_OF_MEMORY; return NULL; }
    uint64_t raw = readNumber(context, 8);
    memcpy(&node->value, &raw, sizeof(raw));
    node->type = (uint32_t)readNumber(context, 4);
    node->operation = (uint32_t)readNumber(context, 4);
    node->family = (uint32_t)readNumber(context, 4);
    readNumber(context, 4);
    if(node->type > PT_call || node->family > 3) context->error = DF_INVALID_DATA;
    if(node->family & 2) node->left = readNode(context, depth + 1);
    if(node->family & 1) node->right = readNode(context, depth + 1);
    if(context->error != DF_OK){ destroyNode(node); return NULL; }
    return node;
}

static Node* readTree(DefrontendContext* context){

    rewind(context->input);

    context->error = DF_OK;
    context->nodesCount = 0;

    uint64_t signature = readNumber(context, 8);
    uint16_t version = (uint16_t) readNumber(context, 2);

    readNumber(context, 2); // padding

    uint32_t count = (uint32_t) readNumber(context, 4);

    if(context->error != DF_OK ||
       signature != 1488 ||
       version != 0x10 ||
       count > MAX_NAMES){

        context->error = DF_INVALID_DATA;
        return NULL;
    }

    context->namesCount = count;

    for(size_t i = 0; i < context->namesCount; i++){

        uint32_t length = (uint32_t) readNumber(context, 4);

        if(context->error != DF_OK ||
           length == 0 || length >= MAX_NAME_LENGTH ||
           fread(context->names[i], 1, length,
                 context->input) != length){

            context->error = DF_INVALID_DATA;
            return NULL;
        }

        context->names[i][length] = '\0';
    }

    Node* root = readNode(context, 0);

    if(context->error == DF_OK &&
       fgetc(context->input) != EOF){

        context->error = DF_INVALID_DATA;
    }

    if(context->error != DF_OK){

        destroyNode(root);
        return NULL;
    }

    return root;
}

static const char* getVariableName(DefrontendContext* context, const Node* node){
    if(node == NULL || node->type != PT_variable || node->value < RESERVED_INDEXES ||
       (uint64_t)(node->value - RESERVED_INDEXES) >= context->namesCount){
        context->error = DF_INVALID_DATA; return "";
    }
    return context->names[node->value - RESERVED_INDEXES];
}

static ErrorCode collectFunctions(DefrontendContext* context, const Node* node){

    assert(context);
    assert(node);

    if(node->type == PT_variable){

        getVariableName(context, node);
        context->variables[node->value - RESERVED_INDEXES] = 1;
    }
    if(node->type == PT_keyword && node->operation == KT_fn){

        if(context->functionsCount >= MAX_FUNCTIONS || (node->value != 0 && node->value < 16)){
            error_debug debugLogInfo = {};
            (&debugLogInfo, __func__, __LINE__, "Uninitialized variable", ERR_INVALID_DATA);
            printErrorIntoConsole(&debugLogInfo);
            return ERR_INVALID_DATA;
        }

        for(size_t i = 0; i < context->functionsCount; i++){

            if(context->functions[i].index == node->value){
                error_debug debugLogInfo = {};
                ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "ERR_INVALID_DATA", ERR_INVALID_DATA);
                printErrorIntoConsole(&debugLogInfo);
                return ERR_INVALID_DATA;
            }
        }
        context->functions[context->functionsCount++].index = node->value;
    }

    collectFunctions(context, node->left);

    collectFunctions(context, node->right);
}

static const char* getFunctionName(DefrontendContext* context, int64_t index){
    for(size_t i = 0; i < context->functionsCount; i++)
        if(context->functions[i].index == index) return context->functions[i].name;
    context->error = DF_INVALID_DATA; return "";
}

static void mapFunctions(DefrontendContext* context, int count, char** names){
    size_t candidates[MAX_NAMES], candidateCount = 0;
    for(size_t i = 0; i < context->namesCount; i++){
        const char* name = context->names[i];
        if(!context->variables[i] && strcmp(name,"main") && strcmp(name,"print") && strcmp(name,"input") && strcmp(name,"sqrt") && strcmp(name,"to_fp") && strcmp(name,"to_int")) candidates[candidateCount++] = i;
    }
    for(size_t i = 0; i < context->functionsCount; i++){
        for(size_t j = i + 1; j < context->functionsCount; j++){
            if(context->functions[j].index < context->functions[i].index){
                Function temp = context->functions[i]; context->functions[i] = context->functions[j]; context->functions[j] = temp;
            }
        }
    }
    if(context->functionsCount == 0 || context->functions[0].index != 0 ||
       (count != 0 && (size_t)count != context->functionsCount - 1)){
        context->error = DF_INVALID_DATA; return;
    }
    strcpy(context->functions[0].name, "main");
    for(size_t i = 1; i < context->functionsCount; i++){
        Function* function = &context->functions[i];
        const char* name = count ? names[i-1] : candidateCount == context->functionsCount-1 ? context->names[candidates[i-1]] : NULL;
        if(name != NULL){
            if(strlen(name) >= MAX_NAME_LENGTH){ context->error = DF_INVALID_DATA; return; }
            strcpy(function->name, name);
        }else fprintf(stderr, "F_%lld = %s%s\n",
        (long long) function->index,
        function->name,
        count ? "" : " (verify name)");
        fprintf(stderr, "F_%lld = %s%s\n",
        (long long) function->index,
        function->name,
        count ? "" : " (verify name)");
    }
}

static void writeExpression(DefrontendContext* context, const Node* node);
static void writeStatement(DefrontendContext* context, const Node* node, size_t indent);

static void writeArguments(DefrontendContext* context, const Node* node){
    if(node == NULL || context->error != DF_OK) return;
    if(node->type == PT_chain){
        writeArguments(context, node->left);
        fputs(", ", context->output);
        writeArguments(context, node->right);
    }else writeExpression(context, node);
}

static void writeCall(DefrontendContext* context, const Node* node){
    const char* builtins[] = {"", "print", "input", "sqrt", "to_fp", "to_int"};
    const char* name = node->value >= 1 && node->value <= 5 ? builtins[node->value] : getFunctionName(context, node->value);
    fprintf(context->output, "вызвать %s отмазки ", name);
    writeArguments(context, node->left);
    fputs(" закрыть сессию", context->output);
}

static void writeExpression(DefrontendContext* context, const Node* node){
    if(context->error != DF_OK) return;
    if(node == NULL){ context->error = DF_INVALID_DATA; return; }
    FILE* file = context->output;
    const char* operators[] = {" добавить к стипендии ", " отнять у студента ", " умножить на долги ", " разделить между одногруппниками "};
    const char* unary[] = {"возвести в квадрат ", "синус ", "косинус "};
    switch(node->type){
        case PT_literal: fprintf(file, "%lld", (long long) node->value); return;
        case PT_variable: fputs(getVariableName(context, node), file); return;
        case PT_call: writeCall(context, node); return;
        case PT_operator: break;
        default: context->error = DF_INVALID_DATA; return;
    }
    if(node->operation <= OP_DIV){
        fputc('(', file); writeExpression(context, node->left);
        fputs(operators[node->operation], file); writeExpression(context, node->right); fputc(')', file);
    }else if(node->operation == OP_RAM_READ){
        fputs("подсмотреть в конспекте [", file); writeExpression(context, node->left); fputc(']', file);
    }else if(node->operation >= OP_SQUARE && node->operation <= OP_COS){
        fputs(unary[node->operation - OP_SQUARE], file); fputc('(', file); writeExpression(context, node->left); fputc(')', file);
    }else context->error = DF_INVALID_DATA;
}

static void writeIndent(FILE* file, size_t indent){
    for(size_t i = 0; i < indent; i++) fputs("    ", file);
}

static void writeAssignment(DefrontendContext* context, const Node* node){
    FILE* file = context->output;
    const char* name = getVariableName(context, node->left);
    if(node->right && node->right->type == PT_call && node->right->value == FUNC_INPUT)
        fprintf(file, "получить задание %s\n", name);
    else{
        fputs("положить шпаргалку ", file); writeExpression(context, node->right); fprintf(file, " в карман %s\n", name);
    }
}

static void writeFunction(DefrontendContext* context, const Node* node, size_t indent){
    FILE* file = context->output;
    fprintf(file, "начать семестр %s задавальники ", getFunctionName(context, node->value));
    writeArguments(context, node->left); fputs(" ботай\n", file);
    writeStatement(context, node->right, indent + 1);
    writeIndent(file, indent); fputs("закрыть сессию\n\n", file);
}

static void writeCondition(DefrontendContext* context, const Node* node, size_t indent){
    FILE* file = context->output;
    fputs("если повезёт ", file); writeExpression(context, node->right); fputs(" тогда\n", file);
    const Node* branch = node->left;
    if(branch && branch->type == PT_keyword && branch->operation == KT_branch){
        writeStatement(context, branch->left, indent + 1);
        writeIndent(file, indent); fputs("иначе\n", file);
        writeStatement(context, branch->right, indent + 1);
    }else writeStatement(context, branch, indent + 1);
    writeIndent(file, indent); fputs("каникулы\n", file);
}

static void writeWhile(DefrontendContext* context, const Node* node, size_t indent){
    FILE* file = context->output;
    fputs("пока не отчислился ", file); writeExpression(context, node->right); fputs(" ботай\n", file);
    writeStatement(context, node->left, indent + 1);
    writeIndent(file, indent); fputs("каникулы\n", file);
}

static void writeStatement(DefrontendContext* context, const Node* node, size_t indent){
    if(node == NULL || context->error != DF_OK) return;
    FILE* file = context->output;
    if(node->type == PT_chain){
        writeStatement(context, node->left, indent); writeStatement(context, node->right, indent); return;
    }
    writeIndent(file, indent);
    if((node->type == PT_keyword && node->operation == KT_var) || (node->type == PT_operator && node->operation == OP_ASSIGN)){
        writeAssignment(context, node); return;
    }
    if(node->type == PT_call){
        if(node->value == FUNC_PRINT){ fputs("сдать задание ", file); writeExpression(context, node->left); }
        else writeCall(context, node);
        fputc('\n', file); return;
    }
    if(node->type == PT_operator && node->operation == OP_RAM_WRITE){
        fputs("записать в конспект [", file); writeExpression(context, node->left); fputs("] значение ", file); writeExpression(context, node->right); fputc('\n', file); return;
    }
    if(node->type != PT_keyword){ context->error = DF_INVALID_DATA; return; }
    switch(node->operation){
        case KT_fn: writeFunction(context, node, indent); break;
        case KT_if: writeCondition(context, node, indent); break;
        case KT_while: writeWhile(context, node, indent); break;
        case KT_return: fputs("вернуть матпомощью ", file); writeExpression(context, node->left); fputc('\n', file); break;
        case KT_showwindow: fputs("открыть общагу\n", file); break;
        case KT_draw: fputs("показать конспект\n", file); break;
        default: context->error = DF_INVALID_DATA; break;
    }
}


