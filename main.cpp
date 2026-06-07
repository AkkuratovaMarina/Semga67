#include <iostream>
#include <vector>
#include <functional>
#include <cmath>
#include <algorithm>
#include <random>
#include <fstream>
#include <chrono>
#include <climits>
#include <string>
#include <numeric>
#include <cassert>

using namespace std;

// =Глобальный счётчик операций 
long long op_count = 0;

void reset_ops() { op_count = 0; }
long long get_ops() { return op_count; }

// 1. Префиксная сумма 1D (RSQ) 
class PrefixSum1D {
    vector<long long> pref;
public:
    // Построение — O(n)
    void build(const vector<int>& a) {
        int n = a.size();
        pref.resize(n + 1, 0);
        for (int i = 0; i < n; i++) {
            pref[i + 1] = pref[i] + a[i];
            op_count++;
        }
    }

    // Запрос суммы на [l, r] — O(1)
    long long query(int l, int r) {
        op_count++; // одно вычитание
        return pref[r + 1] - pref[l];
    }
};

// 2. Префиксная сумма 2D (RSQ) 
class PrefixSum2D {
    vector<vector<long long>> pref;
public:
    // Построение — O(n*m)
    void build(const vector<vector<int>>& a) {
        int n = a.size(), m = a[0].size();
        pref.assign(n + 1, vector<long long>(m + 1, 0));
        for (int i = 0; i < n; i++)
            for (int j = 0; j < m; j++) {
                pref[i+1][j+1] = a[i][j]
                    + pref[i][j+1] + pref[i+1][j] - pref[i][j];
                op_count++;
            }
    }

    // Запрос суммы в прямоугольнике (r1,c1)–(r2,c2) — O(1)
    long long query(int r1, int c1, int r2, int c2) {
        op_count++;
        return pref[r2+1][c2+1] - pref[r1][c2+1]
             - pref[r2+1][c1]   + pref[r1][c1];
    }
};

// 3. RMQ предпросчёт всех отрезков (brute)
class RMQ_AllSegments {
    vector<vector<int>> dp; // dp[l][r] = min на [l,r]
public:
    // Построение — O(n^2)
    void build(const vector<int>& a) {
        int n = a.size();
        dp.assign(n, vector<int>(n, INT_MAX));
        for (int i = 0; i < n; i++) {
            dp[i][i] = a[i];
            op_count++;
            for (int j = i + 1; j < n; j++) {
                dp[i][j] = min(dp[i][j-1], a[j]);
                op_count++; // сравнение
            }
        }
    }

    // Запрос — O(1)
    int query(int l, int r) {
        op_count++;
        return dp[l][r];
    }
};

// 4. Корневая декомпозиция (шаблон + лямбда, RSQ / RMQ) 
template<typename T>
class SqrtDecomposition {
    vector<T> data;
    vector<T> blocks;
    int block_sz, n;
    function<T(T, T)> op;
    T neutral;
public:
    SqrtDecomposition() : n(0), block_sz(1) {}

    // Построение — O(n)
    void build(const vector<T>& a, function<T(T,T)> operation, T neutral_elem) {
        op = operation;
        neutral = neutral_elem;
        n = a.size();
        data = a;
        block_sz = max(1, (int)sqrt(n));
        int cnt = (n + block_sz - 1) / block_sz;
        blocks.assign(cnt, neutral);
        for (int i = 0; i < n; i++) {
            blocks[i / block_sz] = op(blocks[i / block_sz], data[i]);
            op_count++;
        }
    }

    // Запрос на [l, r] — O(sqrt(n))
    T query(int l, int r) {
        T res = neutral;
        int bl = l / block_sz, br = r / block_sz;
        if (bl == br) {
            for (int i = l; i <= r; i++) { res = op(res, data[i]); op_count++; }
        } else {
            for (int i = l; i < (bl+1)*block_sz; i++) { res = op(res, data[i]); op_count++; }
            for (int i = bl+1; i < br; i++)           { res = op(res, blocks[i]); op_count++; }
            for (int i = br*block_sz; i <= r; i++)     { res = op(res, data[i]); op_count++; }
        }
        return res;
    }

