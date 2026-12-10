#include <bits/stdc++.h>
int main() { int n; std::cin >> n; int x = 0; for (int i = 0; i < n; i++) { int a; std::cin >> a; x ^= a; } std::cout << (x ? "First" : "Second") << "\n"; }
