#pragma once

// 点群: points

#include "core.hpp"

namespace stress {

// 点群の形。
//   random : 範囲内で一様（範囲が狭ければ重複や 3 点共線が自然に出る）
//   general: 相異なり、どの 3 点も一直線上にない
//   convex : 凸位置（どの点も残りの点の凸包の外。on_edge なら凸包の辺の上の点も混ぜる）
//   line   : 全点が 1 直線上（軸に平行・斜め 45 度・その他の傾き）
//   cluster: 2 から 4 か所に固まる
//   grid   : 小さい格子（間隔は x と y で別）の上に乗る。共線が多い
//   same   : 全点が同じ
enum class PointShape { mixed, random, general, convex, line, cluster, grid, same };

// 並び順。
//   shuffle: ランダム
//   ccw / cw: 凸包を反時計回り / 時計回りに一周する順（convex のときだけ）。始点はランダム
//   sorted : x、次に y の小さい順
enum class PointOrder { shuffle, ccw, cw, sorted };

struct Point {
    ll x, y;
    friend bool operator==(const Point&, const Point&) = default;
    friend auto operator<=>(const Point&, const Point&) = default;
};

struct Points : std::vector<Point> {};

struct PointOpt {
    PointShape shape = PointShape::mixed;
    bool distinct = false;  // 同じ点を出さない（general と convex は常に相異なる）
    PointOrder order = PointOrder::shuffle;
    bool on_edge = false;  // convex で、凸包の辺の上の点（頂点でない点）も混ぜる
};

template <class G>
class PointOps {
    G& self() { return static_cast<G&>(*this); }

  public:

    // x, y とも [lo, hi] の整数座標の点を n 個。mixed で選んだ形は "points=形" のタグにする。
    Points points(ll n, ll lo, ll hi, PointOpt opt = {}) { return points(n, Range{lo, hi}, Range{lo, hi}, opt); }

    // x は [xr.lo, xr.hi]、y は [yr.lo, yr.hi]。
    Points points(ll n, Range xr, Range yr, PointOpt opt = {}) {
        if (n < 0) gen_error("points: n must be >= 0");
        check_range("x", xr);
        check_range("y", yr);
        const bool convex_only = opt.order == PointOrder::ccw || opt.order == PointOrder::cw || opt.on_edge;
        if (convex_only && opt.shape != PointShape::mixed && opt.shape != PointShape::convex)
            gen_error(std::string("points: ") + (opt.on_edge ? ".on_edge" : "order ccw / cw") +
                      " needs shape convex (got " + shape_name(opt.shape) + ")");
        if (opt.shape == PointShape::same && opt.distinct && n >= 2)
            gen_error("points: shape same with .distinct needs n <= 1");
        Box b{xr.lo, yr.lo, xr.hi - xr.lo, yr.hi - yr.lo};
        Points res;
        res.reserve(n);
        if (opt.shape != PointShape::mixed) {
            if (!make_points(res, n, b, opt.shape, opt))
                gen_error(std::string("points: can't place ") + std::to_string(n) + " points of shape " +
                          shape_name(opt.shape) + (opt.on_edge ? " (with .on_edge)" : "") +
                          (opt.distinct ? " (distinct)" : "") + " in x [" + std::to_string(xr.lo) + ", " +
                          std::to_string(xr.hi) + "], y [" + std::to_string(yr.lo) + ", " + std::to_string(yr.hi) +
                          "]");
        } else {
            std::vector<PointShape> cand;
            if (convex_only) {
                cand = {PointShape::convex};
            } else {
                cand = {PointShape::random, PointShape::random, PointShape::general, PointShape::convex,
                        PointShape::line,   PointShape::cluster, PointShape::grid};
                if (!opt.distinct || n <= 1) cand.push_back(PointShape::same);
            }
            // 選んだ形で作れなければ、その形を候補から外して選び直す
            while (true) {
                if (cand.empty())
                    gen_error("points: can't place " + std::to_string(n) + " points in x [" + std::to_string(xr.lo) +
                              ", " + std::to_string(xr.hi) + "], y [" + std::to_string(yr.lo) + ", " +
                              std::to_string(yr.hi) + "]" + (opt.distinct ? " (distinct)" : "") +
                              (opt.on_edge ? " (convex with .on_edge)" : convex_only ? " (convex)" : ""));
                const PointShape s = self().choice(cand);
                res.clear();
                if (make_points(res, n, b, s, opt)) {
                    self().tag(std::string("points=") + shape_name(s));
                    break;
                }
                cand.erase(std::remove(cand.begin(), cand.end(), s), cand.end());
            }
        }
        if (opt.order == PointOrder::sorted) std::sort(res.begin(), res.end());
        else if (opt.order == PointOrder::shuffle) self().shuffle(res);
        return res;
    }

