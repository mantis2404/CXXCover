// README.md section 21 — hidden-test-style constructs: nested decisions,
// (a && b) || c, a && (b || c), !a, loops, and side effects guarded by
// short-circuiting.
int x = 0;

bool valid(int v) {
    return v > 0;
}

bool check_permission(int v) {
    return v < 100;
}

int classify(bool a, bool b, bool c) {
    if ((a && b) || c)
        return 1;

    if (a && (b || c))
        return 2;

    if (!a)
        return 3;

    return 0;
}

void nested(bool a, bool b, bool c) {
    if (a) {
        if (b && c) {
            x += 1;
        }
    }
}

int loopSum(bool a, bool b) {
    int total = 0;
    while (a && b) {
        total += 1;
        b = false;
    }
    return total;
}

void guarded(bool a) {
    if (a && ++x > 10)
        x += 100;
}

void access(int v) {
    if (valid(v) && check_permission(v))
        x += 1;
}

int main() {
    classify(true, true, false);
    classify(false, true, true);
    classify(false, false, false);
    nested(true, true, true);
    nested(false, false, false);
    loopSum(true, true);
    loopSum(false, true);
    guarded(false);
    guarded(true);
    access(5);
    access(-1);
    return 0;
}
