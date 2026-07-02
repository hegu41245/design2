from pathlib import Path
import subprocess
import sys

BASE_DIR = Path(__file__).resolve().parent
sys.path.insert(0, str(BASE_DIR.parent))

from verilog_compiler import VerilogParser


OUT_DIR = BASE_DIR / "out"


def find_dot_exe():
    dot = Path(r"D:\Graphviz\bin\dot.exe")
    if dot.exists():
        return dot
    for root in [Path(r"C:\Program Files\Graphviz"), Path(r"C:\Program Files (x86)\Graphviz"), Path(r"D:\Graphviz")]:
        if root.exists():
            hits = list(root.rglob("dot.exe"))
            if hits:
                return hits[0]
    return None


def compile_one(src_path: Path, opt_expr: bool, tag: str):
    code = src_path.read_text(encoding="utf-8")
    p = VerilogParser(opt_cse=True, opt_expr=opt_expr)
    p.parse(code)
    il = p.generate_rtlil()
    (OUT_DIR / f"{tag}.il").write_text(il, encoding="utf-8")
    dot = p.generate_dot()
    (OUT_DIR / f"{tag}.dot").write_text(dot, encoding="utf-8")
    return len(p.cells)


def main():
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    src = BASE_DIR / "expr.v"

    n0 = compile_one(src, opt_expr=False, tag="expr_no_opt")
    n1 = compile_one(src, opt_expr=True, tag="expr_opt")
    print(f"cells without opt_expr: {n0}")
    print(f"cells with opt_expr:    {n1}")

    dot_exe = find_dot_exe()
    if dot_exe is not None:
        subprocess.run([str(dot_exe), "-Tpng", str(OUT_DIR / "expr_no_opt.dot"), "-o", str(OUT_DIR / "expr_no_opt.png")], check=True)
        subprocess.run([str(dot_exe), "-Tpng", str(OUT_DIR / "expr_opt.dot"), "-o", str(OUT_DIR / "expr_opt.png")], check=True)


if __name__ == "__main__":
    main()
