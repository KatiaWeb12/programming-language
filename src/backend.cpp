#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <stddef.h>

#include "../headers/lexical-analysis.h"
#include "../headers/binary-tree.h"
#include "../headers/frontend.h"
#include "../headers/backend.h"

int main(int argc, char** argv){

   if(argc != 3 || strcmp(argv[1], argv[2]) == 0){
      error_debug debugLogInfo = {};
      ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "ERR_INVALID_ARGUMENT", ERR_INVALID_ARGUMENT);
      printErrorIntoConsole(&debugLogInfo);
      return ERR_INVALID_ARGUMENT;
   }

   // ErrorCode error = dumpBinary(argv[1]);
   // if(error != ERR_OK) return error;

   return backend(argv[1], argv[2]);
}

ErrorCode backend(const char* inputFile, const char* outputFile){

   assert(inputFile);
   assert(outputFile);

   BackendContext context = {};

   FILE* file = NULL;
   FOPEN(file, inputFile, "rb");

   Header header = {};

   ErrorCode error = readHeader(file, &header);
   if(error != ERR_OK){
      FCLOSE(file);
      return error;
   }

   context.namesCount = header.name_count;

   error = readNames(file, &context);
   if(error != ERR_OK){
      FCLOSE(file);
      return error;
   }

   context.root = readNode(file, &error, 0);

   FCLOSE(file);

   if(error != ERR_OK){
      destroyBackendTree(context.root);
      return error;
   }

   error = collectFunctionsRecursive(&context, context.root);
   if(error != ERR_OK) {
      destroyBackendTree(context.root);
      return error;
   }

   context.output = NULL;
   FOPEN(context.output, outputFile, "w");

   error = generateProgram(&context);

   FCLOSE(context.output);
   destroyBackendTree(context.root);

   return error;
}

static ErrorCode readHeader(FILE* file, Header* header){

   assert(file);
   assert(header);

   if(fread(header, sizeof(Header), 1, file) != 1){
      error_debug debugLogInfo = {};
      ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "No input-file", ERR_INVALID_ARGUMENT);
      printErrorIntoConsole(&debugLogInfo);
      return ERR_INVALID_ARGUMENT;
   }

   if(header->SIGNATURE != SIGNATURE_VALUE){
      error_debug debugLogInfo = {};
      ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "Incorrect SIGNATURE_VALUE", ERR_INVALID_ARGUMENT);
      printErrorIntoConsole(&debugLogInfo);
      return ERR_INVALID_ARGUMENT;
   }

   if(header->version != CURRENT_VERSION){
      error_debug debugLogInfo = {};
      ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "Incorrect version", ERR_INVALID_ARGUMENT);
      printErrorIntoConsole(&debugLogInfo);
      return ERR_INVALID_ARGUMENT;
   }

   return ERR_OK;
}

static ErrorCode readNames(FILE* file, BackendContext* context){

   assert(file);
   assert(context);

   for (size_t i = 0; i < context->namesCount; i++){

      uint32_t length = 0;

      if(fread(&length, sizeof(uint32_t), 1, file) != 1){
         error_debug debugLogInfo = {};
         ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "No input-file", ERR_INVALID_ARGUMENT);
         printErrorIntoConsole(&debugLogInfo);
         return ERR_INVALID_ARGUMENT;
      }

      if(length == 0 || length >= MAX_NAME_LENGTH){
         error_debug debugLogInfo = {};
         ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "No input-file", ERR_INVALID_ARGUMENT);
         printErrorIntoConsole(&debugLogInfo);
         return ERR_INVALID_ARGUMENT;
      }

      if(fread(context->names[i], sizeof(char), length, file) != length){
         error_debug debugLogInfo = {};
         ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "No input-file", ERR_INVALID_ARGUMENT);
         printErrorIntoConsole(&debugLogInfo);
         return ERR_INVALID_ARGUMENT;
      }

      context->names[i][length] = '\0';
   }

   return ERR_OK;
}

