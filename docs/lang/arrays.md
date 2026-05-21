# Niflang 数组

## 数组字面量

使用方括号 `[]` 创建数组：

```nif
a := [10, 20, 30, 40, 50]
b := [1.5, 2.5, 3.5]         // f64 数组
c := ["hello", "world"]       // string 数组
```

数组元素类型必须一致，由第一个元素决定数组类型。

## 索引访问

```nif
a := [10, 20, 30]

x := a[0]          // 10
y := a[1]          // 20
z := a[2]          // 30
```

索引从 `0` 开始，越界行为未定义（与 C 一致）。

## 元素赋值

```nif
a := [1, 2, 3]
a[0] = 99          // a 变为 [99, 2, 3]
```

## 交换元素

```nif
a := [5, 2, 8]
t := a[0]
a[0] = a[2]
a[2] = t           // a 变为 [8, 2, 5]
```

## 遍历数组

### while 循环

```nif
arr := [10, 20, 30, 40, 50]
sum := 0
i := 0
while i < 5 {
    sum = sum + arr[i]
    i = i + 1
}
printf("sum = %d\n", sum)      // 150
```

### for 循环

```nif
arr := [10, 20, 30, 40, 50]
sum := 0
for i in 5 {
    sum = sum + arr[i]
}
```

## 排序示例

```nif
extern printf(fmt: string, ...): i32

fn main(): i32 {
    a := [5, 2, 8, 1, 9, 3]
    n := 6
    
    // 冒泡排序
    i := 0
    while i < n {
        j := 0
        while j < n - 1 {
            if a[j] > a[j + 1] {
                t := a[j]
                a[j] = a[j + 1]
                a[j + 1] = t
            }
            j = j + 1
        }
        i = i + 1
    }
    
    // 输出
    i = 0
    while i < n {
        printf("%d ", a[i])
        i = i + 1
    }
    printf("\n")
    
    0
}
```

## 限制

- 数组长度在编译时确定（定长数组）
- 不支持动态扩容
- 不支持切片（slice）操作
- 不支持多维数组（可用结构体嵌套实现）

## 完整示例

```nif
extern printf(fmt: string, ...): i32

fn main(): i32 {
    // 基本数组
    a := [10, 20, 30, 40, 50]
    printf("a[0]=%d a[2]=%d\n", a[0], a[2])
    
    // 修改
    a[0] = 99
    printf("after: a[0]=%d\n", a[0])
    
    // 求和
    sum := 0
    i := 0
    while i < 5 {
        sum = sum + a[i]
        i = i + 1
    }
    printf("sum = %d\n", sum)
    
    // 浮点数组
    f := [1.1, 2.2, 3.3]
    printf("f[1] = %.1f\n", f[1])
    
    0
}
```
