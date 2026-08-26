// README.md section 20, Test 2 — branch coverage, one outcome only.
// Expected: Branches found: 2, Branches covered: 1 (only the TRUE outcome
// of `x >= 0` executes).
int sign(int x) {
    if (x >= 0)
        return 1;

    return -1;
}

int main() {
    sign(10);
}
