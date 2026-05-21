# Niflang 标准库与运行时

## 运行时库 (lib/nif_runtime.c)

自举所需的 C 运行时函数，编译自举程序时需要链接。

### 内存操作

| 函数 | 签名 | 说明 |
|------|------|------|
| `nif_alloc` | `(size: i64): *u8` | 分配内存 |
| `nif_free` | `(p: *u8): void` | 释放内存 |
| `nif_memcpy` | `(dst: *u8, src: *u8, n: i64): void` | 内存拷贝 |

### 字符串操作

| 函数 | 签名 | 说明 |
|------|------|------|
| `nif_str_len` | `(s: string): i64` | 字符串长度 |
| `nif_str_at` | `(s: string, i: i64): i64` | 取第 i 个字符 |
| `nif_str_cmp` | `(a: string, b: string): i64` | 字符串比较 |
| `nif_str_ncmp` | `(a: string, b: string, n: i64): i64` | 前 n 字符比较 |
| `nif_print_str` | `(s: string): void` | 打印字符串 |
| `nif_print_int` | `(n: i64): void` | 打印整数 |
| `nif_print_float` | `(x: f64): void` | 打印浮点 |
| `nif_putchar` | `(c: i64): void` | 打印字符 |
| `nif_print_substr` | `(s: string, start: i64, len: i64): void` | 打印子串 |

### 文件 I/O

| 函数 | 签名 | 说明 |
|------|------|------|
| `nif_read_file` | `(path: string): string` | 读取文件 |
| `nif_fs_read` | `(path: string): string` | 读取文件 |
| `nif_fs_write` | `(path: string, data: string): i64` | 写入文件 |
| `nif_fs_exists` | `(path: string): i64` | 文件是否存在 |

### 路径操作

| 函数 | 签名 | 说明 |
|------|------|------|
| `nif_path_is_dir` | `(p: string): i32` | 是否为目录 |
| `nif_path_exists` | `(p: string): i32` | 路径是否存在 |
| `nif_file_size` | `(p: string): i32` | 文件大小 |
| `nif_dir_list` | `(p: string): string` | 目录列表（换行分隔） |

### 环境变量

| 函数 | 签名 | 说明 |
|------|------|------|
| `nif_getenv` | `(k: string): string` | 获取环境变量 |
| `nif_getcwd` | `(): string` | 获取当前目录 |

### 时间

| 函数 | 签名 | 说明 |
|------|------|------|
| `nif_time_ms` | `(): i32` | 毫秒时间戳 |

### 随机数

| 函数 | 签名 | 说明 |
|------|------|------|
| `nif_rand` | `(): i32` | 随机整数 |
| `nif_srand` | `(seed: i32): void` | 设置随机种子 |

### 进程

| 函数 | 签名 | 说明 |
|------|------|------|
| `nif_process_exec` | `(cmd: string): string` | 执行命令并返回输出 |
| `nif_process_exit_code` | `(cmd: string): i32` | 执行命令返回退出码 |
| `nif_exit` | `(code: i32): void` | 退出进程 |
| `nif_sleep_ms` | `(ms: i64): void` | 睡眠毫秒 |

## 标准库模块

### std/prelude

自动导入的基础函数：

```nif
import std/prelude
```

| 函数 | 签名 | 说明 |
|------|------|------|
| `abs_i32` | `(x: i32): i32` | 绝对值 |
| `min_i32` | `(a: i32, b: i32): i32` | 最小值 |
| `max_i32` | `(a: i32, b: i32): i32` | 最大值 |
| `abs_f64` | `(x: f64): f64` | 绝对值 |
| `min_f64` | `(a: f64, b: f64): f64` | 最小值 |
| `max_f64` | `(a: f64, b: f64): f64` | 最大值 |

### std/math

数学函数：

```nif
import std/math
```