    // Обновление в точке — O(sqrt(n))
    void update(int pos, T val) {
        data[pos] = val;
        int b = pos / block_sz;
        blocks[b] = neutral;
        int start = b * block_sz;
        int end = min(start + block_sz, n);
        for (int i = start; i < end; i++) {
            blocks[b] = op(blocks[b], data[i]);
            op_count++;
        }
    }
};

// 5. Дерево отрезков (RSQ / RMQ) 
template<typename T>
class SegmentTree {
    vector<T> tree;
    int n;
    function<T(T, T)> op;
    T neutral;

    void _build(const vector<T>& a, int v, int tl, int tr) {
        if (tl == tr) { tree[v] = a[tl]; op_count++; return; }
        int tm = (tl + tr) / 2;
        _build(a, 2*v, tl, tm);
        _build(a, 2*v+1, tm+1, tr);
        tree[v] = op(tree[2*v], tree[2*v+1]);
        op_count++;
    }

    T _query(int v, int tl, int tr, int l, int r) {
        if (l > r) return neutral;
        if (l == tl && r == tr) { op_count++; return tree[v]; }
        int tm = (tl + tr) / 2;
        op_count++;
        return op(
            _query(2*v,   tl,   tm, l, min(r, tm)),
            _query(2*v+1, tm+1, tr, max(l, tm+1), r)
        );
    }

    void _update(int v, int tl, int tr, int pos, T val) {
        if (tl == tr) { tree[v] = val; op_count++; return; }
        int tm = (tl + tr) / 2;
        op_count++;
        if (pos <= tm) _update(2*v, tl, tm, pos, val);
        else           _update(2*v+1, tm+1, tr, pos, val);
        tree[v] = op(tree[2*v], tree[2*v+1]);
    }

public:
    SegmentTree() : n(0) {}

    // Построение — O(n)
    void build(const vector<T>& a, function<T(T,T)> operation, T neutral_elem) {
        op = operation; neutral = neutral_elem;
        n = a.size();
        tree.assign(4 * n, neutral);
        _build(a, 1, 0, n - 1);
    }

    // Запрос — O(log n)
    T query(int l, int r)    { return _query(1, 0, n-1, l, r); }
    // Обновление — O(log n)
    void update(int pos, T v){ _update(1, 0, n-1, pos, v); }
};

// 6. Дерево Фенвика (RSQ) 
class FenwickTree {
    vector<long long> tree;
    int n;
public:
    // Построение — O(n log n)
    void build(const vector<int>& a) {
        n = a.size();
        tree.assign(n + 1, 0);
        for (int i = 0; i < n; i++)
            add(i, a[i]);
    }

    // Прибавить delta к позиции i — O(log n)
    void add(int i, int delta) {
        for (int x = i + 1; x <= n; x += x & (-x)) {
            tree[x] += delta;
            op_count++;
        }
    }

    // Префиксная сумма [0..i] — O(log n)
    long long prefix(int i) {
        long long s = 0;
        for (int x = i + 1; x > 0; x -= x & (-x)) {
            s += tree[x];
            op_count++;
        }
        return s;
    }

    // Сумма на [l, r] — O(log n)
    long long query(int l, int r) {
        return prefix(r) - (l > 0 ? prefix(l - 1) : 0);
    }

    // Обновление (замена a[i] на val): вызывающий передаёт delta = val - old
    void update(int i, int delta) { add(i, delta); }
};

// 7. Разреженная таблица (Sparse Table, RMQ) 
class SparseTable {
    vector<vector<int>> table;
    vector<int> lg;
    int n;
public:
    // Построение — O(n log n)
    void build(const vector<int>& a) {
        n = a.size();
        int K = 1;
        while ((1 << K) <= n) K++;

        table.assign(K, vector<int>(n));
        lg.resize(n + 1, 0);
        for (int i = 2; i <= n; i++) lg[i] = lg[i/2] + 1;

        for (int i = 0; i < n; i++) { table[0][i] = a[i]; op_count++; }

        for (int k = 1; k < K; k++)
            for (int i = 0; i + (1 << k) - 1 < n; i++) {
                table[k][i] = min(table[k-1][i],
                                  table[k-1][i + (1 << (k-1))]);
                op_count++;
            }
    }

    // Запрос — O(1)
    int query(int l, int r) {
        int k = lg[r - l + 1];
        op_count++;
        return min(table[k][l], table[k][r - (1 << k) + 1]);
    }
};

