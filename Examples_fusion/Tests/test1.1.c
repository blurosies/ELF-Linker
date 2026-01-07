// test général

#include <stdio.h>

int fact(int n){
   if (n==1) return 1;
   return n*fact(n-1); 
}

int impaire(int n){
    if (n%2!=0) return 0;
}
