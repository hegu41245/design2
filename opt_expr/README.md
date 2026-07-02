# opt_expr（常量折叠 / 简化重写）优化实验

本文件夹实现一个简化版 `opt_expr`：对网表中的 `$and/$or/$not/$add` 单元做常量折叠与简单表达式重写，用于减少冗余 cell。

## 支持的优化
- 完全常量折叠：`and(0,1)->0`、`or(1,1)->1`、`not(0)->1`、`add(1,1)->0`（按 1bit 模 2）
- 部分常量折叠：`a&0->0`、`a&1->a`、`a|0->a`、`a|1->1`、`a+0->a`
- 逻辑门简化：`a&a->a`、`a+a->0`（1bit 语义下）
- 迭代到不再变化（fixpoint），与 Yosys `opt_expr` 的 `while(changed)` 风格一致

## 文件说明
- `opt_expr.py`：Python 版优化实现（输入 cells/connects，输出优化后的 cells/connects）
- `src/main.cpp`：C++ 版表达式重写/常量折叠实现，输入 Verilog，输出优化后的 Verilog
- `CMakeLists.txt`：C++ 版构建脚本
- `expr.v`：测试用例（包含常量与可简化表达式）
- `run_opt_expr_test.py`：Python 对比测试脚本（关闭 opt_expr vs 开启 opt_expr）
- `out/`：运行脚本后生成的输出目录

## 运行方式
在 `d:\design2` 下执行：

```powershell
python .\opt_expr\run_opt_expr_test.py
```

运行后会在 `opt_expr/out` 下生成：
- `expr_no_opt.il / expr_opt.il`
- `expr_no_opt.dot / expr_opt.dot`
- `expr_no_opt.png / expr_opt.png`（检测到 Graphviz 的 `dot.exe` 才会生成）

## 交给 Yosys 使用
如果你已安装 Yosys，可用 `read_ilang` 读入优化后的 RTLIL：

```bash
yosys -p "read_ilang opt_expr/out/expr_opt.il; show"
```

## C++ 版本构建与运行
在 `opt_expr` 目录下：

```powershell
cmake -S . -B build
cmake --build build --config Release
```

自测：

```powershell
.\build\Release\opt_expr.exe --selftest
```

对输入 Verilog 做优化并输出 Verilog：

```powershell
.\build\Release\opt_expr.exe .\expr.v .\out\expr_opt_cpp.v
```

## 集成到 Yosys（插件 pass）
本目录提供一个 Yosys 插件 pass：`opt_expr_demo`（避免与 Yosys 自带 `opt_expr` 同名）。

### 编译插件（需要 `yosys-config`）
在已加载 OSS CAD Suite 环境的窗口中执行（例如先运行 `D:\oss\oss-cad-suite\environment.ps1`）：

```powershell
$cxx = & yosys-config --cxx
$cxxflags = (& yosys-config --cxxflags) -split "\s+"
$ldflags = (& yosys-config --ldflags) -split "\s+"
& $cxx @cxxflags -shared opt_expr_demo.cc -o opt_expr_demo.dll @ldflags
```

### 运行并生成 before/after 图
```powershell
powershell -ExecutionPolicy Bypass -File .\run_all_yosys.ps1 yosys .\opt_expr_demo.dll
```

输出：
- `opt_expr/out/yosys_before.png`
- `opt_expr/out/yosys_after.png`
