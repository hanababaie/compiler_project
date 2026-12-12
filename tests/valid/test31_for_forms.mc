int main() {
    int a[3];
    int j = 0;
    for (int i = 0; i < 3; i++) { }
    for (j = 0; j < 3; j = j + 1) { }
    for (; j < 6; j++) { }
    for (j = 0; ; a[0]--) { break; }
    for (;;) { break; }
    return 0;
}
