#include <bits/stdc++.h>
// 2 行出す（そのままのラベルに改行が入る）。末尾の空白と空行は分類では無視される
int main() { int n; std::cin >> n; int x = 0; for (int i = 0; i < n; i++) { int a; std::cin >> a; x ^= a; } std::cout << n % 2 << "  \n" << (x ? "a/b" : "") << "\n\n"; }