  private:
    // 左下 (x0, y0)、幅 sx、高さ sy（x は x0..x0+sx）。
    struct Box {
        ll x0, y0, sx, sy;
    };
    using i128 = __int128;
    static constexpr ll max_span = 4'000'000'000'000'000'000LL;  // 差の積が __int128 に収まるように

    static const char* shape_name(PointShape s) {
        switch (s) {
            case PointShape::random: return "random";
            case PointShape::general: return "general";
            case PointShape::convex: return "convex";
            case PointShape::line: return "line";
            case PointShape::cluster: return "cluster";
            case PointShape::grid: return "grid";
            case PointShape::same: return "same";
            default: return "mixed";
        }
    }
    static void check_range(const char* axis, Range r) {
        const std::string range = "[" + std::to_string(r.lo) + ", " + std::to_string(r.hi) + "]";
        if (r.lo > r.hi) gen_error(std::string("points: ") + axis + " range " + range + " is invalid (lo > hi)");
        if (static_cast<i128>(r.hi) - r.lo > max_span)
            gen_error(std::string("points: ") + axis + " range " + range + " must be at most 4e18 wide");
    }
    static i128 cells(const Box& b) { return static_cast<i128>(b.sx + 1) * (b.sy + 1); }
    static ll gcd_abs(ll a, ll b) { return std::gcd(a < 0 ? -a : a, b < 0 ? -b : b); }
    static i128 cross(ll ax, ll ay, ll bx, ll by) { return static_cast<i128>(ax) * by - static_cast<i128>(ay) * bx; }

    bool make_points(Points& res, ll n, const Box& b, PointShape s, const PointOpt& opt) {
        switch (s) {
            case PointShape::random: return random_points(res, n, b, opt.distinct);
            case PointShape::general: return general_points(res, n, b);
            case PointShape::convex: return convex_points(res, n, b, opt);
            case PointShape::line: return line_points(res, n, b, opt.distinct);
            case PointShape::cluster: return cluster_points(res, n, b, opt.distinct);
            case PointShape::grid: return grid_points(res, n, b, opt.distinct);
            case PointShape::same: {
                if (opt.distinct && n >= 2) return false;
                const Point p{self().i(b.x0, b.x0 + b.sx), self().i(b.y0, b.y0 + b.sy)};
                res.assign(n, p);
                return true;
            }
            default: return false;
        }
    }

    Point any_point(const Box& b) { return {self().i(b.x0, b.x0 + b.sx), self().i(b.y0, b.y0 + b.sy)}; }

    // 箱の中の相異なる n 点（順番はランダム）。足りなければ false。
    bool distinct_points(Points& res, ll n, const Box& b) {
        const i128 c = cells(b);
        if (c < n) return false;
        if (c <= static_cast<i128>(n) * 4 + 16) {
            const ll w = b.sx + 1;
            for (ll id : self().distinct(n, 0, static_cast<ll>(c) - 1)) res.push_back({b.x0 + id % w, b.y0 + id / w});
            return true;
        }
        std::set<Point> seen;
        while (static_cast<ll>(res.size()) < n) {
            const Point p = any_point(b);
            if (seen.insert(p).second) res.push_back(p);
        }
        return true;
    }

    bool random_points(Points& res, ll n, const Box& b, bool distinct) {
        if (distinct) return distinct_points(res, n, b);
        for (ll k = 0; k < n; ++k) res.push_back(any_point(b));
        return true;
    }

    // ---------- general ----------

