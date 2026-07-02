import re


_CONST_RE = re.compile(r"^\d+'([01xz])$")


def _is_const(sig):
    m = _CONST_RE.match(sig)
    if not m:
        return None
    b = m.group(1)
    if b == "0":
        return 0
    if b == "1":
        return 1
    return None


def _const(v):
    return "1'1" if v else "1'0"


def _apply_map(sig, rep):
    while sig in rep:
        ns = rep[sig]
        if ns == sig:
            break
        sig = ns
    return sig


def opt_expr(cells, connects):
    rep = {}
    changed = True
    out_wire_set = {out for _, _, _, out in cells}

    while changed:
        changed = False
        new_cells = []

        norm_cells = []
        for cell_name, cell_type, args, out_wire in cells:
            n_args = [_apply_map(a, rep) for a in args]
            norm_cells.append((cell_name, cell_type, n_args, out_wire))
        norm_conns = [(lhs, _apply_map(rhs, rep)) for lhs, rhs in connects]

        for cell_name, cell_type, args, out_wire in norm_cells:
            if out_wire in rep:
                changed = True
                continue

            if cell_type == "$not":
                a = args[0]
                cv = _is_const(a)
                if cv is not None:
                    rep[out_wire] = _const(0 if cv else 1)
                    changed = True
                    continue
                if a == out_wire:
                    rep[out_wire] = a
                    changed = True
                    continue
                new_cells.append((cell_name, cell_type, [a], out_wire))
                continue

            if cell_type in ("$and", "$or", "$add"):
                a, b = args[0], args[1]
                ca, cb = _is_const(a), _is_const(b)

                if cell_type == "$and":
                    if ca == 0 or cb == 0:
                        rep[out_wire] = _const(0)
                        changed = True
                        continue
                    if ca == 1:
                        rep[out_wire] = b
                        changed = True
                        continue
                    if cb == 1:
                        rep[out_wire] = a
                        changed = True
                        continue
                    if a == b:
                        rep[out_wire] = a
                        changed = True
                        continue

                if cell_type == "$or":
                    if ca == 1 or cb == 1:
                        rep[out_wire] = _const(1)
                        changed = True
                        continue
                    if ca == 0:
                        rep[out_wire] = b
                        changed = True
                        continue
                    if cb == 0:
                        rep[out_wire] = a
                        changed = True
                        continue
                    if a == b:
                        rep[out_wire] = a
                        changed = True
                        continue

                if cell_type == "$add":
                    if ca is not None and cb is not None:
                        rep[out_wire] = _const((ca + cb) & 1)
                        changed = True
                        continue
                    if ca == 0:
                        rep[out_wire] = b
                        changed = True
                        continue
                    if cb == 0:
                        rep[out_wire] = a
                        changed = True
                        continue
                    if a == b and ca is None:
                        rep[out_wire] = _const(0)
                        changed = True
                        continue

                new_cells.append((cell_name, cell_type, [a, b], out_wire))
                continue

            new_cells.append((cell_name, cell_type, args, out_wire))

        rep2 = {}
        for k, v in rep.items():
            rep2[k] = _apply_map(v, rep)
        rep = rep2

        for out_wire in list(rep.keys()):
            if out_wire not in out_wire_set:
                del rep[out_wire]

        cells = new_cells
        connects = norm_conns

    final_cells = []
    for cell_name, cell_type, args, out_wire in cells:
        n_args = [_apply_map(a, rep) for a in args]
        final_cells.append((cell_name, cell_type, n_args, out_wire))
    final_connects = [(lhs, _apply_map(rhs, rep)) for lhs, rhs in connects]

    return final_cells, final_connects

