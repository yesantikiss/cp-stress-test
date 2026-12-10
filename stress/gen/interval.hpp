#pragma once

// 区間: interval / intervals

#include "core.hpp"

namespace stress {

// 区間の形。
//   random  : l と r を独立に引いて並べたもの
//   nested  : どの 2 つも、交わらないか一方が他方を含む（laminar）。同じ区間が重なることもある
//   disjoint: どの 2 つも共通の点を持たない
//   unit    : 長さが最小（strict でなければ l = r、strict なら r = l + 1）
//   wide    : 全体に近い（l - lo と hi - r がどちらも (hi - lo) / 8 以下）
enum class IntervalShape { mixed, random, nested, disjoint, unit, wide };

// 閉区間 [l, r]。
struct Interval {
    ll l, r;
    friend bool operator==(const Interval&, const Interval&) = default;
    friend auto operator<=>(const Interval&, const Interval&) = default;
};

struct Intervals : std::vector<Interval> {};

struct IntervalOpt {
    IntervalShape shape = IntervalShape::mixed;
    bool strict = false;  // true なら l < r（false なら l <= r）
};

template <class G>
class IntervalOps {
    G& self() { return static_cast<G&>(*this); }

  public:

    // [lo, hi] に含まれる区間を 1 個。形は random / unit / wide（nested と disjoint はエラー）。
    // mixed で選んだ形は "interval=形" のタグにする。
    Interval interval(ll lo, ll hi, IntervalOpt opt = {}) {
        check_range("interval", lo, hi, opt.strict);
        IntervalShape shape = opt.shape;
        if (shape == IntervalShape::nested || shape == IntervalShape::disjoint)
            gen_error(std::string("interval: shape ") + shape_name(shape) + " needs several intervals (use intervals)");
        if (shape == IntervalShape::mixed) {
            static constexpr IntervalShape all[] = {IntervalShape::random, IntervalShape::random, IntervalShape::unit,
                                                    IntervalShape::wide};
            shape = all[self().uniform(0, std::size(all) - 1)];
            self().tag(std::string("interval=") + shape_name(shape));
        }
        return one(lo, hi, shape, opt.strict);
    }

    // [lo, hi] に含まれる区間を k 個（順番はランダム）。mixed で選んだ形は "intervals=形" のタグにする。
    Intervals intervals(ll k, ll lo, ll hi, IntervalOpt opt = {}) {
        if (k < 0) gen_error("intervals: k must be >= 0");
        check_range("intervals", lo, hi, opt.strict);
        const ll u = opt.strict ? 2 : 1;  // 1 個の区間が使う点の数の最小
        const ll points = hi - lo + 1;
        const bool disjoint_fits = k <= points / u;
        IntervalShape shape = opt.shape;
        if (shape == IntervalShape::mixed) {
            std::vector<IntervalShape> cand{IntervalShape::random, IntervalShape::random, IntervalShape::nested,
                                            IntervalShape::unit, IntervalShape::wide};
            if (disjoint_fits) cand.push_back(IntervalShape::disjoint);
            shape = self().choice(cand);
            self().tag(std::string("intervals=") + shape_name(shape));
        }
        Intervals res;
        res.reserve(k);
        switch (shape) {
            case IntervalShape::nested: nested(res, k, lo, hi, u); break;
            case IntervalShape::disjoint:
                if (!disjoint_fits)
                    gen_error("intervals: " + std::to_string(k) + " disjoint intervals don't fit in [" +
                              std::to_string(lo) + ", " + std::to_string(hi) + "]" + (opt.strict ? " with l < r" : ""));
                if (k > 0) place(res, lo, hi, k, u);
                break;
            default:
                for (ll t = 0; t < k; ++t) res.push_back(one(lo, hi, shape, opt.strict));
                break;
        }
        self().shuffle(res);
        return res;
    }

  private:
    static const char* shape_name(IntervalShape s) {
        switch (s) {
            case IntervalShape::random: return "random";
            case IntervalShape::nested: return "nested";
            case IntervalShape::disjoint: return "disjoint";
            case IntervalShape::unit: return "unit";
            case IntervalShape::wide: return "wide";
            default: return "mixed";
        }
    }
    static void check_range(const char* name, ll lo, ll hi, bool strict) {
        const std::string range = "[" + std::to_string(lo) + ", " + std::to_string(hi) + "]";
        if (lo > hi) gen_error(std::string(name) + ": lo > hi " + range);
        if (strict && lo == hi) gen_error(std::string(name) + ": no interval with l < r in " + range);
        if (static_cast<__int128>(hi) - lo >= std::numeric_limits<ll>::max())
            gen_error(std::string(name) + ": hi - lo must be below 2^63 - 1 " + range);
    }
    Interval one(ll lo, ll hi, IntervalShape shape, bool strict) {
        const ll gap = strict ? 1 : 0;
        switch (shape) {
            case IntervalShape::unit: {
                const ll l = self().i(lo, hi - gap);
                return {l, l + gap};
            }
            case IntervalShape::wide: {
                const ll d = (hi - lo) / 8;
                return {self().i(lo, lo + d), self().i(hi - d, hi)};
            }
            default: {
                ll a = self().i(lo, hi), b = self().i(lo, hi);
                while (strict && a == b) b = self().i(lo, hi);
                if (a > b) std::swap(a, b);
                return {a, b};
            }
        }
    }
    // [lo, hi] を c 個の区切り（各 u 点以上）に分け、それぞれの中から 1 個ずつ区間を取って res に足す。
    // 足した区間の位置を返す。区切りが重ならないので、取った区間はどの 2 つも交わらない。
    std::vector<std::size_t> place(Intervals& res, ll lo, ll hi, ll c, ll u) {
        std::vector<std::size_t> idx;
        idx.reserve(c);
        ll a = lo;
        for (ll len : self().partition(hi - lo + 1, c, u)) {
            const ll b = a + len - 1;
            const ll l = self().i(a, b - (u - 1));
            const ll r = self().i(l + (u - 1), b);
            idx.push_back(res.size());
            res.push_back({l, r});
            a = b + 1;
        }
        return idx;
    }
    // laminar な k 個。[a, b] に c 個を入れるとき、t 個（1 <= t <= c、互いに交わらない区間が入る数まで）の
    // 外側の区間を交わらないように置き、残りの c - t 個をそれぞれの内側に分けて同じことをくり返す。
    // 外側の区間は u 点以上あるので、内側には必ず 1 個以上入る（狭いと親と同じ区間になる）。
    void nested(Intervals& res, ll k, ll lo, ll hi, ll u) {
        struct Job {
            ll a, b, c;
        };
        std::vector<Job> jobs;
        if (k > 0) jobs.push_back({lo, hi, k});
        while (!jobs.empty()) {
            const auto [a, b, c] = jobs.back();
            jobs.pop_back();
            const ll lim = std::min(c, (b - a + 1) / u);
            // 半々で外側を 1〜2 個に絞り、深い入れ子も出るようにする
            const ll t = self().coin() ? self().i(1, std::min<ll>(2, lim)) : self().i(1, lim);
            const auto idx = place(res, a, b, t, u);
            const auto inner = self().partition(c - t, t);
            for (ll j = 0; j < t; ++j)
                if (inner[j] > 0) jobs.push_back({res[idx[j]].l, res[idx[j]].r, inner[j]});
        }
    }
};

}  // namespace stress