    // p を足しても「相異なり 3 点共線なし」が保たれるか。O(k log k)。
    static bool can_add(const Points& pts, Point p) {
        std::vector<std::pair<ll, ll>> dirs;
        dirs.reserve(pts.size());
        for (const auto& q : pts) {
            ll dx = q.x - p.x, dy = q.y - p.y;
            if (dx == 0 && dy == 0) return false;
            const ll g = gcd_abs(dx, dy);
            dx /= g, dy /= g;
            if (dx < 0 || (dx == 0 && dy < 0)) dx = -dx, dy = -dy;
            dirs.push_back({dx, dy});
        }
        std::sort(dirs.begin(), dirs.end());
        return std::adjacent_find(dirs.begin(), dirs.end()) == dirs.end();
    }
    static bool is_prime(ll p) {
        if (p < 2) return false;
        for (ll d = 2; d * d <= p; ++d)
            if (p % d == 0) return false;
        return true;
    }

    bool general_points(Points& res, ll n, const Box& b) {
        if (n <= 2) return distinct_points(res, n, b);
        // 放物線 y = a x^2 + b x + c (mod p) 上の点はどの 3 点も共線でない（直線と放物線は mod p でも 2 点までしか交わらない）。
        // p は n 以上の最小の素数で、p - 1 が幅と高さの両方に収まれば使える。
        ll p = n;
        while (!is_prime(p)) ++p;
        const bool parabola_ok = p - 1 <= std::min(b.sx, b.sy);
        // 点が多いときは O(n^2 log n) の引き直しをやめて放物線にする
        if (!(parabola_ok && n > 2000)) {
            ll fails = 0;
            while (static_cast<ll>(res.size()) < n && fails < 200) {
                const Point q = any_point(b);
                if (can_add(res, q)) res.push_back(q), fails = 0;
                else ++fails;
            }
            if (static_cast<ll>(res.size()) == n) return true;
            res.clear();
        }
        if (!parabola_ok) return false;
        const ll a = self().uniform(1, p - 1), bb = self().uniform(0, p - 1), c = self().uniform(0, p - 1);
        const bool swap = self().coin(), flip_x = self().coin(), flip_y = self().coin();
        const ll kx = self().i(1, b.sx / (p - 1)), ky = self().i(1, b.sy / (p - 1));
        const ll ox = self().i(b.x0, b.x0 + b.sx - (p - 1) * kx), oy = self().i(b.y0, b.y0 + b.sy - (p - 1) * ky);
        for (ll t : self().distinct(n, 0, p - 1)) {
            ll u = t, v = static_cast<ll>(((static_cast<i128>(a) * t % p * t) + static_cast<i128>(bb) * t + c) % p);
            if (swap) std::swap(u, v);
            if (flip_x) u = p - 1 - u;
            if (flip_y) v = p - 1 - v;
            res.push_back({ox + u * kx, oy + v * ky});
        }
        return true;
    }

    // ---------- convex ----------

    // 和が 0 になる N 個の整数（Valtr の方法の片方の軸）。正の部分の和は sx 以下になる。
    std::vector<ll> valtr_components(ll N, ll sx) {
        std::vector<ll> xs(N);
        for (auto& x : xs) x = self().uniform(0, sx);
        std::sort(xs.begin(), xs.end());
        std::vector<ll> comp;
        comp.reserve(N);
        ll last1 = xs.front(), last2 = xs.front();
        for (ll k = 1; k + 1 < N; ++k) {
            if (self().coin()) comp.push_back(xs[k] - last1), last1 = xs[k];
            else comp.push_back(last2 - xs[k]), last2 = xs[k];
        }
        comp.push_back(xs.back() - last1);
        comp.push_back(last2 - xs.back());
        return comp;
    }
    static int half(ll x, ll y) { return (y > 0 || (y == 0 && x > 0)) ? 0 : 1; }

