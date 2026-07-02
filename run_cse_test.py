from pathlib import Path

from verilog_compiler import VerilogParser


BASE_DIR = Path(__file__).resolve().parent


def compile_one(src_path: Path, opt_cse: bool, tag: str):
    code = src_path.read_text(encoding="utf-8")
    p = VerilogParser(opt_cse=opt_cse)
    p.parse(code)
    il = p.generate_rtlil()
    (BASE_DIR / f"{tag}.il").write_text(il, encoding="utf-8")
    dot = p.generate_dot()
    (BASE_DIR / f"{tag}.dot").write_text(dot, encoding="utf-8")
    return len(p.cells)


def main():
    src = BASE_DIR / "cse.v"
    n0 = compile_one(src, opt_cse=False, tag="cse_no_cse")
    n1 = compile_one(src, opt_cse=True, tag="cse_with_cse")
    print(f"cells without CSE: {n0}")
    print(f"cells with CSE:    {n1}")


if __name__ == "__main__":
    main()
