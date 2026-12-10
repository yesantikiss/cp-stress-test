#include <bits/stdc++.h>
// xor - 1 を出す（-1, 0, 1, 2）
int main() { int n; std::cin >> n; int x = 0; for (int i = 0; i < n; i++) { int a; std::cin >> a; x ^= a; } std::cout << x - 1 << "\n"; }
