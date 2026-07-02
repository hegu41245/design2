# opt_muxtree（MUX 树无效分支消除）实验

本文件夹提供一个可独立使用的 `opt_muxtree`：用于优化由多级 `$mux` 级联形成的 MUX 树，消除“永远不会被选中”的分支，从而减少 cell 数量与连线复杂度。

本实现以 Yosys 插件 pass 形式提供，逻辑覆盖：
- `S` 为常量时：`$mux(S, A, B)` 直接替换为 `A` 或 `B`
- 同一选择信号嵌套时：`Y = S ? (S ? A1 : B1) : C` 可化简为 `Y = S ? A1 : C`（内层 `B1` 永不可达）
  - 对称形式：`Y = S ? C : (S ? A1 : B1)` 可化简为 `Y = S ? C : B1`
- `A == B` 时：`$mux(S, A, A)` 直接替换为 `A`

## 文件说明
- `opt_muxtree.cc`：Yosys 插件 pass 源码（编译成 `.so/.dll` 后通过 `yosys -m` 加载）
- `muxtree1.v`：测试用例（与你截图一致的嵌套 mux）
- `run_before_after.ys`：Yosys 脚本，生成优化前/后的 dot
- `render_png.ps1`：用 Graphviz 将 dot 渲染成 png（默认使用 `D:\Graphviz\bin\dot.exe`）

## 编译插件（需要你本机有 Yosys 开发环境）
在支持 `yosys-config` 的环境里执行（Linux/macOS/WSL/MSYS2 等）：

```bash
$(yosys-config --cxx) $(yosys-config --cxxflags) -shared opt_muxtree.cc -o opt_muxtree.so $(yosys-config --ldflags)
```

Windows 下如果你使用的是带 `yosys-config` 的构建环境，命令类似；如果你用的是预编译二进制且没有头文件/配置脚本，则需要改为源码方式编译。

## 运行与对比
1) 生成 before/after dot：

```bash
yosys -m opt_muxtree.so -s run_before_after.ys
```

2) 渲染 png：

```powershell
powershell -ExecutionPolicy Bypass -File .\render_png.ps1
```

输出文件：
- `out/before.dot`, `out/after.dot`
- `out/before.png`, `out/after.png`

## 常见问题：Yosys 退出码 -1073741515
如果运行时显示 `exit code=-1073741515`，通常表示 Windows 报错 `0xC0000135`（缺少 DLL/运行时）。常见原因：
- 没有使用 `oss-cad-suite-windows-x64-*.exe` 正式安装，只是拷贝了部分目录（例如仅拷贝了 `bin`）
- 缺少 Visual C++ 运行库或套件自带依赖未能正确找到

建议做法：
- 直接运行 OSS CAD Suite 的 `.exe` 安装包，安装到例如 `D:\oss-cad-suite`（路径避免中文/空格）
- 安装完成后先验证：`D:\oss-cad-suite\bin\yosys.exe -V`

## 用于 Yosys 系统
本实现是标准 Yosys pass：加载插件后可以直接在脚本里调用：

```bash
yosys -m opt_muxtree.so -p "read_verilog muxtree1.v; proc; opt_muxtree; opt; show"
```
