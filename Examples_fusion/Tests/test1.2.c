// test général

#include <stdio.h>
int fact(int n);
int impaire(int n);

int main(){
    int a=2;
    int b=5;

    int c=fact(a)+fact(b);

    if (impaire(c+a-b))
    {
        printf("ABCDEFG");
    }
    

    return 0;
}