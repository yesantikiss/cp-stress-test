#include <bits/stdc++.h>
// n >= 3 で止まらない
int main() { int n; std::cin >> n; if (n >= 3) for (;;) {} int x = 0; for (int i = 0; i < n; i++) { int a; std::cin >> a; x ^= a; } std::cout << (x ? "First" : "Second") << "\n"; }
