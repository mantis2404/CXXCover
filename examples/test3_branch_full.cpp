// README.md section 20, Test 3 — branch coverage, both outcomes.
// Expected: Branches found: 2, Branches covered: 2.
int sign(int x) {
    if (x >= 0)
        return 1;

    return -1;
}

int main() {
    sign(10);
    sign(-10);
}