static BackendNode* readNode(FILE* file, ErrorCode* error, size_t depth){

   assert(file);
   assert(error);

   if(depth >= BACKEND_MAX_DEPTH){
      *error = ERR_INVALID_DATA;
      return NULL;
   }

   BackendNode* node = (BackendNode*)calloc(1, sizeof(BackendNode));
   if(node == NULL){
      *error = ERR_OUT_OF_MEMORY;
      return NULL;
   }

   if(fread(&node->data, sizeof(NodeData), 1, file) != 1){
      free(node);
      *error = ERR_INVALID_FORMAT;
      return NULL;
   }

   if(node->data.family_state & childleft){

      node->left = readNode(file, error, depth + 1);
      if(*error != ERR_OK){
         destroyBackendTree(node);
         return NULL;
      }
   }

   if(node->data.family_state & childright){

      node->right = readNode(file, error, depth + 1);
      if (*error != ERR_OK){
         destroyBackendTree(node);
         return NULL;
      }
   }

   return node;
}

static void destroyBackendTree(BackendNode* node){

    if (node == NULL) return;

   destroyBackendTree(node->left);
   destroyBackendTree(node->right);

   free(node);
}

static ErrorCode collectFunctionsRecursive(BackendContext* context, BackendNode* node){

   assert(context);

   if(node == NULL) return ERR_OK;

   if(node->data.type == PT_keyword && node->data.kw_type == KT_fn){

      BackendFunction* function = &context->functions[context->functionsCount];

      function->index = node->data.value;
      function->node = node;

      function->variablesCount = countVariables(node);

      function->parametersCount = 0;
      ErrorCode parameterError = collectParameters(function, node->left);
      if(parameterError != ERR_OK) return parameterError;

      context->functionsCount++;
   }

   ErrorCode error = collectFunctionsRecursive(context, node->left);
   if (error != ERR_OK) return error;

   return collectFunctionsRecursive(context, node->right);
}

static BackendFunction* findFunction(BackendContext* context, long long index){

   assert(context);

   for (size_t i = 0; i < context->functionsCount; i++){

      if (context->functions[i].index == index) return &context->functions[i];
   }

   return NULL;
}

static size_t countVariables(const BackendNode* node){

   if(node == NULL) return 0;

   size_t count = 0;

   if(node->data.type == PT_variable){

      long long index = node->data.value - RESERVED_INDEXES;

      if(index >= 0) count = (size_t)index + 1;
   }

   size_t leftCount = countVariables(node->left);
   size_t rightCount = countVariables(node->right);

   if(leftCount > count) count = leftCount;
   if(rightCount > count) count = rightCount;

   return count;
}

static ErrorCode loadVariable(BackendContext* context, long long index){

    assert(context);

   if (index < RESERVED_INDEXES) {
      error_debug debugLogInfo = {};
      ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "ERR_INVALID_ARGUMENT", ERR_INVALID_ARGUMENT);
      printErrorIntoConsole(&debugLogInfo);
      return ERR_INVALID_ARGUMENT;
   }

   long long offset = index - RESERVED_INDEXES + 2;

   PUSH_FRAME(offset);

   return ERR_OK;
}

static ErrorCode storeVariable(BackendContext* context, long long index){

    assert(context);

   if(index < RESERVED_INDEXES){
      error_debug debugLogInfo = {};
      ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "ERR_INVALID_ARGUMENT", ERR_INVALID_ARGUMENT);
      printErrorIntoConsole(&debugLogInfo);
      return ERR_INVALID_ARGUMENT;
   }

   long long offset = index - RESERVED_INDEXES + 2;

   POP_FRAME(offset);

   return ERR_OK;
}

