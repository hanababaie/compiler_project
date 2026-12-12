int x = 1;
int main() {
    int x = 2;
    {
        bool x = true;
        { int x = 3; print x; }
        print x;
    }
    print x;
    { int inner = 5; }
    print inner;
    for (int i = 0; i < 2; i++) { int x = 9; print x; }
    print i;
    return 0;
}