    // 幅 sx、高さ sy に収まる、ちょうど k 頂点（k >= 3）の狭義凸多角形の頂点を反時計回りに。
    // 左下が (0, 0) とは限らない（後で動かす）。作れなければ空。
    std::vector<Point> convex_polygon(ll k, ll sx, ll sy) {
        if (sx <= 0 || sy <= 0) return {};
        // Valtr の方法: 和が 0 の整数ベクトルを偏角順に並べてつなぐと凸多角形になる。
        // 整数なので向きが同じベクトルはまとめる（頂点が減る）。足りなければ N を増やし、余れば頂点を間引く。
        const ll cap = std::max<ll>(k, std::min<ll>(64 * k + 64, 4 * (std::min<ll>(sx, 1 << 20) + std::min<ll>(sy, 1 << 20)) + 16));  // N の上限
        ll N = k;
        for (int attempt = 0; attempt < 24; ++attempt) {
            auto xc = valtr_components(N, sx), yc = valtr_components(N, sy);
            self().shuffle(yc);
            std::vector<std::pair<ll, ll>> vs;
            vs.reserve(N);
            for (ll j = 0; j < N; ++j)
                if (xc[j] != 0 || yc[j] != 0) vs.push_back({xc[j], yc[j]});
            std::sort(vs.begin(), vs.end(), [](const auto& a, const auto& b) {
                const int ha = half(a.first, a.second), hb = half(b.first, b.second);
                if (ha != hb) return ha < hb;
                return cross(a.first, a.second, b.first, b.second) > 0;
            });
            std::vector<std::pair<ll, ll>> merged;
            for (const auto& v : vs) {
                if (!merged.empty()) {
                    auto& w = merged.back();
                    if (half(w.first, w.second) == half(v.first, v.second) && cross(w.first, w.second, v.first, v.second) == 0) {
                        w.first += v.first, w.second += v.second;
                        continue;
                    }
                }
                merged.push_back(v);
            }
            const ll m = static_cast<ll>(merged.size());
            if (m >= k) {
                std::vector<Point> poly;
                poly.reserve(m);
                ll x = 0, y = 0;
                for (const auto& [dx, dy] : merged) {
                    poly.push_back({x, y});
                    x += dx, y += dy;
                }
                if (m == k) return poly;
                auto keep = self().distinct(k, 0, m - 1);
                std::sort(keep.begin(), keep.end());
                std::vector<Point> sel;
                sel.reserve(k);
                for (ll id : keep) sel.push_back(poly[id]);
                return sel;
            }
            if (attempt >= 4) N = std::min(cap, N * 2);
        }
        return tight_polygon(k, sx, sy);
    }

    // 狭い箱向け。短い原始ベクトル v と -v の組を安い順に選んで、点対称な凸多角形を作る（k が奇数なら
    // k + 1 頂点から 1 個除くか、(1, 0), (0, 1), (-1, -1) の三角形を足す）。Valtr の方法より多くの頂点が入る。
    // 作れなければ空。
    std::vector<Point> tight_polygon(ll k, ll sx, ll sy) {
        if (k % 2 == 1) {
            // 頂点 k + 1 個から 1 個除いても狭義凸のまま。だめなら三角形を足す作り方
            auto poly = tight_polygon_impl(k + 1, sx, sy);
            if (!poly.empty()) {
                poly.erase(poly.begin() + self().uniform(0, k));
                return poly;
            }
        }
        return tight_polygon_impl(k, sx, sy);
    }
    std::vector<Point> tight_polygon_impl(ll k, ll sx, ll sy) {
        const bool odd = k % 2 == 1;
        ll need = (k - (odd ? 3 : 0)) / 2, bx = sx - (odd ? 1 : 0), by = sy - (odd ? 1 : 0);
        if (bx < 0 || by < 0) return {};
        // 上半平面の原始ベクトルを |x| + |y| の小さい順に（同じ長さの中はランダム）
        std::vector<std::pair<ll, ll>> vs;
        if (odd) vs = {{1, 0}, {0, 1}, {-1, -1}};
        ll ux = 0, uy = 0;  // 使った |x|、|y| の和
        for (ll c = 1; need > 0 && c <= bx + by; ++c) {
            std::vector<std::pair<ll, ll>> cand;
            for (ll y = 0; y <= std::min(c, by); ++y) {
                const ll ax = c - y;
                if (ax > bx) continue;
                for (int sg = 0; sg < (ax == 0 || y == 0 ? 1 : 2); ++sg) {  // x = ax と -ax（同じ向きになるものは 1 回）
                    const ll x = sg == 0 ? ax : -ax;
                    if (std::gcd(ax, y) != 1) continue;
                    if (odd && ((x == 1 && y == 0) || (x == 0 && y == 1) || (x == 1 && y == 1))) continue;
                    cand.push_back({x, y});
                }
            }
            self().shuffle(cand);
            for (const auto& [x, y] : cand) {
                if (need == 0) break;
                const ll ax = x < 0 ? -x : x;
                if (ux + ax > bx || uy + y > by) continue;
                ux += ax, uy += y;
                vs.push_back({x, y});
                vs.push_back({-x, -y});
                --need;
            }
        }
        if (need > 0) return {};
        std::sort(vs.begin(), vs.end(), [](const auto& a, const auto& b) {
            const int ha = half(a.first, a.second), hb = half(b.first, b.second);
            if (ha != hb) return ha < hb;
            return cross(a.first, a.second, b.first, b.second) > 0;
        });
        std::vector<Point> poly;
        ll x = 0, y = 0;
        const bool flip = self().coin();  // 左右反転（点対称なので上下反転は同じ形になる）
        for (const auto& [dx, dy] : vs) {
            poly.push_back({flip ? -x : x, y});
            x += dx, y += dy;
        }
        if (flip) std::reverse(poly.begin(), poly.end());  // 反転で時計回りになるので戻す
        return poly;
    }