static ErrorCode generateProgram(BackendContext* context){

   assert(context);

   BackendFunction* mainFunction = findFunction(context, 0);
   if(mainFunction == NULL){
      error_debug debugLogInfo = {};
      ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "NULL mainFunction", ERR_INVALID_DATA);
      printErrorIntoConsole(&debugLogInfo);
      return ERR_INVALID_DATA;
   };

   JMP(__start);

   for(size_t i = 0; i < context->functionsCount; i++){

      ErrorCode error = writeFunction(context, &context->functions[i]);
      if(error != ERR_OK) return error;
   }

   LABEL(__start);

   PUSH(0);
   POP(RBX);

   PUSH_VALUE(BACKEND_FRAME_BASE);
   POP(RDX);

   if(mainFunction->parametersCount != 0){
      error_debug debugLogInfo = {};
      ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "mainFunction with params", ERR_INVALID_DATA);
      printErrorIntoConsole(&debugLogInfo);
      return ERR_INVALID_DATA;
   };

   CALL(F_0);

   HLT();

   LABEL(__frame_overflow);
   HLT();

   return ERR_OK;
}

static ErrorCode writeExpression(BackendContext* context, const BackendNode* node){

    assert(context);

   if (node == NULL) {
      error_debug debugLogInfo = {};
      ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "ERR_INVALID_DATA", ERR_INVALID_ARGUMENT);
      printErrorIntoConsole(&debugLogInfo);
      return ERR_INVALID_ARGUMENT;
   }

   switch (node->data.type) {
      case PT_literal: {

         PUSH_VALUE((long long)node->data.value);
         return ERR_OK;
      }
      case PT_variable:

         return loadVariable(context, node->data.value);

      case PT_operator: {

         if(node->data.op_type == OP_ASSIGN) {

            ErrorCode error = writeExpression(context, node->right);
            if(error != ERR_OK) return error;

            error = storeVariable(context, node->left->data.value);
            if(error != ERR_OK) return error;

            return loadVariable(context, node->left->data.value);
         }

         if(node->data.op_type == OP_SQUARE || node->data.op_type == OP_SIN || node->data.op_type == OP_COS
               || node->data.op_type == OP_RAM_READ){

            ErrorCode error = writeExpression(context, node->left);
            if(error != ERR_OK) return error;

            if(node->data.op_type == OP_SQUARE){
               POP(RCX);
               PUSH(RCX);
               PUSH(RCX);
               MUL();
            }
            else if(node->data.op_type == OP_SIN) SIN();
            else if(node->data.op_type == OP_COS) COS();
            else{
                POP(RCX);
                PUSH([RCX]);
            }
            return ERR_OK;
         }

         if(node->data.op_type == OP_RAM_WRITE){

            ErrorCode error = writeExpression(context, node->left);
            if(error != ERR_OK) return error;

            error = writeExpression(context, node->right);
            if(error != ERR_OK) return error;

            POP(RAX);
            POP(RCX);
            PUSH(RAX);
            POP([RCX]);
            PUSH(RAX);
            return ERR_OK;
         }
         if(node->left == NULL || node->right == NULL) {

            error_debug debugLogInfo = {};
            ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "ERR_INVALID_DATA", ERR_INVALID_ARGUMENT);
            printErrorIntoConsole(&debugLogInfo);
            return ERR_INVALID_ARGUMENT;
         }

         ErrorCode error = writeExpression(context, node->left);
         if (error != ERR_OK) return error;

         error = writeExpression(context, node->right);
         if (error != ERR_OK) return error;

         switch(node->data.op_type){

            case OP_ADD:

               ADD();
               break;

            case OP_SUB:

               SUB();
               break;

            case OP_MUL:

               MUL();
               break;

            case OP_DIV:

               DIV();
               break;

            case OP_ASSIGN:
            case OP_RAM_READ:
            case OP_RAM_WRITE:
            case OP_SQUARE:
            case OP_SIN:
            case OP_COS:
            default:
               return ERR_INVALID_DATA;
         }

         return ERR_OK;
      }

      case PT_call:
         return writeCall(context, node);

      case PT_keyword:
      case PT_chain:
         return ERR_INVALID_DATA;

      default:
         return ERR_INVALID_DATA;
   }
}

static size_t newLabel(BackendContext* context){

   return context->labelCounter++;
}

static void writeLabel(BackendContext* context, size_t label){

   NUMBERED_LABEL(label);
}

