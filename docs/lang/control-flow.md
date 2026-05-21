# Niflang 控制流

## if / else

### 基本语法

```nif
if x > 0 {
    printf("positive\n")
} else {
    printf("not positive\n")
}
```

### if/else 链

```nif
if x < 10 {
    r = 1
} else if x < 20 {
    r = 2
} else {
    r = 3
}
```

### if 作为表达式

`if` 可以出现在表达式位置，其值为被选中的分支值：

```nif
fn abs(n: i32): i32 {
    if n < 0 { -n }
    else { n }
}
```

### 单行 if

```nif
if x == 5 { printf("five\n") }
```

## while 循环

### 基本语法

```nif
i := 0
while i < 10 {
    printf("%d ", i)
    i = i + 1
}
```

### 嵌套 while

```nif
a := 0
while a < 3 {
    b := 0
    while b < 4 {
        printf("(%d,%d) ", a, b)
        b = b + 1
    }
    a = a + 1
}
```

## for 循环

### 范围 for

```nif
for i in 10 {
    printf("%d ", i)     // 输出 0 1 2 3 4 5 6 7 8 9
}
```

`for i in N` 等价于 `i` 从 `0` 到 `N-1` 的循环。

### for 配合 break/continue

```nif
for i in 100 {
    if i == 5 { break }
    printf("%d ", i)     // 输出 0 1 2 3 4
}
```

## break

立即退出当前循环：

```nif
j := 0
while j < 10 {
    if j == 5 { break }
    printf("%d ", j)
    j = j + 1
}
// 输出: 0 1 2 3 4
```

## continue

跳过本次循环剩余部分，进入下一次迭代：

```nif
m := 0
while m < 10 {
    m = m + 1
    if m - (m/2)*2 == 0 { continue }   // 偶数跳过
    printf("%d ", m)                     // 只输出奇数
}
// 输出: 1 3 5 7 9
```

## 循环中使用 if

```nif
i := 0
while i < 100 {
    if i - (i/2)*2 == 0 {
        printf("%d is even\n", i)
    } else {
        printf("%d is odd\n", i)
    }
    i = i + 1
}
```

## 常见模式

### 累加

```nif
sum := 0
i := 0
while i <= 100 {
    sum = sum + i
    i = i + 1
}
// sum = 5050
```

### 搜索

```nif
target := 7
k := 0
found := 0
while k < 10 {
    if k == target {
        found = 1
        break
    }
    k = k + 1
}
```

### 条件循环

```nif
// Leibniz 级数求 π
pi := 0.0
sign := 1.0
i := 0
while i < 10000000 {
    pi = pi + sign / (2.0 * i + 1.0)
    sign = sign * (-1.0)
    i = i + 1
}
```

## 限制

- 不支持 `do...while` 循环
- `for` 仅支持范围迭代（`for i in N`），不支持通用迭代器
- `break`/`continue` 仅作用于最内层循环（无标签跳转）

## 完整示例

```nif
extern printf(fmt: string, ...): i32

fn main(): i32 {
    // for 循环
    printf("Count: ")
    for i in 5 {
        printf("%d ", i)
    }
    printf("\n")
    
    // while + break
    printf("Break at 5: ")
    j := 0
    while j < 10 {
        if j == 5 { break }
        printf("%d ", j)
        j = j + 1
    }
    printf("\n")
    
    // while + continue（只输出奇数）
    printf("Odd numbers: ")
    k := 0
    while k < 10 {
        k = k + 1
        if k - (k/2)*2 == 0 { continue }
        printf("%d ", k)
    }
    printf("\n")
    
    // if/else 链
    x := 15
    if x < 10 {
        printf("small\n")
    } else if x < 20 {
        printf("medium\n")
    } else {
        printf("large\n")
    }
    
    0
}
```
