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


def compile_one(src_path: Path, opt_cse: bool, tag: str):
    code = src_path.read_text(encoding="utf-8")
    p = VerilogParser(opt_cse=opt_cse)
    p.parse(code)
    il = p.generate_rtlil()
    (OUT_DIR / f"{tag}.il").write_text(il, encoding="utf-8")
    dot = p.generate_dot()
    (OUT_DIR / f"{tag}.dot").write_text(dot, encoding="utf-8")
    return len(p.cells)


def main():
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    src = BASE_DIR / "cse.v"

    n0 = compile_one(src, opt_cse=False, tag="cse_no_cse")
    n1 = compile_one(src, opt_cse=True, tag="cse_with_cse")
    print(f"cells without CSE: {n0}")
    print(f"cells with CSE:    {n1}")

    dot_exe = find_dot_exe()
    if dot_exe is not None:
        subprocess.run([str(dot_exe), "-Tpng", str(OUT_DIR / "cse_no_cse.dot"), "-o", str(OUT_DIR / "cse_no_cse.png")], check=True)
        subprocess.run([str(dot_exe), "-Tpng", str(OUT_DIR / "cse_with_cse.dot"), "-o", str(OUT_DIR / "cse_with_cse.png")], check=True)


if __name__ == "__main__":
    main()