static void writeJump(BackendContext* context, const char* command, size_t label){

   NUMBERED_JUMP(command, label);
}

static ErrorCode writeIf(BackendContext* context, const BackendNode* node){

   assert(context);
   assert(node);
   assert(node->right);

   size_t elseLabel = newLabel(context);
   size_t endLabel = newLabel(context);

   ErrorCode error = writeExpression(context, node->right);
   if(error != ERR_OK) return error;

   PUSH(0);

   writeJump(context, "JAE", elseLabel);

   const BackendNode* trueBlock = node->left;
   const BackendNode* falseBlock = NULL;

   if(trueBlock != NULL && trueBlock->data.type == PT_keyword && trueBlock->data.kw_type == KT_branch){

      falseBlock = trueBlock->right;
      trueBlock = trueBlock->left;
   }

   error = writeStatement(context, trueBlock);
   if (error != ERR_OK) return error;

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

static ErrorCode writeWhile(BackendContext* context, const BackendNode* node){

   assert(node);
   assert(node->right);

   size_t startLabel = newLabel(context);
   size_t endLabel = newLabel(context);

   writeLabel(context, startLabel);

   ErrorCode error = writeExpression(context, node->right);
   if(error != ERR_OK) return error;

   PUSH(0);

   writeJump(context, "JAE", endLabel);

   context->loopStart[context->loopCount] = startLabel;
   context->loopEnd[context->loopCount] = endLabel;

   context->loopCount++;

   error = writeStatement(context,node->left);

   context->loopCount--;

   if (error != ERR_OK) return error;

   writeJump(context, "JMP", startLabel);

   writeLabel(context, endLabel);

   return ERR_OK;
}

static ErrorCode writeStatement(BackendContext* context, const BackendNode* node){

   assert(context);

   if(node == NULL) return ERR_OK;

   switch(node->data.type){

      case PT_chain: {

         ErrorCode error = writeStatement(context, node->left);
         if(error != ERR_OK) return error;

         return writeStatement(context, node->right);
      }

      case PT_keyword: {

         switch(node->data.kw_type){

            case KT_if:
               return writeIf(context, node);

            case KT_while:
               return writeWhile(context, node);

            case KT_var: {

               if (node->left == NULL || node->right == NULL || node->left->data.type != PT_variable){
                  error_debug debugLogInfo = {};
                  ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "ERR_INVALID_DATA", ERR_INVALID_DATA);
                  printErrorIntoConsole(&debugLogInfo);
                  return ERR_INVALID_DATA;
               }

               ErrorCode error = writeExpression(context, node->right);
               if (error != ERR_OK) return error;

               return storeVariable(context, node->left->data.value);
            }

            case KT_showwindow: SHOWWINDOW(); return ERR_OK;
            case KT_draw: DRAW(); return ERR_OK;
            case KT_branch:
               return ERR_INVALID_DATA;

            case KT_return: {

               if(node->left == NULL){
                  error_debug debugLogInfo = {};
                  ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "No input-file", ERR_INVALID_ARGUMENT);
                  printErrorIntoConsole(&debugLogInfo);
                  return ERR_INVALID_ARGUMENT;
               }

               ErrorCode error = writeExpression(context, node->left);
               if(error != ERR_OK) return error;

               POP(RAX);

               writeFrameEpilogue(context);

               RET();

               return ERR_OK;
            }

            case KT_fn:
            default:
               return ERR_INVALID_DATA;
         }
      }

      case PT_operator:
      case PT_call:{

         ErrorCode error = writeExpression(context, node);
         if(error != ERR_OK) return error;

         POP(RAX);
         return ERR_OK;
      }

      case PT_literal:
      case PT_variable:
      default:
         return ERR_INVALID_DATA;
   }
}

static ErrorCode writeFunction(BackendContext* context, BackendFunction* function){

   assert(context);
   assert(function);

   FUNCTION_LABEL(function->index);

   ErrorCode error = writeFramePrologue(context, function);
   if(error != ERR_OK) return error;

   error = writeStatement(context, function->node->right);
   if (error != ERR_OK) return error;

   PUSH(0);
   POP(RAX);

   writeFrameEpilogue(context);

   RET();

   return ERR_OK;
}