// 8. Комбинация: корневая + sparse table 
// Build O(n), Query O(sqrt(n))
// Блоки по sqrt(n), для массива блочных минимумов — sparse table
class SqrtSparseRMQ {
    vector<int> data;
    vector<int> bmin;      // минимумы блоков
    int bsz, n, nb;

    // Мини sparse table по блокам
    vector<vector<int>> sp;
    vector<int> lg;

    void build_sparse() {
        int K = 1;
        while ((1 << K) <= nb) K++;
        sp.assign(K, vector<int>(nb));
        lg.resize(nb + 1, 0);
        for (int i = 2; i <= nb; i++) lg[i] = lg[i/2] + 1;

        for (int i = 0; i < nb; i++) { sp[0][i] = bmin[i]; op_count++; }
        for (int k = 1; k < K; k++)
            for (int i = 0; i + (1 << k) - 1 < nb; i++) {
                sp[k][i] = min(sp[k-1][i], sp[k-1][i + (1 << (k-1))]);
                op_count++;
            }
    }

    int query_sparse(int l, int r) {
        if (l > r) return INT_MAX;
        int k = lg[r - l + 1];
        op_count++;
        return min(sp[k][l], sp[k][r - (1 << k) + 1]);
    }

public:
    // Построение — O(n + sqrt(n)*log(sqrt(n))) ≈ O(n) (было бы славно)
    void build(const vector<int>& a) {
        n = a.size();
        data = a;
        bsz = max(1, (int)sqrt(n));
        nb = (n + bsz - 1) / bsz;
        bmin.assign(nb, INT_MAX);

        for (int i = 0; i < n; i++) {
            bmin[i / bsz] = min(bmin[i / bsz], a[i]);
            op_count++;
        }
        build_sparse();
    }

    // Запрос — O(sqrt(n))  (хвосты линейны по блоку, середина O(1))
    int query(int l, int r) {
        int bl = l / bsz, br = r / bsz;
        int res = INT_MAX;

        if (bl == br) {
            for (int i = l; i <= r; i++) { res = min(res, data[i]); op_count++; }
            return res;
        }

        // левый хвост
        for (int i = l; i < (bl+1)*bsz; i++) { res = min(res, data[i]); op_count++; }
        // целые блоки — O(1) через sparse table
        if (bl + 1 <= br - 1) {
            res = min(res, query_sparse(bl + 1, br - 1));
            op_count++;
        }
        // правый хвост
        for (int i = br*bsz; i <= r; i++) { res = min(res, data[i]); op_count++; }

        return res;
    }
};

