import re


_CONST_RE = re.compile(r"^\d+'[01xz]$")


class _ExprParser:
    _PREFIX_BP = 70
    _INFIX = {
        "+": ("add", 50, 51),
        "&": ("and", 40, 41),
        "|": ("or", 30, 31),
    }

    def __init__(self, tokens):
        self.tokens = tokens
        self.i = 0

    def peek(self):
        if self.i >= len(self.tokens):
            return None
        return self.tokens[self.i]

    def consume(self, expected=None):
        tok = self.peek()
        if tok is None:
            raise ValueError("unexpected end of expression")
        if expected is not None and tok != expected:
            raise ValueError(f"expected {expected}, got {tok}")
        self.i += 1
        return tok

    @staticmethod
    def _combine(op, left, right):
        args = []
        if isinstance(left, tuple) and left[0] == op:
            args.extend(left[1])
        else:
            args.append(left)
        if isinstance(right, tuple) and right[0] == op:
            args.extend(right[1])
        else:
            args.append(right)
        return (op, args)

    def parse(self):
        node = self._parse_bp(0)
        if self.peek() is not None:
            raise ValueError(f"unexpected token: {self.peek()}")
        return node

    def _parse_prefix(self):
        tok = self.consume()
        if tok == "!":
            operand = self._parse_bp(self._PREFIX_BP)
            return ("not", [operand])
        if tok == "(":
            node = self._parse_bp(0)
            self.consume(")")
            return node
        if tok in {")", "+", "&", "|"}:
            raise ValueError(f"unexpected token: {tok}")
        return tok

    def _parse_bp(self, min_bp):
        lhs = self._parse_prefix()
        while True:
            op_tok = self.peek()
            if op_tok not in self._INFIX:
                break
            op, lbp, rbp = self._INFIX[op_tok]
            if lbp < min_bp:
                break
            self.consume()
            rhs = self._parse_bp(rbp)
            lhs = self._combine(op, lhs, rhs)
        return lhs


