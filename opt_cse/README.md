# Rewrite（基于 ABC 的逻辑重写）优化实验

本文件夹用于演示与测试“逻辑重写（Rewrite）”优化：通过对组合逻辑网表做等价变换（例如提取公因子、重写局部结构），在不改变功能的前提下降低门数量或改善结构。

在 Yosys 中这类优化通常通过 `abc` 完成（ABC 内部会做 cut 枚举 + 模式匹配/重写），因此本实验以 `abc` 作为实现载体，并用 before/after 网表图与 `stat` 输出验证效果。为了兼容你当前环境，脚本使用不带 `-z` 的 rewrite/refactor/balance 序列。

## 文件说明
- `yosys_demo.v`：用于触发 rewrite 的示例 Verilog（形如 `(a&b)|(a&~b)|(a&c)`，可被重写/化简为更小的等价网络）
- `run_before_after_builtin.ys`：Yosys 脚本（before：show；after：abc；再次 show）
- `run_all_builtin.ps1`：一键运行脚本，生成 `builtin_before/builtin_after` 的 dot/png
- `out/`：运行脚本后生成的输出目录

## 运行方式（推荐用于录屏）
在已加载 OSS CAD Suite 环境的 PowerShell 中执行：

```powershell
cd d:\design2\opt_cse
powershell -ExecutionPolicy Bypass -File .\run_all_builtin.ps1 yosys "D:\Graphviz\bin\dot.exe"
```

输出（用于 before/after 对比）：
- `opt_cse/out/builtin_before.dot`, `opt_cse/out/builtin_after.dot`
- `opt_cse/out/builtin_before.png`, `opt_cse/out/builtin_after.png`
- 控制台 `stat` 输出（优化前/后门数量对比）

## 为什么这属于“rewrite”
示例电路包含 `(a&b)` 与 `(a&~b)` 两个互补分支，它们满足等价化简：
- `(a & b) | (a & ~b)  ==  a`

因此对整体表达式：
- `(a & b) | (a & ~b) | (a & c)  ==  a`

经 `abc` 重写/重构后常见现象是将原本的多级门结构化简为更少的门（甚至直接连线），`stat` 与 before/after 网表图会反映出差异。
