#include <bits/stdc++.h>
// n >= 4 で落ちる
int main() { int n; std::cin >> n; if (n >= 4) { std::cerr << "boom n=" << n << "\n"; std::abort(); } int x = 0; for (int i = 0; i < n; i++) { int a; std::cin >> a; x ^= a; } std::cout << (x ? "First" : "Second") << "\n"; }
