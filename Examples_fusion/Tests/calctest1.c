int add(int a, int b) { 
    return a + b; 
}

struct Calculatrice {
    int id;
    int (*op)(int, int);
};

struct Calculatrice calc = { 
    1, 
    add
};