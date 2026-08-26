// README.md section 20, Test 5 — short-circuit evaluation.
// check(false) must leave `calls` at 0, and C2 (expensive()) must be
// recorded as NOT_EVALUATED rather than FALSE.
int calls = 0;

bool expensive() {
    ++calls;
    return true;
}

bool check(bool a) {
    return a && expensive();
}

int main() {
    check(false);
    return calls;
}