static ErrorCode collectParameters(BackendFunction* function, const BackendNode* node){

   if(node == NULL) return ERR_OK;

   if(node->data.type == PT_chain){

      ErrorCode error = collectParameters(function, node->left);
      if(error != ERR_OK) return error;

      return collectParameters(function, node->right);
   }

   function->parameters[function->parametersCount++] = node->data.value;

   return ERR_OK;
}

static ErrorCode writeFramePrologue(BackendContext* context, BackendFunction* function){

   assert(context);
   assert(function);

   PUSH(RDX);
   PUSH_VALUE(function->variablesCount + 2);
   ADD();

   PUSH_VALUE(BACKEND_FRAME_LIMIT);
   JB(__frame_overflow);

   PUSH(RBX);
   POP([RDX]);

   PUSH(RDX);
   POP([RDX+1]);

   PUSH(RDX);
   POP(RBX);

   PUSH(RDX);
   PUSH_VALUE((function->variablesCount + 2));
   ADD();

   POP(RDX);

   for(size_t i = 0; i < function->variablesCount; i++){

      PUSH(0);
      POP_FRAME(i+2);
   }

   for(size_t i = function->parametersCount; i > 0; i--){

      ErrorCode error = storeVariable(context, function->parameters[i-1]);
      if(error != ERR_OK) return error;
   }

   return ERR_OK;
}

static void writeFrameEpilogue(BackendContext* context){

   assert(context);

   PUSH([RBX+1]);
   POP(RDX);

   PUSH([RBX]);
   POP(RBX);
}

static size_t countArguments(const BackendNode* node) {

   if(node == NULL) return 0;

   if(node->data.type == PT_chain) return countArguments(node->left) + countArguments(node->right);

   return 1;
}

static ErrorCode writeArguments(BackendContext* context, const BackendNode* node){

   assert(context);

   if(node == NULL) return ERR_OK;

   if(node->data.type == PT_chain) {

      ErrorCode error = writeArguments(context, node->left);
      if (error != ERR_OK) return error;

      return writeArguments(context, node->right);
   }

   return writeExpression(context, node);
}

static ErrorCode writeCall(BackendContext* context, const BackendNode* node){

   assert(context);
   assert(node);

   long long index = node->data.value;

   if(index == FUNC_PRINT){

      ErrorCode error = writeArguments(context, node->left);
      if(error != ERR_OK) return error;

      OUTPUT();
      PUSH(0);

      return ERR_OK;
   }

   if(index == FUNC_INPUT){

        if(node->left != NULL) return ERR_INVALID_ARGUMENT;

        INPUT();

        return ERR_OK;
   }

   if(index == FUNC_SQRT || index == FUNC_TO_FP || index == FUNC_TO_INT){

      ErrorCode error = writeArguments(context, node->left);
      if(error != ERR_OK) return error;

      if(index == FUNC_SQRT) SQUARE();
      else if(index == FUNC_TO_FP) TO_FP();
      else TO_INT();

      return ERR_OK;
   }

   if(index < 0) return ERR_INVALID_DATA;

   BackendFunction* function = findFunction(context, index);
   if(function == NULL) return ERR_NOT_FOUND;

   ErrorCode error = writeArguments(context, node->left);
   if(error != ERR_OK) return error;

   CALL_FUNCTION(function->index);

   PUSH(RAX);

   return ERR_OK;
}





static const char* getTypeName(PrimaryType type){

    switch(type){

        case PT_literal:  return "LITERAL";
        case PT_variable: return "VARIABLE";
        case PT_operator: return "OPERATOR";
        case PT_keyword:  return "KEYWORD";
        case PT_chain:    return "CHAIN";
        case PT_call:     return "CALL";

        default:          return "UNKNOWN";
    }
}

