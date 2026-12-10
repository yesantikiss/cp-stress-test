#include <bits/stdc++.h>
// わざと間違えた解: 石の合計の偶奇で決める
int main() { int n; std::cin >> n; int s = 0; for (int i = 0; i < n; i++) { int a; std::cin >> a; s += a; } std::cout << (s % 2 ? "First" : "Second") << "\n"; }
