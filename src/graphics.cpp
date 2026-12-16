static ErrorCode formPicture(BinaryTree_t* binaryTree);
static void recordGraphicBlock(Node* node, FILE* file);
static void transliterate(const char* source, char* destination);
static const char* transliterateChar(unsigned char symbol);
static void getNodeLabel(Node* node, char* buffer);
ErrorCode createDebugImage(BinaryTree_t* binaryTree);
static const char* chooseColor(int type);

const char* GRAPHIC_SETTINGS = "digraph BinaryTree {\n"
        "graph ["
        "bgcolor=\"#F0F7FF\", "
        "rankdir=TB, "
        "splines=polyline, "
        "nodesep=0.35, "
        "ranksep=0.65, "
        "pad=0.3, "
        "];\n"

        "node ["
        "shape=Mrecord, "
        "style=filled, "
        "color=\"#481569\", "
        "fontcolor=\"#481569\", "
        "fontname=\"Arial\", "
        "fontsize=16, "
        "margin=\"0.18,0.10\""
        "];\n";

ErrorCode createDebugImage(BinaryTree_t* binaryTree){

    assert(binaryTree);

    ErrorCode error = formPicture(binaryTree);
    if (error != ERR_OK) return error;

    system("dot graph.txt -Tpng -o binary-tree-picture.png");

    deletingResultFile("graph.txt");

    return ERR_OK;
}

static ErrorCode formPicture(BinaryTree_t* binaryTree){

    assert(binaryTree);

    const char fileName[] = "graph.txt";

    FILE* graphicCodeFile = fopen(fileName, "w");
    if (graphicCodeFile == NULL) {
        error_debug debugLogInfo = {};
        ERROR_STRUCT_FORMAT(&debugLogInfo, __func__, __LINE__, "File-problem", ERR_FILE_NOT_FOUND);
        printErrorIntoConsole(&debugLogInfo);
        printf("Cannot open graphic code file: %s\n", fileName);

        return ERR_FILE_NOT_FOUND;
    }

    fprintf(graphicCodeFile, "%s", GRAPHIC_SETTINGS);

    recordGraphicBlock(binaryTree->root, graphicCodeFile);

    fprintf(graphicCodeFile, "\n}\n");

    FCLOSE(graphicCodeFile);

    return ERR_OK;
}

static void recordGraphicBlock(Node* node, FILE* file){

    assert(file);

    if (node == NULL) return;

    char label[MAX_NAME_LENGTH] = "";
    getNodeLabel(node, label);

    const char* color = chooseColor(node->type);

    fprintf(file,
            "node%p [fillcolor=\"%s\", label = \"%s\";]\n",
            (const void*)node,
            color, label);

    if(node->left != NULL){
        fprintf(file,
            "\tnode%p -> node%p "
            "[color=\"#1947bd\"];\n",
            (const void*)node,
            (const void*)node->left);
    }

    if(node->right != NULL){
        fprintf(file,
            "\tnode%p -> node%p "
            "[color=\"#1947bd\"];\n",
            (const void*)node,
            (const void*)node->right);
    }

    recordGraphicBlock(node->left, file);
    recordGraphicBlock(node->right, file);

}

static void getNodeLabel(Node* node, char* buffer){

    assert(node);
    assert(buffer);

    switch (node->type) {

        case NODE_LITERAL:
            sprintf(buffer, "%I64d", node->value);
            break;

        case NODE_VARIABLE:
        case NODE_CALL:
        case NODE_FUNCTION:
            sprintf(buffer, "%s", node->name);
            break;

        case NODE_OPERATOR:

            switch (node->op) {

                case OP_ADD:
                    sprintf(buffer, "ADD");
                    break;

                case OP_SUB:
                    sprintf(buffer, "SUB");
                    break;

                case OP_MUL:
                    sprintf(buffer, "MUL");
                    break;

                case OP_DIV:
                    sprintf(buffer, "DIV");
                    break;

                case OP_ASSIGN:
                    sprintf(buffer, "ASSIGN");
                    break;

                case OP_RAM_READ:
                    sprintf(buffer, "RAM READ");
                    break;

                case OP_RAM_WRITE:
                    sprintf(buffer, "RAM WRITE");
                    break;

                case OP_SQUARE:
                    sprintf(buffer, "SQUARE");
                    break;

                case OP_SIN:
                    sprintf(buffer, "SIN");
                    break;

                case OP_COS:
                    sprintf(buffer, "COS");
                    break;

                default: break;
            }

            break;

        case NODE_CHAIN:
            sprintf(buffer, "CHAIN");
            break;

        case NODE_KEYWORD:
            sprintf(buffer, "KEYWORD");
            break;

        default: break;
    }
}

static const char* chooseColor(int type){

    switch(type){

        case NODE_LITERAL:
            return "#ffdc9b";

        case NODE_VARIABLE:
            return "#84efff";

        case NODE_OPERATOR:
            return "#ff9ddd";

        case NODE_CHAIN:
            return "#c7bdff";

        case NODE_CALL:
            return "#a6ffc8";

        case NODE_KEYWORD:
            return "#e7fc85";

        case NODE_FUNCTION:
            return "#f09aff";

        default:
            return NULL;
    }
}
