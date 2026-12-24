# Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
# SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
"""Elya functions from Python (spec 2026-12-24-elya-python).

    import elya
    shapes = elya.load("shapes.elya")
    shapes.area(3.0)

Every `pub fn` of the file whose parameters and result are Int, Float, String, Bool,
Array(Float), Array(Int) or Tensor is a function here. The file is built once for each
change of it. The program runs beside Python until Python ends.
"""
import atexit, hashlib, os, re, secrets, shutil, socket, subprocess, sys

_KINDS = {"Int": "an_int", "Float": "a_float", "String": "a_text", "Bool": "a_bool", "Tensor": "a_tensor", "Array(Float)": "floats", "Array(Int)": "ints"}
_BACK = {"Int": "PyInt(%s)", "Float": "PyFloat(%s)", "String": "PyText(%s)", "Bool": "PyBool(%s)", "Tensor": "PyNumbers(%s)", "Array(Float)": "python.of_floats(%s)", "Array(Int)": "python.of_ints(%s)"}


class ElyaError(Exception):
    """What Elya said when a file could not be built, or when a call stopped it."""


def _functions(text):
    text = re.sub(r"//[^\n]*", "", text)
    for m in re.finditer(r"^pub fn (\w+)\(((?:[^()]|\([^()]*\))*)\)\s*(/\s*\{[^}]*\})?\s*->\s*(\w+(?:\(\w+\))?)", text, re.M):
        name, params, _, back = m.groups()
        kinds, names = [], []
        for p in re.split(r",(?![^(]*\))", params):
            if p.strip():
                n, _, t = p.partition(":")
                b = n.strip().startswith("borrow ")
                names.append(n.replace("borrow ", "").strip())
                kinds.append((re.sub(r"\s", "", t), b))
        if name != "main" and all(k in _KINDS for k, _ in kinds) and back in _BACK:
            yield name, names, kinds, back


def _sources(folder, module, got):
    """The text of a module and of all it imports, but for the library's own."""
    path = os.path.join(folder, *module.split("/")) + ".elya"
    if module not in got and os.path.exists(path):
        with open(path, encoding="utf-8") as f:
            got[module] = f.read()
        for m in re.finditer(r"^import ([\w/]+)", got[module], re.M):
            for name in {m.group(1), "/".join(module.split("/")[:-1] + [m.group(1)])}:
                _sources(folder, name, got)
    return got


def _wrapper(module, functions, grant):
    out = ["import elya/python / {IO}", "import elya/tensor", "import %s%s" % (module, " / {IO}" if grant else ""), "fn call(name: String, a: PyValues) / {IO} -> PyValue {"]
    for name, _, kinds, back in functions:
        args = []
        lets = ""
        for i, (k, borrowed) in enumerate(kinds):
            lets += "let a%d = python.%s(python.at(a, %d))  " % (i, _KINDS[k], i)
            args.append("a%d" % i)
        out.append('  if name == "%s" { %s%s } else {' % (name, lets, _BACK[back] % ("%s.%s(%s)" % (module, name, ", ".join(args)))))
    out.append('  io.eprintln("no such function: " <> name)  PyNothing ' + "}" * len(functions))
    out.append("}")
    out.append("pub fn main() { python.offer(call) }\n")
    return "\n".join(out)


