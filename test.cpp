#include "stdio.h"
#include <assert.h>
#include <stdlib.h>

void syntaxError();
int getN();
int getG(const char* str);
int getE();
int getT();
int getP();

const char* s = NULL;
int p = 0;

int main(){

    int result = getG("10*2+5*(20*4+100)+1$");

    printf("Result = %d\n", result);

    return 0;
}

int getG(const char* str){

    assert(str);

    s = str;
    p = 0;

    int val = getE();

    if(s[p] != '$') syntaxError();
    p++;

    return val;
}

int getN(){
    int val = 0;

    while('0' <= s[p] && s[p] <= '9'){
        val = val*10 + s[p] - '0';
        p++;
    }

    return val;
}

int getE(){

    int val = getT();

    while(s[p] == '+' || s[p] == '-'){
        int op = s[p];
        p++;
        int val2 = getT();

        if(op == '+') val += val2;
        else val -= val2;
    }

    return val;
}

int getT(){

    int val = getP();

    while(s[p] == '*' || s[p] == '/'){
        int op = s[p];
        p++;
        int val2 = getP();

        if(op == '/') val /= val2;
        else val *= val2;
    }

    return val;
}

int getP(){
    if(s[p] == '('){
        p++;
        int val = getE();
        assert(')');
        p++;
        return val;
    }
    else{
        return getN();
    }
    return 0;
}

void syntaxError(){

    printf("Error");
    abort();
}
