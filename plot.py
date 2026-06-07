import pandas as pd
import matplotlib.pyplot as plt
import numpy as np
import os

plt.rcParams['figure.figsize'] = (10, 6)
plt.rcParams['font.size'] = 12

def safe_read(filename):
    """Читаем CSV, если файл существует."""
    if not os.path.exists(filename):
        print(f"  [!] Файл {filename} не найден, пропускаем")
        return None
    return pd.read_csv(filename)

def plot_build_and_query(csv_file, title, build_expected, query_expected,
                         has_update=False, x_col='n'):
    """Строим графики операций: build и query (и update если есть)."""
    df = safe_read(csv_file)
    if df is None:
        return

    n = df[x_col].values.astype(float)

    # График построения (операции) 
    fig, axes = plt.subplots(1, 2 if not has_update else 3, figsize=(16, 5))
    fig.suptitle(title, fontsize=14, fontweight='bold')

    ax = axes[0]
    ax.plot(n, df['build_ops'], 'bo-', label='Замер (операции)')
    # Эталонная кривая
    if build_expected == 'n':
        ref = n
        lbl = 'O(n)'
    elif build_expected == 'n2':
        ref = n**2
        lbl = 'O(n²)'
    elif build_expected == 'nlogn':
        ref = n * np.log2(np.maximum(n, 1))
        lbl = 'O(n·log n)'
    else:
        ref = n
        lbl = 'O(n)'
    scale = df['build_ops'].values[-1] / ref[-1] if ref[-1] != 0 else 1
    ax.plot(n, ref * scale, 'r--', label=lbl + ' (эталон)')
    ax.set_xlabel(x_col)
    ax.set_ylabel('Кол-во операций')
    ax.set_title('Построение')
    ax.legend()
    ax.grid(True, alpha=0.3)

    # График запросов (средние операции) 
    ax = axes[1]
    ax.plot(n, df['avg_query_ops'], 'go-', label='Замер (операции)')
    if query_expected == '1':
        ref = np.ones_like(n)
        lbl = 'O(1)'
    elif query_expected == 'logn':
        ref = np.log2(np.maximum(n, 1))
        lbl = 'O(log n)'
    elif query_expected == 'sqrtn':
        ref = np.sqrt(n)
        lbl = 'O(√n)'
    else:
        ref = n
        lbl = 'O(n)'
    scale = df['avg_query_ops'].values[-1] / ref[-1] if ref[-1] != 0 else 1
    ax.plot(n, ref * scale, 'r--', label=lbl + ' (эталон)')
    ax.set_xlabel(x_col)
    ax.set_ylabel('Ср. кол-во операций')
    ax.set_title('Запрос')
    ax.legend()
    ax.grid(True, alpha=0.3)

    # График обновления
    if has_update and 'avg_update_ops' in df.columns:
        ax = axes[2]
        ax.plot(n, df['avg_update_ops'], 'mo-', label='Замер (операции)')
        if 'sqrt' in csv_file:
            ref = np.sqrt(n); lbl = 'O(√n)'
        else:
            ref = np.log2(np.maximum(n, 1)); lbl = 'O(log n)'
        scale = df['avg_update_ops'].values[-1] / ref[-1] if ref[-1] != 0 else 1
        ax.plot(n, ref * scale, 'r--', label=lbl + ' (эталон)')
        ax.set_xlabel(x_col)
        ax.set_ylabel('Ср. кол-во операций')
        ax.set_title('Обновление')
        ax.legend()
        ax.grid(True, alpha=0.3)

    plt.tight_layout()
    out = csv_file.replace('.csv', '_ops.png')
    plt.savefig(out, dpi=150)
    plt.close()
    print(f"  [saved] {out}")


def plot_time(csv_file, title, x_col='n'):
    """Строим графики по реальному времени (для оценки на 10)."""
    df = safe_read(csv_file)
    if df is None:
        return

    n = df[x_col].values.astype(float)
    cols_time = [c for c in df.columns if 'time' in c]
    if not cols_time:
        return

    fig, ax = plt.subplots(figsize=(10, 5))
    fig.suptitle(title + ' — время (нс)', fontsize=14, fontweight='bold')

    for col in cols_time:
        label = col.replace('_ns', '').replace('_', ' ')
        ax.plot(n, df[col], 'o-', label=label)

    ax.set_xlabel(x_col)
    ax.set_ylabel('Время (нс)')
    ax.legend()
    ax.grid(True, alpha=0.3)
    plt.tight_layout()
    out = csv_file.replace('.csv', '_time.png')
    plt.savefig(out, dpi=150)
    plt.close()
    print(f"  [saved] {out}")