    // 頂点 poly（反時計回り）を、左下を揃えて箱の中のランダムな位置に置く。
    void place_polygon(Points& res, std::vector<Point> poly, const Box& b) {
        ll minx = poly[0].x, maxx = poly[0].x, miny = poly[0].y, maxy = poly[0].y;
        for (const auto& p : poly) {
            minx = std::min(minx, p.x), maxx = std::max(maxx, p.x);
            miny = std::min(miny, p.y), maxy = std::max(maxy, p.y);
        }
        const ll ox = self().i(b.x0, b.x0 + b.sx - (maxx - minx)), oy = self().i(b.y0, b.y0 + b.sy - (maxy - miny));
        for (auto& p : poly) res.push_back({p.x - minx + ox, p.y - miny + oy});
    }

    bool convex_points(Points& res, ll n, const Box& b, const PointOpt& opt) {
        if (n <= 2) {
            if (!distinct_points(res, n, b)) return false;
            if (n == 2 && opt.order != PointOrder::shuffle && opt.order != PointOrder::sorted && self().coin())
                std::swap(res[0], res[1]);
            return true;
        }
        std::vector<Point> poly;
        if (!opt.on_edge || n == 3) {
            poly = convex_polygon(n, b.sx, b.sy);
            if (poly.empty()) return false;
        } else {
            poly = convex_with_edge_points(n, b);
            if (poly.empty()) return false;
        }
        // 始点をランダムにずらし、cw なら逆にする
        std::rotate(poly.begin(), poly.begin() + self().uniform(0, n - 1), poly.end());
        if (opt.order == PointOrder::cw) std::reverse(poly.begin(), poly.end());
        place_polygon(res, std::move(poly), b);
        return true;
    }

    // 頂点 k 個（3 <= k <= n - 1）の凸多角形の辺の上に n - k 個の点を足したもの（反時計回り）。
    // 辺の上に格子点が要るので、幅と高さを s で割った箱で多角形を作ってから s 倍する（どの辺にも s - 1 個以上の格子点がある）。
    std::vector<Point> convex_with_edge_points(ll n, const Box& b) {
        std::vector<ll> ks;
        for (int t = 0; t < 8; ++t) ks.push_back(self().i(3, n - 1));
        ks.push_back(3);
        ks.push_back(n - 1);
        for (ll k : ks) {
            const ll m = n - k;
            const ll s = 1 + (m + k - 1) / k;
            auto poly = convex_polygon(k, b.sx / s, b.sy / s);
            if (poly.empty()) continue;
            for (auto& p : poly) p.x *= s, p.y *= s;
            // 各辺 j の内側の格子点は poly[j] + t * (e / g)（1 <= t <= g - 1）
            std::vector<ll> g(k);
            std::vector<std::pair<ll, ll>> unit(k);
            for (ll j = 0; j < k; ++j) {
                const Point& p = poly[j];
                const Point& q = poly[(j + 1) % k];
                g[j] = gcd_abs(q.x - p.x, q.y - p.y);
                unit[j] = {(q.x - p.x) / g[j], (q.y - p.y) / g[j]};
            }
            std::vector<std::vector<ll>> pick(k);
            std::set<std::pair<ll, ll>> used;
            ll got = 0;
            while (got < m) {
                const ll j = self().uniform(0, k - 1);
                if (g[j] < 2) continue;
                const ll t = self().uniform(1, g[j] - 1);
                if (used.insert({j, t}).second) pick[j].push_back(t), ++got;
            }
            std::vector<Point> out;
            out.reserve(n);
            for (ll j = 0; j < k; ++j) {
                out.push_back(poly[j]);
                std::sort(pick[j].begin(), pick[j].end());
                for (ll t : pick[j]) out.push_back({poly[j].x + unit[j].first * t, poly[j].y + unit[j].second * t});
            }
            return out;
        }
        return {};
    }

