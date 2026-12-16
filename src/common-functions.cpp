#include <sys/stat.h>

char* readSourceFile(const char* filename);

char* readSourceFile(const char* filename){

    assert(filename);

    FILE* file = fopen(filename, "r");
    if (file == NULL) return NULL;

    struct stat fileInfo;
    stat(filename, &fileInfo);
    size_t fileSize = fileInfo.st_size;

    if (fileSize == 0){
        FCLOSE(file);
        return NULL;
    }

    char* memory = (char*)calloc(1, fileSize + 1);
    if (memory == NULL) {
        FCLOSE(file);
        return NULL;
    }

    char* source = memory;

    size_t readSize = fread(source, 1, (size_t)fileSize, file);

    source[readSize] = '\0';

    FCLOSE(file);

    return source;
}
