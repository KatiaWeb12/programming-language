void initBinaryTree(BinaryTree_t* binaryTree){

   assert(binaryTree);

   binaryTree->root = NULL;
   binaryTree->dim = 0;
}

Node* createNode(NodeType type){

   Node* node = NULL;

   ErrorCode error = allocateMemoryForNode(&node);
   if(error != ERR_OK) return NULL;

   node->type = type;

   return node;
}

static const char* getNodeName(NodeType type){

   switch (type){

      case NODE_LITERAL: return "LITERAL";

      case NODE_VARIABLE: return "VARIABLE";

      case NODE_OPERATOR: return "OPERATOR";

      case NODE_CHAIN: return "CHAIN";

      case NODE_CALL: return "CALL";

      case NODE_KEYWORD: return "KEYWORD";

      case NODE_FUNCTION: return "FUNCTION";

      default: return "UNKNOWN";
   }

   return "UNKNOWN";
}

static ErrorCode allocateMemoryForNode(Node** treeNode){

   Node *memory = (Node *)calloc(1, sizeof(Node));
   if(memory == NULL){
      error_debug debugLogInfo = {};
      ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "ERR_OUT_OF_MEMORY", ERR_OUT_OF_MEMORY);
      printErrorIntoConsole(&debugLogInfo);
      return ERR_OUT_OF_MEMORY;
   }

   *treeNode = memory;

   return ERR_OK;
}

void destroyBinaryTree(BinaryTree_t* binaryTree){

   assert(binaryTree);

   destroyTreeNode(binaryTree->root);

   binaryTree->root = NULL;
   binaryTree->dim = 0;
}

static void destroyTreeNode(Node* node){

   if (node == NULL) return;

   destroyTreeNode(node->left);
   destroyTreeNode(node->right);

   free(node);
}

