// README.md section 20, Test 1 — function coverage.
// Expected: Functions found: 3, Functions covered: 2 (sub is never called).
int add(int a, int b) {
    return a + b;
}

int sub(int a, int b) {
    return a - b;
}

int main() {
    add(1, 2);
}