class Module:
    """The functions of one Elya file."""

    def __init__(self, path, elya="elya"):
        path = os.path.abspath(path)
        with open(path, encoding="utf-8") as f:
            text = f.read()
        folder, file = os.path.split(path)
        module = file[: -len(".elya")]
        functions = list(_functions(text))
        if not functions:
            raise ElyaError("%s has no `pub fn` that can be called from Python" % file)
        exe = shutil.which(elya) or elya
        try:
            version = subprocess.run([exe, "--version"], capture_output=True, text=True).stdout
        except OSError:
            raise ElyaError("there is no `%s` here: install Elya, or say where it is with load(path, elya=...)" % elya) from None
        cache = os.path.join(folder, "__elyacache__")
        os.makedirs(cache, exist_ok=True)
        others = "".join(_sources(folder, module, {}).values())
        key = hashlib.sha256((version + exe + module + others).encode()).hexdigest()[:16]
        program = os.path.join(cache, module + "-" + key + (".exe" if os.name == "nt" else ""))
        if not os.path.exists(program):
            main = os.path.join(folder, "elya_from_python_%s_%d.elya" % (module, os.getpid()))
            try:
                for grant in (False, True):
                    with open(main, "w", encoding="utf-8") as f:
                        f.write(_wrapper(module, functions, grant))
                    r = subprocess.run([exe, "build", main, "-o", program], capture_output=True, text=True, encoding="utf-8", errors="replace", env={**os.environ, "NO_COLOR": "1"})
                    if r.returncode == 0:
                        break
                else:
                    raise ElyaError(re.sub(r"\x1b\[[0-9;]*m", "", r.stderr or r.stdout).strip())
            finally:
                for left in (main, main[: -len("elya")] + "ll"):
                    if os.path.exists(left):
                        os.remove(left)
        self._program, self._file, self._p = program, file, None
        for name, names, kinds, back in functions:
            setattr(self, name, self._function(name, names, [k for k, _ in kinds], back))

    def _start(self):
        s = socket.socket()
        s.bind(("127.0.0.1", 0))
        s.listen(1)
        s.settimeout(20)
        key = secrets.token_hex(16)
        self._p = subprocess.Popen([self._program, str(s.getsockname()[1])], env={**os.environ, "ELYA_KEY": key}, stderr=subprocess.PIPE)
        while True:
            c, _ = s.accept()
            self._f = c.makefile("rwb")
            c.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
            if self._hear() == key:
                break
        s.close()
        self._c = c
        atexit.register(self.close)

    def close(self):
        """Ends the program; a later call starts it again."""
        if self._p:
            try:
                self._f.close()
                self._c.close()
            except OSError:
                pass
            self._p.wait(10)
            self._p.stderr.close()
            self._p = None

    def _say(self, text):
        b = text.encode()
        self._f.write(b"%d\n" % len(b) + b)

    def _hear(self):
        n = self._f.readline()
        if not n:
            raise EOFError
        return self._f.read(int(n)).decode()

    def _function(self, name, names, kinds, back):
        def call(*args):
            if len(args) != len(kinds):
                raise TypeError("%s() takes %d arguments (%s), not %d" % (name, len(kinds), ", ".join(names), len(args)))
            if self._p is None:
                self._start()
            try:
                self._say(name)
                self._say(str(len(args)))
                for x, k, n in zip(args, kinds, names):
                    self._value(x, k, n)
                self._f.flush()
                k, s = self._hear(), self._hear()
                if k == "a":
                    dims = [int(d) for d in s.split()]
                    count = 1
                    for d in dims:
                        count *= d
                    raw = self._f.read(8 * count)
                    return _numbers(raw, dims, back)
                return {"i": int, "f": float, "s": str, "b": lambda v: v == "1", "n": lambda v: None}[k](s)
            except (EOFError, OSError):
                p, self._p = self._p, None
                said = p.stderr.read().decode(errors="replace").strip()
                p.wait()
                p.stderr.close()
                raise ElyaError(said or "%s ended" % self._file) from None

        call.__name__ = name
        call.__doc__ = "%s(%s) -> %s, from %s" % (name, ", ".join("%s: %s" % t for t in zip(names, kinds)), back, self._file)
        return call

    def _value(self, x, kind, name):
        if kind == "Int":
            if int(x) != x or not -(2**63) <= int(x) < 2**63:
                raise TypeError("%s: a whole number of 64 bits was expected" % name)
            self._say("i"), self._say(str(int(x)))
        elif kind == "Float":
            self._say("f"), self._say(repr(float(x)))
        elif kind == "String":
            if not isinstance(x, str):
                raise TypeError("%s: a text was expected" % name)
            self._say("s"), self._say(x)
        elif kind == "Bool":
            self._say("b"), self._say("1" if x else "0")
        else:
            try:
                import numpy

                a = numpy.ascontiguousarray(x, "<f8")
                dims, raw = a.shape, a.tobytes()
            except ImportError:
                import array

                raw = array.array("d", x).tobytes()
                dims = [len(raw) // 8]
            self._say("a"), self._say(" ".join(map(str, dims)))
            self._f.write(raw)


def _numbers(raw, dims, back):
    try:
        import numpy

        a = numpy.frombuffer(raw, "<f8").reshape(dims)
        return a.astype("int64") if back == "Array(Int)" else a.copy()
    except ImportError:
        import array

        a = array.array("d")
        a.frombytes(raw)
        return [int(v) for v in a] if back == "Array(Int)" else list(a)


def load(path, elya="elya"):
    """Builds an Elya file, if it changed, and gives its functions."""
    return Module(path, elya)