def plot_comparison():
    """Сравнительный график всех структур."""
    structures = {
        'PrefixSum1D':    ('prefix_sum_1d.csv',    'build_ops', 'avg_query_ops'),
        'Sqrt RSQ':       ('sqrt_rsq.csv',         'build_ops', 'avg_query_ops'),
        'Sqrt RMQ':       ('sqrt_rmq.csv',         'build_ops', 'avg_query_ops'),
        'SegTree RSQ':    ('segment_tree_rsq.csv',  'build_ops', 'avg_query_ops'),
        'Fenwick RSQ':    ('fenwick.csv',           'build_ops', 'avg_query_ops'),
        'SparseTable':    ('sparse_table.csv',      'build_ops', 'avg_query_ops'),
        'SqrtSparse RMQ': ('sqrt_sparse_rmq.csv',  'build_ops', 'avg_query_ops'),
    }

    fig, axes = plt.subplots(1, 2, figsize=(16, 6))
    fig.suptitle('Сравнение всех структур', fontsize=14, fontweight='bold')

    for name, (f, bcol, qcol) in structures.items():
        df = safe_read(f)
        if df is None:
            continue
        axes[0].plot(df['n'], df[bcol], 'o-', label=name, markersize=4)
        axes[1].plot(df['n'], df[qcol], 'o-', label=name, markersize=4)

    axes[0].set_title('Построение (операции)')
    axes[0].set_xlabel('n'); axes[0].set_ylabel('Операции')
    axes[0].legend(fontsize=9); axes[0].grid(True, alpha=0.3)

    axes[1].set_title('Запрос (ср. операции)')
    axes[1].set_xlabel('n'); axes[1].set_ylabel('Операции')
    axes[1].legend(fontsize=9); axes[1].grid(True, alpha=0.3)

    plt.tight_layout()
    plt.savefig('comparison.png', dpi=150)
    plt.close()
    print("  [saved] comparison.png")

    # Сравнение build: SparseTable vs SqrtSparse
    df_sp = safe_read('sparse_table.csv')
    df_ss = safe_read('sqrt_sparse_rmq.csv')
    if df_sp is not None and df_ss is not None:
        fig, ax = plt.subplots(figsize=(10, 5))
        ax.plot(df_sp['n'], df_sp['build_ops'], 'o-', label='SparseTable O(n·log n)')
        ax.plot(df_ss['n'], df_ss['build_ops'], 's-', label='SqrtSparse O(n)')
        ax.set_title('Сравнение построения: SparseTable vs SqrtSparse')
        ax.set_xlabel('n'); ax.set_ylabel('Операции')
        ax.legend(); ax.grid(True, alpha=0.3)
        plt.tight_layout()
        plt.savefig('sparse_vs_sqrtsparse_build.png', dpi=150)
        plt.close()
        print("  [saved] sparse_vs_sqrtsparse_build.png")


if __name__ == '__main__':
    print("=== Строим графики ===")

    # Графики операций для каждой структуры
    plot_build_and_query('prefix_sum_1d.csv',   'PrefixSum1D (RSQ)',      'n',  '1')
    plot_build_and_query('rmq_all_segments.csv', 'RMQ AllSegments',       'n2', '1')
    plot_build_and_query('sqrt_rsq.csv',         'SqrtDecomp RSQ',        'n',  'sqrtn', has_update=True)
    plot_build_and_query('sqrt_rmq.csv',         'SqrtDecomp RMQ',        'n',  'sqrtn', has_update=True)
    plot_build_and_query('segment_tree_rsq.csv', 'SegmentTree RSQ',       'n',  'logn',  has_update=True)
    plot_build_and_query('fenwick.csv',          'Fenwick Tree RSQ',      'nlogn', 'logn', has_update=True)
    plot_build_and_query('sparse_table.csv',     'Sparse Table RMQ',      'nlogn', '1')
    plot_build_and_query('sqrt_sparse_rmq.csv',  'SqrtSparse RMQ',        'n',  'sqrtn')

    # 2D отдельно (ось X — n_side)
    plot_build_and_query('prefix_sum_2d.csv', 'PrefixSum2D (RSQ)',
                         'n2', '1', x_col='total_elements')

    # Графики времени (на 10)
    for f in ['prefix_sum_1d.csv', 'rmq_all_segments.csv', 'sqrt_rsq.csv',
              'sqrt_rmq.csv', 'segment_tree_rsq.csv', 'fenwick.csv',
              'sparse_table.csv', 'sqrt_sparse_rmq.csv']:
        name = f.replace('.csv', '')
        plot_time(f, name)

    plot_time('prefix_sum_2d.csv', 'PrefixSum2D', x_col='total_elements')

    # Сводный график
    plot_comparison()

    print("=== Готово! ===")
