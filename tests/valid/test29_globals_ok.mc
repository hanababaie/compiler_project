final int LIMIT = 10;
int counter = 0;
bool flag = true;
int data[3] = {1, 2, 3};
int next() {
    counter = counter + 1;
    return counter + LIMIT + data[0];
}
int main() { print next(); return 0; }