// ТЕСТЫЫЫЫЫЫ
void run_tests() {
    cout << "=== Запуск тестов ===" << endl;
    mt19937 rng(42);

    // 1. PrefixSum1D 
    {
        vector<int> a = {1, 3, 5, 7, 9};
        PrefixSum1D ps; reset_ops(); ps.build(a);
        assert(ps.query(0, 4) == 25);
        assert(ps.query(1, 3) == 15);
        assert(ps.query(2, 2) == 5);
        cout << "[OK] PrefixSum1D" << endl;
    }

    // 2. PrefixSum2D
    {
        vector<vector<int>> a = {{1,2,3},{4,5,6},{7,8,9}};
        PrefixSum2D ps; reset_ops(); ps.build(a);
        assert(ps.query(0,0,2,2) == 45);
        assert(ps.query(1,1,2,2) == 28);
        assert(ps.query(0,0,0,0) == 1);
        cout << "[OK] PrefixSum2D" << endl;
    }

    // 3. RMQ_AllSegments
    {
        vector<int> a = {5, 1, 4, 2, 3};
        RMQ_AllSegments rmq; reset_ops(); rmq.build(a);
        assert(rmq.query(0, 4) == 1);
        assert(rmq.query(2, 4) == 2);
        assert(rmq.query(0, 0) == 5);
        cout << "[OK] RMQ_AllSegments" << endl;
    }

    // 4. SqrtDecomposition RSQ 
    {
        vector<long long> a = {1, 3, 5, 7, 9};
        SqrtDecomposition<long long> sd;
        reset_ops();
        sd.build(a, [](long long x, long long y){ return x + y; }, 0LL);
        assert(sd.query(0, 4) == 25);
        assert(sd.query(1, 3) == 15);
        sd.update(2, 10); // 5 -> 10
        assert(sd.query(0, 4) == 30);
        cout << "[OK] SqrtDecomposition RSQ" << endl;
    }

    // 4b. SqrtDecomposition RMQ
    {
        vector<int> a = {5, 1, 4, 2, 3};
        SqrtDecomposition<int> sd;
        reset_ops();
        sd.build(a, [](int x, int y){ return min(x,y); }, INT_MAX);
        assert(sd.query(0, 4) == 1);
        assert(sd.query(2, 4) == 2);
        sd.update(1, 10); // 1 -> 10
        assert(sd.query(0, 4) == 2);
        cout << "[OK] SqrtDecomposition RMQ" << endl;
    }

    // 5. SegmentTree RSQ
    {
        vector<long long> a = {1, 3, 5, 7, 9};
        SegmentTree<long long> st;
        reset_ops();
        st.build(a, [](long long x, long long y){ return x + y; }, 0LL);
        assert(st.query(0, 4) == 25);
        st.update(2, 10);
        assert(st.query(0, 4) == 30);
        cout << "[OK] SegmentTree RSQ" << endl;
    }

    // 6. FenwickTree RSQ 
    {
        vector<int> a = {1, 3, 5, 7, 9};
        FenwickTree ft; reset_ops(); ft.build(a);
        assert(ft.query(0, 4) == 25);
        assert(ft.query(1, 3) == 15);
        ft.update(2, 5); // +5 к позиции 2
        assert(ft.query(0, 4) == 30);
        cout << "[OK] FenwickTree" << endl;
    }

    // 7. SparseTable RMQ
    {
        vector<int> a = {5, 1, 4, 2, 3};
        SparseTable sp; reset_ops(); sp.build(a);
        assert(sp.query(0, 4) == 1);
        assert(sp.query(2, 4) == 2);
        assert(sp.query(3, 3) == 2);
        cout << "[OK] SparseTable" << endl;
    }

    // 8. SqrtSparseRMQ 
    {
        vector<int> a = {5, 1, 4, 2, 3, 8, 0, 6};
        SqrtSparseRMQ ss; reset_ops(); ss.build(a);
        assert(ss.query(0, 7) == 0);
        assert(ss.query(0, 4) == 1);
        assert(ss.query(5, 7) == 0);
        assert(ss.query(3, 5) == 2);
        cout << "[OK] SqrtSparseRMQ" << endl;
    }

    // Стресс-тест (так сказали в Дзене): все RSQ дают одинаковый ответ
    {
        int N = 500;
        vector<int> a(N);
        for (auto& x : a) x = rng() % 1000;

        PrefixSum1D ps1;
        SqrtDecomposition<long long> sd;
        SegmentTree<long long> st;
        FenwickTree ft;

        vector<long long> a_ll(a.begin(), a.end());

        reset_ops(); ps1.build(a);
        reset_ops(); sd.build(a_ll, [](long long x, long long y){return x+y;}, 0LL);
        reset_ops(); st.build(a_ll, [](long long x, long long y){return x+y;}, 0LL);
        reset_ops(); ft.build(a);

        for (int t = 0; t < 1000; t++) {
            int l = rng() % N, r = rng() % N;
            if (l > r) swap(l, r);
            reset_ops();
            long long ans1 = ps1.query(l, r);
            long long ans2 = sd.query(l, r);
            long long ans3 = st.query(l, r);
            long long ans4 = ft.query(l, r);
            assert(ans1 == ans2 && ans2 == ans3 && ans3 == ans4);
        }
        cout << "[OK] Стресс-тест RSQ (все 4 структуры совпадают)" << endl;
    }

    // Стресс-тест (у кого ещё тут стресс с сёмгой67): все RMQ дают одинаковый ответ 
    {
        int N = 500;
        vector<int> a(N);
        for (auto& x : a) x = rng() % 1000;

        RMQ_AllSegments rmq;
        SqrtDecomposition<int> sd;
        SegmentTree<int> stree;
        SparseTable sp;
        SqrtSparseRMQ ss;

        reset_ops(); rmq.build(a);
        reset_ops(); sd.build(a, [](int x, int y){return min(x,y);}, INT_MAX);
        reset_ops(); stree.build(a, [](int x, int y){return min(x,y);}, INT_MAX);
        reset_ops(); sp.build(a);
        reset_ops(); ss.build(a);

        for (int t = 0; t < 1000; t++) {
            int l = rng() % N, r = rng() % N;
            if (l > r) swap(l, r);
            reset_ops();
            int a1 = rmq.query(l, r);
            int a2 = sd.query(l, r);
            int a3 = stree.query(l, r);
            int a4 = sp.query(l, r);
            int a5 = ss.query(l, r);
            assert(a1==a2 && a2==a3 && a3==a4 && a4==a5);
        }
        cout << "[OK] Стресс-тест RMQ (все 5 структур совпадают)" << endl;
    }

    cout << "=== Все тесты пройдены! ===" << endl << endl;
}

