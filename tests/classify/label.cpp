#include <bits/stdc++.h>
// 愚直解の出力（標準入力）と、入力ファイル（第 1 引数）の n でラベルを作る
int main(int argc, char** argv) {
    std::string ans; std::cin >> ans;
    std::ifstream in(argv[1]); int n; in >> n;
    std::cout << ans << "-n" << (n % 2 ? "odd" : "even") << "\n";
}