    // ---------- line ----------

    bool line_points(Points& res, ll n, const Box& b, bool distinct) {
        const ll need = distinct ? n : 1;  // 直線上に要る格子点の数
        if (need <= 1 && n <= 1) {
            if (n == 1) res.push_back(any_point(b));
            return true;
        }
        // 向き (dx, dy)（dx >= 0）と、その向きで箱に入る点の数 T
        auto count = [&](ll dx, ll dy) -> i128 {
            i128 t = std::numeric_limits<ll>::max();
            if (dx != 0) t = std::min<i128>(t, b.sx / dx);
            if (dy != 0) t = std::min<i128>(t, b.sy / (dy < 0 ? -dy : dy));
            return t + 1;
        };
        std::vector<std::pair<ll, ll>> cand;
        const ll sgn = self().coin() ? 1 : -1;
        for (auto d : {std::pair<ll, ll>{1, 0}, {0, 1}, {1, sgn}})
            if (count(d.first, d.second) >= need) cand.push_back(d);
        if (need >= 2) {
            const ll ax = b.sx / (need - 1), ay = b.sy / (need - 1);
            if (ax >= 1 && ay >= 1) {
                ll dx = self().uniform(1, ax), dy = self().uniform(1, ay) * sgn;
                const ll g = gcd_abs(dx, dy);
                cand.push_back({dx / g, dy / g});
                cand.push_back({dx / g, dy / g});
            }
        } else {
            ll dx = self().uniform(1, std::max<ll>(1, b.sx)), dy = self().uniform(1, std::max<ll>(1, b.sy)) * sgn;
            const ll g = gcd_abs(dx, dy);
            if (count(dx / g, dy / g) >= 2) {
                cand.push_back({dx / g, dy / g});
                cand.push_back({dx / g, dy / g});
            }
        }
        if (cand.empty()) return false;
        const auto [dx, dy] = self().choice(cand);
        const ll T = static_cast<ll>(count(dx, dy));
        // 始点 (x, y) から t * (dx, dy)（0 <= t < T）
        const ll x = self().i(b.x0, b.x0 + b.sx - (T - 1) * dx);
        const ll ady = dy < 0 ? -dy : dy;
        ll y = self().i(b.y0, b.y0 + b.sy - (T - 1) * ady);
        if (dy < 0) y += (T - 1) * ady;
        std::vector<ll> ts;
        if (distinct) ts = self().distinct(n, 0, T - 1);
        else
            for (ll k = 0; k < n; ++k) ts.push_back(self().i(0, T - 1));
        for (ll t : ts) res.push_back({x + t * dx, y + t * dy});
        return true;
    }

    // ---------- cluster ----------

