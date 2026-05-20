/* ================================================================
 * 手写C 等价实现 — 对比 Niflang v5
 * ================================================================ */

#include <stdio.h>
#include <stdint.h>
#include <math.h>

// ── 类型：手写 typedef + 字段 ──
typedef struct { double x, y, z; } Vec3;

// ── 方法：手写函数，显式 self 指针 ──
double Vec3_len(Vec3* self) {
    return sqrt(self->x*self->x + self->y*self->y + self->z*self->z);
}

double Vec3_dot(Vec3* self, Vec3* other) {
    return self->x*other->x + self->y*other->y + self->z*other->z;
}

Vec3 Vec3_cross(Vec3* self, Vec3* other) {
    return (Vec3){
        self->y*other->z - self->z*other->y,
        self->z*other->x - self->x*other->z,
        self->x*other->y - self->y*other->x
    };
}

// ── 内置类型扩展：无此概念，手写函数 ──
int32_t i32_double(int32_t self) { return self * 2; }

int32_t fib(int32_t self) {
    if (self < 2) return self;
    return fib(self-1) + fib(self-2);
}

int32_t fib_loop(int32_t n) {
    int32_t a = 0, b = 1;
    for (int32_t i = 0; i < n; i++) { int32_t t = a+b; a = b; b = t; }
    return a;
}

int main() {
    // 变量声明：显式类型
    int32_t x = 42;
    int32_t y = i32_double(x);
    printf("%d * 2 = %d\n", x, y);
    
    // 结构体 + 方法：显式 & 传指针
    Vec3 a = {1.0, 2.0, 3.0};
    Vec3 b = {4.0, 5.0, 6.0};
    
    printf("dot(a,b):   %f\n", Vec3_dot(&a, &b));
    printf("len(a):     %f\n", Vec3_len(&a));
    
    // 递归 fib：普通函数调用
    printf("fib(10):    %d\n", fib(10));
    printf("fib(40):    %d (loop)\n", fib_loop(40));
    
    return 0;
}