class VerilogParser:
    def __init__(self, opt_cse=True, opt_expr=False):
        self.module_name = ""
        self.inputs = []
        self.outputs = []
        self.wires = []
        self.assigns = []
        self.cells = []
        self.connects = []
        self.counter = 0
        self.opt_cse = opt_cse
        self.opt_expr = opt_expr

    @staticmethod
    def _parse_ansi_ports(code):
        m = re.search(r"\bmodule\s+\w+\s*\((.*?)\)\s*;", code, flags=re.S)
        if not m:
            return [], []
        portlist = m.group(1)
        items = [x.strip() for x in portlist.split(",")]
        cur = None
        ins = []
        outs = []
        for it in items:
            if not it:
                continue
            low = it.lower()
            if low.startswith("input "):
                cur = "input"
                it = it[6:].strip()
            elif low.startswith("output "):
                cur = "output"
                it = it[7:].strip()
            elif low.startswith("inout "):
                cur = "inout"
                it = it[6:].strip()

            parts = [p for p in it.split() if p]
            if not parts:
                continue
            name = parts[-1]
            if cur == "input":
                ins.append(name)
            elif cur == "output":
                outs.append(name)
        return ins, outs

    def parse(self, code):
        self.module_name = ""
        self.inputs = []
        self.outputs = []
        self.wires = []
        self.assigns = []

        module_match = re.search(r"\bmodule\s+(\w+)\s*\(", code)
        if module_match:
            self.module_name = module_match.group(1)

        ansi_ins, ansi_outs = self._parse_ansi_ports(code)
        self.inputs.extend(ansi_ins)
        self.outputs.extend(ansi_outs)

        code_wo_header = re.sub(r"\bmodule\s+\w+\s*\(.*?\)\s*;", " ", code, count=1, flags=re.S)

        for chunk in re.findall(r"\binput\s+([^;]+);", code_wo_header, flags=re.S):
            self.inputs.extend([x.strip() for x in chunk.split(",") if x.strip()])

        for chunk in re.findall(r"\boutput\s+([^;]+);", code_wo_header, flags=re.S):
            self.outputs.extend([x.strip() for x in chunk.split(",") if x.strip()])

        self.inputs = list(dict.fromkeys(self.inputs))
        self.outputs = list(dict.fromkeys(self.outputs))

        for chunk in re.findall(r"\bwire\s+([^;]+);", code_wo_header, flags=re.S):
            self.wires.extend([x.strip() for x in chunk.split(",") if x.strip()])

        for assign in re.findall(r"\bassign\s+(.+?);", code_wo_header, flags=re.S):
            lhs, sep, rhs = assign.partition("=")
            if not sep:
                raise ValueError(f"invalid assign statement: {assign!r}")
            lhs = lhs.strip()
            rhs = rhs.strip()
            if not lhs or not rhs:
                raise ValueError(f"invalid assign statement: {assign!r}")
            self.assigns.append((lhs, rhs))

    @staticmethod
    def _tokenize_expr(expr):
        tokens = []
        i = 0
        n = len(expr)
        while i < n:
            ch = expr[i]
            if ch == "！":
                ch = "!"
            if ch.isspace():
                i += 1
                continue
            if ch in ("!", "&", "|", "+", "(", ")"):
                tokens.append(ch)
                i += 1
                continue
            if ch in ("0", "1"):
                tokens.append(ch)
                i += 1
                continue
            if ch.isalpha() or ch == "_":
                j = i + 1
                while j < n and (expr[j].isalnum() or expr[j] == "_"):
                    j += 1
                tokens.append(expr[i:j])
                i = j
                continue
            raise ValueError(f"invalid character in expression: {ch!r}")
        return tokens

    def parse_expression(self, expr):
        tokens = self._tokenize_expr(expr)
        return _ExprParser(tokens).parse()

    @staticmethod
    def _expr_key(expr):
        if not isinstance(expr, tuple):
            return ("var", expr)

        op, args = expr
        if op == "not":
            return ("not", VerilogParser._expr_key(args[0]))

        if op not in {"and", "or", "add"}:
            raise ValueError(f"unsupported operator: {op}")

        child_keys = [VerilogParser._expr_key(a) for a in args]
        child_keys.sort(key=repr)
        k = child_keys[0]
        for nk in child_keys[1:]:
            a, b = sorted([k, nk], key=repr)
            k = (op, a, b)
        return k

    def _emit_expr_cells(self, expr, memo=None):
        if memo is None:
            return self._emit_expr_cells_no_cse(expr)
        return self._emit_expr_cells_cse(expr, memo)

    def _emit_expr_cells_no_cse(self, expr):
        if not isinstance(expr, tuple):
            if expr == "0":
                return [], "1'0"
            if expr == "1":
                return [], "1'1"
            return [], expr

        op, args = expr
        if op == "not":
            child_cells, child_sig = self._emit_expr_cells_no_cse(args[0])
            cell_name = f"$not{self.counter}"
            self.counter += 1
            out_wire = f"{cell_name}_Y"
            return child_cells + [(cell_name, "$not", [child_sig], out_wire)], out_wire

        if op not in {"and", "or", "add"}:
            raise ValueError(f"unsupported operator: {op}")

        all_cells = []
        sigs = []
        for a in args:
            cells, sig = self._emit_expr_cells_no_cse(a)
            all_cells.extend(cells)
            sigs.append(sig)

        if len(sigs) < 2:
            return all_cells, sigs[0]

        temp = sigs[0]
        for sig in sigs[1:]:
            cell_name = f"${op}{self.counter}"
            self.counter += 1
            out_wire = f"{cell_name}_Y"
            all_cells.append((cell_name, f"${op}", [temp, sig], out_wire))
            temp = out_wire
        return all_cells, temp

    def _emit_expr_cells_cse(self, expr, memo):
        key = self._expr_key(expr)
        if key in memo:
            return [], memo[key]

        if not isinstance(expr, tuple):
            if expr == "0":
                memo[key] = "1'0"
                return [], "1'0"
            if expr == "1":
                memo[key] = "1'1"
                return [], "1'1"
            memo[key] = expr
            return [], expr

        op, args = expr
        if op == "not":
            child_cells, child_sig = self._emit_expr_cells_cse(args[0], memo)
            child_key = self._expr_key(args[0])
            node_key = ("not", child_key)
            if node_key in memo:
                memo[key] = memo[node_key]
                return child_cells, memo[node_key]
            cell_name = f"$not{self.counter}"
            self.counter += 1
            out_wire = f"{cell_name}_Y"
            memo[node_key] = out_wire
            memo[key] = out_wire
            return child_cells + [(cell_name, "$not", [child_sig], out_wire)], out_wire

        if op not in {"and", "or", "add"}:
            raise ValueError(f"unsupported operator: {op}")

        all_cells = []
        pairs = []
        for a in args:
            cells, sig = self._emit_expr_cells_cse(a, memo)
            all_cells.extend(cells)
            pairs.append((self._expr_key(a), sig))

        if len(pairs) < 2:
            memo[key] = pairs[0][1]
            return all_cells, pairs[0][1]

        pairs.sort(key=lambda x: repr(x[0]))
        temp_k, temp_sig = pairs[0]
        for next_k, next_sig in pairs[1:]:
            a, b = sorted([temp_k, next_k], key=repr)
            bin_k = (op, a, b)
            if bin_k in memo:
                temp_sig = memo[bin_k]
                temp_k = bin_k
                continue

            sig_a = temp_sig if a == temp_k else next_sig
            sig_b = next_sig if b == next_k else temp_sig
            cell_name = f"${op}{self.counter}"
            self.counter += 1
            out_wire = f"{cell_name}_Y"
            all_cells.append((cell_name, f"${op}", [sig_a, sig_b], out_wire))
            memo[bin_k] = out_wire
            temp_sig = out_wire
            temp_k = bin_k

        memo[key] = temp_sig
        return all_cells, temp_sig

    @staticmethod
    def _fmt_sig(sig):
        if sig.startswith("$"):
            return sig
        if _CONST_RE.match(sig):
            return sig
        return f"\\{sig}"

    def generate_rtlil(self):
        self.counter = 0
        self.cells = []
        connects = []
        memo = {} if self.opt_cse else None

        for lhs, rhs in self.assigns:
            expr = self.parse_expression(rhs)
            new_cells, sig = self._emit_expr_cells(expr, memo)
            self.cells.extend(new_cells)
            connects.append((lhs, sig))

        if self.opt_expr:
            from opt_expr.opt_expr import opt_expr

            self.cells, connects = opt_expr(self.cells, connects)

        self.connects = connects

        rtlil = ""
        rtlil += "# Generated by My Verilog Parser\n"
        rtlil += f"# RTLIL representation of module {self.module_name}\n"
        rtlil += f"autoidx {self.counter}\n"
        rtlil += "attribute \\cells_not_processed 1\n"
        rtlil += f"module \\{self.module_name}\n"

        for _, _, _, out_wire in self.cells:
            rtlil += f"wire {out_wire}\n"

        idx = 1
        for inp in self.inputs:
            rtlil += f"wire input {idx} \\{inp}\n"
            idx += 1
        for outp in self.outputs:
            rtlil += f"wire output {idx} \\{outp}\n"
            idx += 1

        for w in self.wires:
            rtlil += f"wire \\{w}\n"

        for cell_name, cell_type, args, out_wire in self.cells:
            rtlil += f"cell {cell_type} {cell_name}\n"
            rtlil += "parameter \\A_SIGNED 0\n"
            rtlil += "parameter \\A_WIDTH 1\n"
            if cell_type != "$not":
                rtlil += "parameter \\B_SIGNED 0\n"
                rtlil += "parameter \\B_WIDTH 1\n"
            rtlil += "parameter \\Y_WIDTH 1\n"
            rtlil += f"connect \\A {self._fmt_sig(args[0])}\n"
            if cell_type != "$not":
                rtlil += f"connect \\B {self._fmt_sig(args[1])}\n"
            rtlil += f"connect \\Y {out_wire}\n"
            rtlil += "end\n"

        for lhs, sig in connects:
            rtlil += f"connect \\{lhs} {self._fmt_sig(sig)}\n"

        rtlil += "end\n"
        return rtlil

    def generate_dot(self):
        input_set = set(self.inputs)
        output_set = set(self.outputs)
        wire_set = set(self.wires)

        cell_nodes = {}
        sig_nodes = {}

        def sig_id(name):
            if name not in sig_nodes:
                sig_nodes[name] = f"sig{len(sig_nodes)}"
            return sig_nodes[name]

        def cell_id(name):
            if name not in cell_nodes:
                cell_nodes[name] = f"cell{len(cell_nodes)}"
            return cell_nodes[name]

        for cell_name, _, args, out_wire in self.cells:
            cell_id(cell_name)
            sig_id(out_wire)
            for a in args:
                sig_id(a)

        for lhs, rhs_sig in self.connects:
            sig_id(lhs)
            sig_id(rhs_sig)

        lines = []
        lines.append(f"digraph {self.module_name} {{")
        lines.append("    rankdir=TB;")

        for name, nid in sig_nodes.items():
            if name in input_set or name in output_set or _CONST_RE.match(name):
                shape = "box"
            else:
                shape = "circle"
            lines.append(f'    {nid} [shape={shape}, label="{name}"];')

        for cell_name, cell_type, _, _ in self.cells:
            nid = cell_id(cell_name)
            lines.append(f'    {nid} [shape=box, label="{cell_type}\\n{cell_name}"];')

        for cell_name, _, args, out_wire in self.cells:
            c = cell_id(cell_name)
            if len(args) >= 1:
                lines.append(f"    {sig_id(args[0])} -> {c} [label=\"A\"];")
            if len(args) >= 2:
                lines.append(f"    {sig_id(args[1])} -> {c} [label=\"B\"];")
            lines.append(f"    {c} -> {sig_id(out_wire)} [label=\"Y\"];")

        for lhs, rhs_sig in self.connects:
            lines.append(f"    {sig_id(rhs_sig)} -> {sig_id(lhs)} [style=dashed, label=\"=\"];")

        lines.append("}")
        return "\n".join(lines) + "\n"


def _compile_file(in_path, out_path, out_dot_path=None, opt_cse=True, opt_expr=False):
    with open(in_path, "r", encoding="utf-8") as f:
        code = f.read()
    parser = VerilogParser(opt_cse=opt_cse, opt_expr=opt_expr)
    parser.parse(code)
    rtlil = parser.generate_rtlil()
    with open(out_path, "w", encoding="utf-8") as f:
        f.write(rtlil)
    if out_dot_path:
        dot = parser.generate_dot()
        with open(out_dot_path, "w", encoding="utf-8") as f:
            f.write(dot)


def main():
    _compile_file("carry.v", "carry_my.il", "carry_my.dot", opt_expr=True)
    _compile_file("op_exp0.v", "op_exp0_my.il", "op_exp0_my.dot", opt_expr=True)
    try:
        _compile_file("test.v", "test_my.il", "test_my.dot", opt_expr=True)
        print("test.v processed successfully!")
    except FileNotFoundError:
        pass
    print("RTLIL files generated successfully!")


if __name__ == "__main__":
    main()