static const char* getOperatorName(OperatorType type){

    switch(type){

        case OP_ADD:       return "ADD";
        case OP_SUB:       return "SUB";
        case OP_MUL:       return "MUL";
        case OP_DIV:       return "DIV";
        case OP_ASSIGN:    return "ASSIGN";
        case OP_RAM_READ:  return "RAM_READ";
        case OP_RAM_WRITE: return "RAM_WRITE";
        case OP_SQUARE:    return "SQUARE";
        case OP_SIN:       return "SIN";
        case OP_COS:       return "COS";

        default:           return "UNKNOWN";
    }
}

static const char* getKeywordName(KeywordTypes type){

    switch(type){

        case KT_if:         return "IF";
        case KT_while:      return "WHILE";
        case KT_fn:         return "FUNCTION";
        case KT_var:        return "VAR";
        case KT_return:     return "RETURN";
        case KT_branch:     return "BRANCH";
        case KT_showwindow: return "SHOWWINDOW";
        case KT_draw:       return "DRAW";

        default:            return "UNKNOWN";
    }
}

static const char* getFamilyName(FamilyStates state){

    switch(state){

        case childfree:  return "NO CHILDREN";
        case childleft:  return "LEFT CHILD";
        case childright: return "RIGHT CHILD";
        case childboth:  return "BOTH CHILDREN";

        default:         return "UNKNOWN";
    }
}

static void dumpBinaryNode(const BackendContext* context, const BackendNode* node, size_t depth, const char* branch){

   assert(context);
   assert(branch);

   for(size_t i = 0; i < depth; i++) printf("    ");

   printf("%s: ", branch);

   if(node == NULL){
      printf("NULL\n");
      return;
   }

   printf("%s", getTypeName(node->data.type));

   switch(node->data.type){

      case PT_literal:

         printf(" | value = %I64d", (long long)node->data.value);
         break;

      case PT_variable: {

         long long index = node->data.value - RESERVED_INDEXES;

         printf(" | index = %I64d", (long long)node->data.value);

         if(index >= 0 && (size_t)index < context->namesCount) printf(" | name = %s", context->names[index]);

         break;
      }

      case PT_operator:

         printf(" | operator = %s", getOperatorName(node->data.op_type));
         break;

         case PT_keyword:

            printf(" | keyword = %s", getKeywordName(node->data.kw_type));

            if(node->data.kw_type == KT_fn) printf(" | index = %I64d", (long long)node->data.value);
            break;

         case PT_call:
            printf(" | function index = %I64d", (long long)node->data.value);
            break;

         case PT_chain:
         default:
            break;
   }

   printf(" | family = %s\n", getFamilyName(node->data.family_state));

   if(node->left != NULL || node->right != NULL){

      dumpBinaryNode(context, node->left, depth + 1, "L");
      dumpBinaryNode(context, node->right, depth + 1, "R");
   }

}

ErrorCode dumpBinary(const char* inputFile){

   assert(inputFile);

   BackendContext context = {};

   FILE* file = NULL;
   FOPEN(file, inputFile, "rb");

   Header header = {};

   ErrorCode error = readHeader(file, &header);
   if(error != ERR_OK){
      FCLOSE(file);
      return error;
   }

   context.namesCount = header.name_count;

   error = readNames(file, &context);
   if(error != ERR_OK){
      FCLOSE(file);
      return error;
   }

   context.root = readNode(file, &error, 0);

   FCLOSE(file);

   if(error != ERR_OK){
      destroyBackendTree(context.root);
      return error;
   }

   printf("\n");
   printf("\nHEADER\n\n");

   printf("Signature: %I64u\n", (unsigned long long)header.SIGNATURE);
   printf("Version:   0x%X\n", (unsigned int)header.version);
   printf("Names:     %u\n", (unsigned int)header.name_count);

   printf("\nNAME TABLE\n\n");

   for(size_t i = 0; i < context.namesCount; i++) printf("[%I64u] %s\n", (unsigned long long)i, context.names[i]);

   printf("\nTREE\n\n");

   dumpBinaryNode(&context, context.root, 0, "ROOT");
   destroyBackendTree(context.root);

   return ERR_OK;
}
