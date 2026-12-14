#include "headers/comp.h"
#include "headers/lexical-analysis.h"
#include "headers/binary-tree.h"
#include "headers/recursive-descent.h"
#include "headers/frontend.h"
#include "headers/backend.h"

#include "src/common-functions.cpp"
#include "src/binary-tree.cpp"
#include "src/lexical-analysis.cpp"
#include "src/recursive-descent.cpp"
#include "src/frontend.cpp"
#include "src/backend.cpp"
#include "src/graphics.cpp"

int main(int argc, char* argv[]){

   if(argc < 2){
      error_debug debugLogInfo = {};
      ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "No input-file", ERR_INVALID_ARGUMENT);
      printErrorIntoConsole(&debugLogInfo);
      return ERR_INVALID_ARGUMENT;
   }

   char* text = readSourceFile(argv[1]);
   if(text == NULL){
      error_debug debugLogInfo = {};
      ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "No input-file", ERR_INVALID_ARGUMENT);
      printErrorIntoConsole(&debugLogInfo);
      return ERR_INVALID_ARGUMENT;
   }

   stack_t tokens = {};

   ErrorCode error = STACK_INIT(&tokens, INITIAL_TOKEN_CAPACITY);
   if(error != ERR_OK){
      printf("The function STACK_INIT was completed with an error code: %d\n", error);
      return error;
   }

   error = lexicalAnalysis(text, &tokens);
   if(error != ERR_OK) return error;

   BinaryTree_t tree = {};

   initBinaryTree(&tree);

   Node* root = parseProgram(&tokens);

   tree.root = root;

   createDebugImage(&tree);

   stackDestroy(&tokens);

   error = frontend(&tree, "program.bin");
   if (error != ERR_OK){
      stackDestroy(&tokens);
      free(text);
      return error;
   }

   error = backend(&tree, "generated.asm");
   if (error != ERR_OK){
      stackDestroy(&tokens);
      free(text);
      return error;
   }

   destroyBinaryTree(&tree);
   free(text);
   printf("Completed successfully!\n");

   return ERR_OK;
}
