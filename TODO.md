# TODO — Niflang v0.21 → v0.22.0

## 自举  (语言独立)
- [ ] parser: token→AST, Niflang 写 Niflang
- [ ] codegen: AST→IR→x64, 替换两个后端
- [ ] self: niflang compile niflang.nif → 自举闭环

## 标准库
- [ ] http: client + server
- [ ] crypto: sha256/md5
- [ ] fs 完整: walk/copy/mkdir/rm

## 工具链
- [ ] LSP: 补全 + 跳转定义 + 悬停类型
- [ ] nifpkg: install/init/publish
- [ ] nifmt: 代码格式化

## 语言
- [ ] lambda: fn(x){ x+1 }
- [ ] match: match x { 1=>.., _=>.. }
- [ ] array:可变长度数组

## 性能
- [ ] IR regalloc: linear scan → π 0.25s
- [ ] IR→C emitter: 统一后端