| 函数 | 签名 | 说明 |
|------|------|------|
| `gcd` | `(a: i32, b: i32): i32` | 最大公约数 |
| `lcm` | `(a: i32, b: i32): i32` | 最小公倍数 |
| `factorial` | `(n: i32): i32` | 阶乘 |
| `is_prime` | `(n: i32): i32` | 素数判断 (1=true, 0=false) |
| `pow_i32` | `(base: i32, exp: i32): i32` | 整数幂 |
| `hypot` | `(a: f64, b: f64): f64` | 直角三角形斜边 |

### std/trig

三角函数：

```nif
import std/trig
```

| 函数 | 签名 | 说明 |
|------|------|------|
| `sin` | `(x: f64): f64` | 正弦 |
| `cos` | `(x: f64): f64` | 余弦 |
| `tan` | `(x: f64): f64` | 正切 |
| `asin` | `(x: f64): f64` | 反正弦（牛顿法） |
| `PI` | `(): f64` | π |
| `deg2rad` | `(d: f64): f64` | 度转弧度 |
| `rad2deg` | `(r: f64): f64` | 弧度转度 |

### std/fs

文件系统：

```nif
import std/fs
```

| 函数 | 签名 | 说明 |
|------|------|------|
| `fs_read` | `(path: string): string` | 读取文件 |
| `fs_write` | `(path: string, data: string): i32` | 写入文件 |
| `fs_exists` | `(path: string): i32` | 文件是否存在 |

### std/path

路径操作：

```nif
import std/path
```

| 函数 | 签名 | 说明 |
|------|------|------|
| `is_dir` | `(p: string): i32` | 是否为目录 |
| `exists` | `(p: string): i32` | 路径是否存在 |
| `file_size` | `(p: string): i32` | 文件大小 |
| `list_dir` | `(p: string): string` | 目录列表 |

### std/env

环境变量：

```nif
import std/env
```

| 函数 | 签名 | 说明 |
|------|------|------|
| `getenv` | `(k: string): string` | 获取环境变量 |
| `cwd` | `(): string` | 当前工作目录 |

### std/string

字符串处理：

```nif
import std/string
```

| 函数 | 签名 | 说明 |
|------|------|------|
| `strlen` | `(s: string): i32` | 长度 |
| `strchar` | `(s: string, i: i32): i32` | 取字符 |
| `strcmp` | `(a: string, b: string): i32` | 比较 |
| `streq` | `(a: string, b: string): i32` | 相等判断 |
| `is_alpha` | `(c: i32): i32` | 是否为字母 |
| `is_digit` | `(c: i32): i32` | 是否为数字 |
| `is_space` | `(c: i32): i32` | 是否空白 |
| `print_str` | `(s: string): void` | 打印字符串 |

### std/json

JSON 构建器：

```nif
import std/json
```

| 函数 | 签名 | 说明 |
|------|------|------|
| `json_obj_start` | `(): void` | 开始对象 `{` |
| `json_obj_end` | `(): void` | 结束对象 `}` |
| `json_arr_start` | `(): void` | 开始数组 `[` |
| `json_arr_end` | `(): void` | 结束数组 `]` |
| `json_key` | `(k: string): void` | 写入键 |
| `json_obj_pair_str` | `(k: string, v: string): void` | 键值对（字符串） |
| `json_obj_pair_int` | `(k: string, v: i32): void` | 键值对（整数） |
| `json_obj_pair_bool` | `(k: string, v: i32): void` | 键值对（布尔） |
| `json_write_str` | `(s: string): void` | 写入字符串（转义） |
| `json_write_int` | `(n: i32): void` | 写入整数 |
| `json_write_float` | `(x: f64): void` | 写入浮点 |
| `json_write_bool` | `(b: i32): void` | 写入布尔 |
| `json_rpc_send` | `(json: string): void` | 发送 JSON-RPC |

### std/time

时间函数：

```nif
import std/time
```