// БЕНЧМАРКИ (тоже умное слово)

// Генератор случайных массивов
vector<int> random_array(int n, mt19937& rng) {
    vector<int> a(n);
    for (auto& x : a) x = rng() % 1000000;
    return a;
}

// Шаблон записи в CSV
struct CSVWriter {
    ofstream f;
    CSVWriter(const string& filename, const string& header) {
        f.open(filename);
        f << header << "\n";
    }
    void write_line(const string& line) { f << line << "\n"; }
    ~CSVWriter() { f.close(); }
};

void run_benchmarks() {
    cout << "=== Запуск бенчмарков ===" << endl;
    mt19937 rng(123);
    const int NUM_QUERIES = 1000;
    const int NUM_UPDATES = 500;

    // Набор размеров для разных структур
    vector<int> sizes_small = {100, 200, 500, 1000, 1500, 2000, 3000, 4000, 5000};
    vector<int> sizes_big   = {1000, 2000, 5000, 10000, 20000, 50000, 100000, 200000};
    vector<int> sizes_2d    = {10, 20, 50, 100, 150, 200, 300, 400, 500};

    // 1. PrefixSum1D
    {
        CSVWriter csv("prefix_sum_1d.csv",
                      "n,build_ops,avg_query_ops,build_time_ns,avg_query_time_ns");
        for (int n : sizes_big) {
            auto a = random_array(n, rng);
            PrefixSum1D ps;

            reset_ops();
            auto t1 = chrono::high_resolution_clock::now();
            ps.build(a);
            auto t2 = chrono::high_resolution_clock::now();
            long long bops = get_ops();
            long long btime = chrono::duration_cast<chrono::nanoseconds>(t2 - t1).count();

            long long qops_total = 0;
            auto t3 = chrono::high_resolution_clock::now();
            for (int q = 0; q < NUM_QUERIES; q++) {
                int l = rng() % n, r = rng() % n;
                if (l > r) swap(l, r);
                reset_ops();
                ps.query(l, r);
                qops_total += get_ops();
            }
            auto t4 = chrono::high_resolution_clock::now();
            long long qtime = chrono::duration_cast<chrono::nanoseconds>(t4 - t3).count();

            csv.write_line(to_string(n) + "," + to_string(bops) + ","
                + to_string((double)qops_total / NUM_QUERIES) + ","
                + to_string(btime) + "," + to_string(qtime / NUM_QUERIES));
        }
        cout << "  [done] prefix_sum_1d.csv" << endl;
    }

    // 2. PrefixSum2D 
    {
        CSVWriter csv("prefix_sum_2d.csv",
                      "n_side,total_elements,build_ops,avg_query_ops,build_time_ns,avg_query_time_ns");
        for (int s : sizes_2d) {
            vector<vector<int>> a(s, vector<int>(s));
            for (auto& row : a) for (auto& x : row) x = rng() % 1000;

            PrefixSum2D ps;
            reset_ops();
            auto t1 = chrono::high_resolution_clock::now();
            ps.build(a);
            auto t2 = chrono::high_resolution_clock::now();
            long long bops = get_ops();
            long long btime = chrono::duration_cast<chrono::nanoseconds>(t2 - t1).count();

            long long qops_total = 0;
            auto t3 = chrono::high_resolution_clock::now();
            for (int q = 0; q < NUM_QUERIES; q++) {
                int r1 = rng()%s, c1 = rng()%s, r2 = rng()%s, c2 = rng()%s;
                if (r1>r2) swap(r1,r2);
                if (c1>c2) swap(c1,c2);
                reset_ops();
                ps.query(r1, c1, r2, c2);
                qops_total += get_ops();
            }
            auto t4 = chrono::high_resolution_clock::now();
            long long qtime = chrono::duration_cast<chrono::nanoseconds>(t4 - t3).count();

            csv.write_line(to_string(s) + "," + to_string(s*s) + ","
                + to_string(bops) + "," + to_string((double)qops_total/NUM_QUERIES) + ","
                + to_string(btime) + "," + to_string(qtime/NUM_QUERIES));
        }
        cout << "  [done] prefix_sum_2d.csv" << endl;
    }

    // 3. RMQ_AllSegments (малые n из-за O(n^2))
    {
        CSVWriter csv("rmq_all_segments.csv",
                      "n,build_ops,avg_query_ops,build_time_ns,avg_query_time_ns");
        for (int n : sizes_small) {
            auto a = random_array(n, rng);
            RMQ_AllSegments rmq;

            reset_ops();
            auto t1 = chrono::high_resolution_clock::now();
            rmq.build(a);
            auto t2 = chrono::high_resolution_clock::now();
            long long bops = get_ops();
            long long btime = chrono::duration_cast<chrono::nanoseconds>(t2 - t1).count();

            long long qops_total = 0;
            auto t3 = chrono::high_resolution_clock::now();
            for (int q = 0; q < NUM_QUERIES; q++) {
                int l = rng()%n, r = rng()%n;
                if (l>r) swap(l,r);
                reset_ops();
                rmq.query(l, r);
                qops_total += get_ops();
            }
            auto t4 = chrono::high_resolution_clock::now();
            long long qtime = chrono::duration_cast<chrono::nanoseconds>(t4-t3).count();

            csv.write_line(to_string(n) + "," + to_string(bops) + ","
                + to_string((double)qops_total/NUM_QUERIES) + ","
                + to_string(btime) + "," + to_string(qtime/NUM_QUERIES));
        }
        cout << "  [done] rmq_all_segments.csv" << endl;
    }

    // 4. SqrtDecomposition RSQ
    {
        CSVWriter csv("sqrt_rsq.csv",
            "n,build_ops,avg_query_ops,avg_update_ops,build_time_ns,avg_query_time_ns,avg_update_time_ns");
        for (int n : sizes_big) {
            auto ai = random_array(n, rng);
            vector<long long> a(ai.begin(), ai.end());
            SqrtDecomposition<long long> sd;

            reset_ops();
            auto t1 = chrono::high_resolution_clock::now();
            sd.build(a, [](long long x, long long y){return x+y;}, 0LL);
            auto t2 = chrono::high_resolution_clock::now();
            long long bops = get_ops();
            long long btime = chrono::duration_cast<chrono::nanoseconds>(t2-t1).count();

            long long qops_total = 0;
            auto t3 = chrono::high_resolution_clock::now();
            for (int q = 0; q < NUM_QUERIES; q++) {
                int l = rng()%n, r = rng()%n; if (l>r) swap(l,r);
                reset_ops(); sd.query(l,r); qops_total += get_ops();
            }
            auto t4 = chrono::high_resolution_clock::now();
            long long qtime = chrono::duration_cast<chrono::nanoseconds>(t4-t3).count();

            long long uops_total = 0;
            auto t5 = chrono::high_resolution_clock::now();
            for (int q = 0; q < NUM_UPDATES; q++) {
                int pos = rng()%n;
                reset_ops(); sd.update(pos, (long long)(rng()%1000000)); uops_total += get_ops();
            }
            auto t6 = chrono::high_resolution_clock::now();
            long long utime = chrono::duration_cast<chrono::nanoseconds>(t6-t5).count();

            csv.write_line(to_string(n)+","+to_string(bops)+","
                +to_string((double)qops_total/NUM_QUERIES)+","
                +to_string((double)uops_total/NUM_UPDATES)+","
                +to_string(btime)+","+to_string(qtime/NUM_QUERIES)+","
                +to_string(utime/NUM_UPDATES));
        }
        cout << "  [done] sqrt_rsq.csv" << endl;
    }

    // 4b. SqrtDecomposition RMQ
    {
        CSVWriter csv("sqrt_rmq.csv",
            "n,build_ops,avg_query_ops,avg_update_ops,build_time_ns,avg_query_time_ns,avg_update_time_ns");
        for (int n : sizes_big) {
            auto a = random_array(n, rng);
            SqrtDecomposition<int> sd;

            reset_ops();
            auto t1 = chrono::high_resolution_clock::now();
            sd.build(a, [](int x, int y){return min(x,y);}, INT_MAX);
            auto t2 = chrono::high_resolution_clock::now();
            long long bops = get_ops(); long long btime = chrono::duration_cast<chrono::nanoseconds>(t2-t1).count();

            long long qops_total = 0;
            auto t3 = chrono::high_resolution_clock::now();
            for (int q = 0; q < NUM_QUERIES; q++) {
                int l = rng()%n, r = rng()%n; if (l>r) swap(l,r);
                reset_ops(); sd.query(l,r); qops_total += get_ops();
            }
            auto t4 = chrono::high_resolution_clock::now();
            long long qtime = chrono::duration_cast<chrono::nanoseconds>(t4-t3).count();

            long long uops_total = 0;
            auto t5 = chrono::high_resolution_clock::now();
            for (int q = 0; q < NUM_UPDATES; q++) {
                int pos = rng()%n;
                reset_ops(); sd.update(pos, (int)(rng()%1000000)); uops_total += get_ops();
            }
            auto t6 = chrono::high_resolution_clock::now();
            long long utime = chrono::duration_cast<chrono::nanoseconds>(t6-t5).count();

            csv.write_line(to_string(n)+","+to_string(bops)+","
                +to_string((double)qops_total/NUM_QUERIES)+","
                +to_string((double)uops_total/NUM_UPDATES)+","
                +to_string(btime)+","+to_string(qtime/NUM_QUERIES)+","
                +to_string(utime/NUM_UPDATES));
        }
        cout << "  [done] sqrt_rmq.csv" << endl;
    }

    // 5. SegmentTree RSQ 
    {
        CSVWriter csv("segment_tree_rsq.csv",
            "n,build_ops,avg_query_ops,avg_update_ops,build_time_ns,avg_query_time_ns,avg_update_time_ns");
        for (int n : sizes_big) {
            auto ai = random_array(n, rng);
            vector<long long> a(ai.begin(), ai.end());
            SegmentTree<long long> st;

            reset_ops();
            auto t1 = chrono::high_resolution_clock::now();
            st.build(a, [](long long x, long long y){return x+y;}, 0LL);
            auto t2 = chrono::high_resolution_clock::now();
            long long bops = get_ops(); long long btime = chrono::duration_cast<chrono::nanoseconds>(t2-t1).count();

            long long qops_total = 0;
            auto t3 = chrono::high_resolution_clock::now();
            for (int q = 0; q < NUM_QUERIES; q++) {
                int l = rng()%n, r = rng()%n; if (l>r) swap(l,r);
                reset_ops(); st.query(l,r); qops_total += get_ops();
            }
            auto t4 = chrono::high_resolution_clock::now();
            long long qtime = chrono::duration_cast<chrono::nanoseconds>(t4-t3).count();

            long long uops_total = 0;
            auto t5 = chrono::high_resolution_clock::now();
            for (int q = 0; q < NUM_UPDATES; q++) {
                int pos = rng()%n;
                reset_ops(); st.update(pos, (long long)(rng()%1000000)); uops_total += get_ops();
            }
            auto t6 = chrono::high_resolution_clock::now();
            long long utime = chrono::duration_cast<chrono::nanoseconds>(t6-t5).count();

            csv.write_line(to_string(n)+","+to_string(bops)+","
                +to_string((double)qops_total/NUM_QUERIES)+","
                +to_string((double)uops_total/NUM_UPDATES)+","
                +to_string(btime)+","+to_string(qtime/NUM_QUERIES)+","
                +to_string(utime/NUM_UPDATES));
        }
        cout << "  [done] segment_tree_rsq.csv" << endl;
    }

    // 6. FenwickTree RSQ 
    {
        CSVWriter csv("fenwick.csv",
            "n,build_ops,avg_query_ops,avg_update_ops,build_time_ns,avg_query_time_ns,avg_update_time_ns");
        for (int n : sizes_big) {
            auto a = random_array(n, rng);
            FenwickTree ft;

            reset_ops();
            auto t1 = chrono::high_resolution_clock::now();
            ft.build(a);
            auto t2 = chrono::high_resolution_clock::now();
            long long bops = get_ops(); long long btime = chrono::duration_cast<chrono::nanoseconds>(t2-t1).count();

            long long qops_total = 0;
            auto t3 = chrono::high_resolution_clock::now();
            for (int q = 0; q < NUM_QUERIES; q++) {
                int l = rng()%n, r = rng()%n; if (l>r) swap(l,r);
                reset_ops(); ft.query(l,r); qops_total += get_ops();
            }
            auto t4 = chrono::high_resolution_clock::now();
            long long qtime = chrono::duration_cast<chrono::nanoseconds>(t4-t3).count();

            long long uops_total = 0;
            auto t5 = chrono::high_resolution_clock::now();
            for (int q = 0; q < NUM_UPDATES; q++) {
                int pos = rng()%n;
                reset_ops(); ft.update(pos, rng()%100); uops_total += get_ops();
            }
            auto t6 = chrono::high_resolution_clock::now();
            long long utime = chrono::duration_cast<chrono::nanoseconds>(t6-t5).count();

            csv.write_line(to_string(n)+","+to_string(bops)+","
                +to_string((double)qops_total/NUM_QUERIES)+","
                +to_string((double)uops_total/NUM_UPDATES)+","
                +to_string(btime)+","+to_string(qtime/NUM_QUERIES)+","
                +to_string(utime/NUM_UPDATES));
        }
        cout << "  [done] fenwick.csv" << endl;
    }

    // 7. SparseTable RMQ 
    {
        CSVWriter csv("sparse_table.csv",
                      "n,build_ops,avg_query_ops,build_time_ns,avg_query_time_ns");
        for (int n : sizes_big) {
            auto a = random_array(n, rng);
            SparseTable sp;

            reset_ops();
            auto t1 = chrono::high_resolution_clock::now();
            sp.build(a);
            auto t2 = chrono::high_resolution_clock::now();
            long long bops = get_ops(); long long btime = chrono::duration_cast<chrono::nanoseconds>(t2-t1).count();

            long long qops_total = 0;
            auto t3 = chrono::high_resolution_clock::now();
            for (int q = 0; q < NUM_QUERIES; q++) {
                int l = rng()%n, r = rng()%n; if (l>r) swap(l,r);
                reset_ops(); sp.query(l,r); qops_total += get_ops();
            }
            auto t4 = chrono::high_resolution_clock::now();
            long long qtime = chrono::duration_cast<chrono::nanoseconds>(t4-t3).count();

            csv.write_line(to_string(n)+","+to_string(bops)+","
                +to_string((double)qops_total/NUM_QUERIES)+","
                +to_string(btime)+","+to_string(qtime/NUM_QUERIES));
        }
        cout << "  [done] sparse_table.csv" << endl;
    }

    // 8. SqrtSparseRMQ 
    {
        CSVWriter csv("sqrt_sparse_rmq.csv",
                      "n,build_ops,avg_query_ops,build_time_ns,avg_query_time_ns");
        for (int n : sizes_big) {
            auto a = random_array(n, rng);
            SqrtSparseRMQ ss;

            reset_ops();
            auto t1 = chrono::high_resolution_clock::now();
            ss.build(a);
            auto t2 = chrono::high_resolution_clock::now();
            long long bops = get_ops(); long long btime = chrono::duration_cast<chrono::nanoseconds>(t2-t1).count();

            long long qops_total = 0;
            auto t3 = chrono::high_resolution_clock::now();
            for (int q = 0; q < NUM_QUERIES; q++) {
                int l = rng()%n, r = rng()%n; if (l>r) swap(l,r);
                reset_ops(); ss.query(l,r); qops_total += get_ops();
            }
            auto t4 = chrono::high_resolution_clock::now();
            long long qtime = chrono::duration_cast<chrono::nanoseconds>(t4-t3).count();

            csv.write_line(to_string(n)+","+to_string(bops)+","
                +to_string((double)qops_total/NUM_QUERIES)+","
                +to_string(btime)+","+to_string(qtime/NUM_QUERIES));
        }
        cout << "  [done] sqrt_sparse_rmq.csv" << endl;
    }

    cout << "=== Бенчмарки завершены! CSV-файлы созданы. ===" << endl;
}

// Самое важное
int main() {
    run_tests();
    run_benchmarks();
    return 0;
}

