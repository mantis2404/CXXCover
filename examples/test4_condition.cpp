// README.md section 20, Test 4 — condition coverage.
// Running all four (a, b) combinations should cover both C1 and C2 (each
// observed both TRUE and FALSE): Conditions found: 2, covered: 2.
bool check(bool a, bool b) {
    return a && b;
}

int main() {
    check(true, true);
    check(true, false);
    check(false, true);
    check(false, false);
}
