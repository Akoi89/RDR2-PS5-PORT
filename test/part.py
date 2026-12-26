#!/usr/bin/env python3
"""part.py <test file> <k> <n>: every n-th scenario of a test file, from the k-th, so that run_all.sh
can run the slow ones side by side. Each part has its own ports and its own build. The scenarios of a
file don't use each other's results; one that did would stop here with a NameError."""
import ast
import os
import sys

path, k, n = os.path.abspath(sys.argv[1]), int(sys.argv[2]), int(sys.argv[3])
sys.argv = [path]
sys.path.insert(0, os.path.dirname(path))
tree = ast.parse(open(path).read(), path)
for node in ast.walk(tree):  # the ports: the fake console's and the payload's lock
    if isinstance(node, ast.Constant):
        if isinstance(node.value, int) and node.value in (17440, 47962):
            node.value += 20 + k
        elif isinstance(node.value, str):
            node.value = node.value.replace("LOCK_PORT=47961", f"LOCK_PORT={47981 + 10 * k}")
main = next(d for d in tree.body if isinstance(d, ast.FunctionDef) and d.name == "main")


def calls(stmt, *names):
    f = stmt.value.func if isinstance(stmt, ast.Expr) and isinstance(stmt.value, ast.Call) else None
    return ast.unparse(f) in names if f else False


starts = [i for i, s in enumerate(main.body) if calls(s, "scenario")]
end = next(i for i, s in enumerate(main.body) if i > starts[-1] and calls(s, "print", "shutil.rmtree"))
kept = main.body[:starts[0]]
for i, (a, b) in enumerate(zip(starts, starts[1:] + [end])):
    if i % n == k:
        kept += main.body[a:b]
main.body = kept + main.body[end:]
import fake_rdr2  # noqa: E402
fake_rdr2.PORT += 40 + k
exec(compile(tree, path, "exec"), {"__name__": "__main__", "__file__": path})