    bool cluster_points(Points& res, ll n, const Box& b, bool distinct) {
        if (n == 0) return true;
        if (distinct && cells(b) < n) return false;
        const ll c = n == 1 ? 1 : self().i(2, std::min<ll>(4, n));
        const auto cnt = self().partition(n, c, 1);
        std::set<Point> used;
        const ll rmax = std::max<ll>(1, std::max(b.sx, b.sy) / 16);
        for (ll j = 0; j < c; ++j) {
            const ll k = cnt[j];
            ll r = self().i(0, rmax);
            auto rx = [&] { return std::min(r, b.sx / 2); };
            auto ry = [&] { return std::min(r, b.sy / 2); };
            auto area = [&] { return static_cast<i128>(2 * rx() + 1) * (2 * ry() + 1); };
            // 相異なるなら、まだ使っていない点が k 個は入るまで広げる（箱全体まで）
            if (distinct)
                while (area() < static_cast<i128>(2 * k) + static_cast<i128>(used.size()) &&
                       (rx() < b.sx / 2 || ry() < b.sy / 2))
                    r = r == 0 ? 1 : std::min<ll>(r * 2, max_span);
            const ll cx = self().i(b.x0 + rx(), b.x0 + b.sx - rx()), cy = self().i(b.y0 + ry(), b.y0 + b.sy - ry());
            // 箱の端の 1 列（幅が奇数のとき）も使えるように、正方形が箱からはみ出す分は箱の中に収める
            Box sq{cx - rx(), cy - ry(), 2 * rx(), 2 * ry()};
            if (sq.x0 + sq.sx > b.x0 + b.sx) sq.sx = b.x0 + b.sx - sq.x0;
            if (sq.y0 + sq.sy > b.y0 + b.sy) sq.sy = b.y0 + b.sy - sq.y0;
            if (!distinct) {
                for (ll t = 0; t < k; ++t) res.push_back(any_point(sq));
                continue;
            }
            if (cells(sq) <= static_cast<i128>(4) * (k + static_cast<ll>(used.size())) + 16) {
                std::vector<Point> free;
                for (ll y = sq.y0; y <= sq.y0 + sq.sy; ++y)
                    for (ll x = sq.x0; x <= sq.x0 + sq.sx; ++x)
                        if (!used.count({x, y})) free.push_back({x, y});
                if (static_cast<ll>(free.size()) < k) {
                    // 正方形の中が埋まっていれば、箱全体の空いている点を使う
                    free.clear();
                    if (cells(b) > static_cast<i128>(4) * (k + static_cast<ll>(used.size())) + 16) {
                        std::set<Point> picked;
                        while (k > static_cast<ll>(free.size())) {
                            const Point p = any_point(b);
                            if (!used.count(p) && picked.insert(p).second) free.push_back(p);
                        }
                    } else {
                        for (ll y = b.y0; y <= b.y0 + b.sy; ++y)
                            for (ll x = b.x0; x <= b.x0 + b.sx; ++x)
                                if (!used.count({x, y})) free.push_back({x, y});
                    }
                    if (static_cast<ll>(free.size()) < k) return false;
                }
                for (ll t = 0; t < k; ++t) {
                    std::swap(free[t], free[self().uniform(t, static_cast<ll>(free.size()) - 1)]);
                    used.insert(free[t]);
                    res.push_back(free[t]);
                }
            } else {
                for (ll t = 0; t < k;) {
                    const Point p = any_point(sq);
                    if (used.insert(p).second) res.push_back(p), ++t;
                }
            }
        }
        return true;
    }

    // ---------- grid ----------

    bool grid_points(Points& res, ll n, const Box& b, bool distinct) {
        if (n == 0) return true;
        if (distinct && cells(b) < n) return false;
        const ll W = b.sx + 1 > n ? n : b.sx + 1;  // 列の数の上限（n より多くは要らない）
        const ll H = b.sy + 1 > n ? n : b.sy + 1;
        ll cx, cy;
        if (distinct) {
            const ll lo = std::max<ll>(1, (n + H - 1) / H);
            cx = self().uniform(std::max(lo, std::min<ll>(2, W)), W);
            cy = std::min(H, (n + cx - 1) / cx + self().uniform(0, 2));
        } else {
            ll r = 1;
            while ((r + 1) * (r + 1) <= n) ++r;  // r = floor(sqrt(n))
            cx = self().uniform(1, std::min(W, r + 1));
            cy = self().uniform(1, std::min(H, r + 1));
        }
        const ll stx = cx > 1 ? self().i(1, b.sx / (cx - 1)) : 1;
        const ll sty = cy > 1 ? self().i(1, b.sy / (cy - 1)) : 1;
        const ll ox = self().i(b.x0, b.x0 + b.sx - (cx - 1) * stx);
        const ll oy = self().i(b.y0, b.y0 + b.sy - (cy - 1) * sty);
        std::vector<ll> ids;
        if (distinct) ids = self().distinct(n, 0, cx * cy - 1);
        else
            for (ll k = 0; k < n; ++k) ids.push_back(self().uniform(0, cx * cy - 1));
        for (ll id : ids) res.push_back({ox + id % cx * stx, oy + id / cx * sty});
        return true;
    }
};

}  // namespace stress