| 函数 | 签名 | 说明 |
|------|------|------|
| `time_ms` | `(): i32` | 毫秒时间戳 |
| `time_sec` | `(): i32` | 秒时间戳 |

### std/random

随机数：

```nif
import std/random
```

| 函数 | 签名 | 说明 |
|------|------|------|
| `rand_int` | `(): i32` | 随机整数 |
| `rand_seed` | `(seed: i32): void` | 设置种子 |
| `rand_range` | `(lo: i32, hi: i32): i32` | 范围随机 |

### std/sort

排序：

```nif
import std/sort
```

| 函数 | 签名 | 说明 |
|------|------|------|
| `sort_bubble` | `(arr: *i32, n: i32): void` | 冒泡排序 |
| `sort_is_sorted` | `(arr: *i32, n: i32): i32` | 检查是否有序 |

### std/stats

统计：

```nif
import std/stats
```

| 函数 | 签名 | 说明 |
|------|------|------|
| `stats_mean` | `(arr: *f64, n: i32): f64` | 均值 |
| `stats_variance` | `(arr: *f64, n: i32): f64` | 方差 |
| `stats_stddev` | `(arr: *f64, n: i32): f64` | 标准差 |

### std/set

集合（有序数组实现）：

```nif
import std/set
```

| 函数 | 签名 | 说明 |
|------|------|------|
| `set_has` | `(set: *i32, n: i32, val: i32): i32` | 二分查找 |

### std/array

数组工具：

```nif
import std/array
```

| 函数 | 签名 | 说明 |
|------|------|------|
| `array_sum` | `(arr: *i32, n: i32): i32` | 求和 |
| `array_min` | `(arr: *i32, n: i32): i32` | 最小值 |
| `array_max` | `(arr: *i32, n: i32): i32` | 最大值 |
| `array_find` | `(arr: *i32, n: i32, target: i32): i32` | 查找 |
| `array_reverse` | `(arr: *i32, n: i32): void` | 反转 |

### std/test

测试框架：

```nif
import std/test
```

| 函数 | 签名 | 说明 |
|------|------|------|
| `assert_eq_i32` | `(actual: i32, expected: i32, msg: string): void` | 断言 i32 相等 |
| `assert_eq_f64` | `(actual: f64, expected: f64, msg: string): void` | 断言 f64 相等 |
| `assert_true` | `(cond: i32, msg: string): void` | 断言为真 |
| `test_suite` | `(name: string, body: i32): void` | 测试套件 |
| `test_summary` | `(): i32` | 打印摘要 |

### std/process

进程执行：

```nif
import std/process
```

| 函数 | 签名 | 说明 |
|------|------|------|
| `exec` | `(cmd: string): string` | 执行命令 |
| `exit_code` | `(cmd: string): i32` | 获取退出码 |

### std/os

系统操作：

```nif
import std/os
```

| 函数 | 签名 | 说明 |
|------|------|------|
| `exit` | `(code: i32): void` | 退出进程 |

### std/thread

线程（WIP）：

```nif
import std/thread
```

| 函数 | 签名 | 说明 |
|------|------|------|
| `spawn` | `(work: i32): i32` | 创建线程 |
| `join` | `(id: i32): void` | 等待线程 |
| `sleep` | `(ms: i32): void` | 睡眠 |

## C API (bindings/niflang.h)

将 Niflang 编译器嵌入 C/C++ 项目：

```c
#define NIFLANG_IMPL
#include "niflang.h"

NifCompiler *c = nif_new();
NifResult r = nif_compile(c, source, "test.nif");
if (r.success) {
    printf("%s\n", r.output);
}
nif_result_free(&r);
nif_destroy(c);
```

## nifexec Runtime

Niflang 正在开发独立的 nifexec 运行时，目标：

- 零依赖执行 Niflang 编译产物
- 内置内存管理器
- 标准库预链接
- 更小的二进制体积

当前状态：原型阶段，ELF 后端已实现最小可执行文件生成。
