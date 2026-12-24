# Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
# SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
"""Elya in Jupyter (spec 2026-12-24-elya-jupyter).

`elya notebook --jupyter` puts it there. It keeps the cells that were run, and for each new
one has `elya notebook <file> --run` run them all as one program, of which it shows
what the new one gave.
"""
import base64
import json
import os
import re
import shutil
import signal
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
MARK = "\x1e"
KEYWORDS = ("borrow class const effect else extern fn forall handle if import instance let linear "
            "match must pub resume return type unit where with True False Unit").split()
DECLARED = re.compile(r"^(?:pub |linear |must )*(?:fn|type|effect|class|const|unit|extern \"[^\"]*\" fn)\s+(\w+)", re.M)
BUILT_IN = re.compile(r"\b(?:int|float|float32|string|array|buffer|frozen|vector|columns|io|time|arena|gpu)\.[a-z]\w*(?=\()")
INSTANCE = re.compile(r"^instance\s+([^{]*?)\s*\{", re.M)


def declares(code):
    return set(DECLARED.findall(code)) | set("instance " + x for x in INSTANCE.findall(code))


def fenced(code):
    # A cell cannot hold the end of its own block.
    return "\n".join(" " + l if l.startswith("```") else l for l in code.split("\n"))


def page(cells):
    return "\n\n".join("```elya\n%s\n```" % fenced(c) for c in cells) + "\n"


def last_gave(text, n):
    """What cell n gave, from the page that was run: the text, and the pictures' names."""
    at, lines, i = 0, text.split("\n"), 0
    out, pics = [], []
    while i < len(lines):
        if lines[i] == "```elya":
            at += 1
            i += 1
            while i < len(lines) and not lines[i].startswith("```"):
                i += 1
        elif lines[i] == "```output":
            i += 1
            while i < len(lines) and not lines[i].startswith("```"):
                if at == n:
                    out.append(lines[i])
                i += 1
        elif lines[i].startswith("![output](") and at == n:
            pics.append(lines[i][10:-1])
        i += 1
    return "\n".join(out), pics


def is_wrong(out):
    return bool(re.search(r"^(\[E0|elya: )", out, re.M))


class Runner:
    """The cells so far, and how the next is run. Knows nothing of Jupyter."""

    def __init__(self, elya, folder=None):
        self.elya = elya
        self.cells = []  # [key, code]
        self.dir = tempfile.mkdtemp(prefix="elya-jupyter-")
        self.folder = folder
        # The pictures' names begin with this, so that no file of yours has one of them.
        self.stem = "elya-cell-" + os.urandom(6).hex()
        self.child = None

    def before(self, key, code):
        """The cells this one follows, and where it goes. One run again takes its own place; one that
        declares anew what others did takes the names from them."""
        for i, (k, _) in enumerate(self.cells):
            if key is not None and k == key:
                return [c for c in self.cells[:i]], i
        mine = declares(code)
        kept = [c for c in self.cells if not (mine & declares(c[1]))]
        return kept, None

    def run(self, key, code, say):
        """Runs it; `say` is given text as it comes. (what is left to say, pictures, all right)"""
        earlier, place = self.before(key, code)
        name = os.path.join(self.dir, self.stem + ".md")
        with open(name, "w", encoding="utf-8", newline="\n") as f:
            f.write(page([c for _, c in earlier] + [code]))
        n = len(earlier) + 1
        own = {"creationflags": subprocess.CREATE_NEW_PROCESS_GROUP} if os.name == "nt" else {"start_new_session": True}
        status = 0
        self.child = subprocess.Popen([self.elya, "notebook", name, "--run"], stdin=subprocess.DEVNULL,
                                      stdout=subprocess.PIPE, stderr=subprocess.PIPE, cwd=self.folder or None, **own)
        said = ""
        try:
            while True:
                try:
                    _, err = self.child.communicate(timeout=0.15)
                    status = self.child.returncode
                    break
                except subprocess.TimeoutExpired:
                    now = self.so_far(n)
                    if now.startswith(said) and len(now) > len(said):
                        say(now[len(said):])
                        said = now
        except KeyboardInterrupt:
            self.stop()
            raise
        finally:
            self.child = None
        with open(name, encoding="utf-8") as f:
            text = f.read()
        out, pics = last_gave(text, n)
        if status != 0 and not is_wrong(out):
            for i in range(1, n):
                was = last_gave(text, i)[0]
                if is_wrong(was):
                    first = earlier[i - 1][1].strip().split("\n")[0]
                    err = ("an earlier cell, `%s`, does not go with this one:\n%s" % (first, was)).encode("utf-8")
                    break
            out = "elya: " + (err.decode("utf-8", "replace").strip() or "the notebook ended with status %d" % status)
        pictures = []
        for p in pics:
            p = os.path.join(self.folder or os.getcwd(), p)
            if os.path.exists(p):
                with open(p, "rb") as f:
                    pictures.append(f.read())
        self.tidy()
        bad = is_wrong(out)
        # The page's cells have other numbers than Jupyter's.
        out = out.replace("cell %d, line " % n, "line ")
        out = out + "\n" if out else ""
        rest = out[len(said):] if out.startswith(said) else out
        if not bad:
            if place is None:
                self.cells = earlier + [(key, code)]
            else:
                self.cells[place] = (key, code)
        return rest, pictures, not bad

    def so_far(self, n):
        """Whole lines that the running program has written in cell n."""
        try:
            with open(os.path.join(self.dir, self.stem + ".notebook.txt"), encoding="utf-8", errors="replace") as f:
                text = f.read()
        except OSError:
            return ""
        a = text.find("%scell %d\n" % (MARK, n))
        if a < 0:
            return ""
        lines = text[a:].split("\n")[1:-1]
        got = "\n".join(l for l in lines if not l.startswith(MARK)).lstrip("\n")
        return got + "\n" if got.strip() else ""

    def tidy(self):
        folder = self.folder or os.getcwd()
        for f in os.listdir(folder):
            if f.startswith(self.stem + "-") and f.endswith(".png"):
                os.remove(os.path.join(folder, f))

    def stop(self):
        c = self.child
        if c is None:
            return
        if os.name == "nt":
            subprocess.run(["taskkill", "/F", "/T", "/PID", str(c.pid)], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        else:
            try:
                os.killpg(c.pid, signal.SIGKILL)
            except OSError:
                pass
        c.wait()

    def close(self):
        self.stop()
        shutil.rmtree(self.dir, ignore_errors=True)


def library():
    """name.function -> its first line and the remark above it. What the language has
    itself, such as `float.sqrt`, is known by its name only, from where the library uses it."""
    known = {}
    for f in sorted(os.listdir(HERE)):
        if not f.endswith(".elya"):
            continue
        above = []
        with open(os.path.join(HERE, f), encoding="utf-8") as x:
            for l in x:
                l = l.rstrip("\n")
                for b in BUILT_IN.findall(l.split("//")[0]):
                    known.setdefault(b, (b, ""))
                if l.startswith("//"):
                    above.append(l[2:].strip())
                    continue
                m = re.match(r"pub (?:fn|effect|class|const) (\w+)", l)
                if m:
                    head = l.split(" {")[0]
                    known[f[:-5] + "." + m.group(1)] = (head, " ".join(above))
                if l.strip():
                    above = []
    return known


def word_at(code, at):
    m = re.search(r"[A-Za-z_][\w.]*$", code[:at])
    return m.group(0) if m else ""


def kernel_class():
    from ipykernel.kernelbase import Kernel

    class ElyaKernel(Kernel):
        implementation = "elya"
        implementation_version = "1.0"
        banner = "Elya"
        language_info = {"name": "elya", "mimetype": "text/x-elya", "file_extension": ".elya",
                         "pygments_lexer": "rust", "codemirror_mode": "rust"}

        def __init__(self, **kw):
            super().__init__(**kw)
            elya = os.environ.get("ELYA") or shutil.which("elya") or "elya"
            self.runner = Runner(elya)
            self.library = None

        def say(self, text, name="stdout"):
            self.send_response(self.iopub_socket, "stream", {"name": name, "text": text})

        async def do_execute(self, code, silent, store_history=True, user_expressions=None,
                             allow_stdin=False, *, cell_meta=None, cell_id=None, **more):
            fine = {"status": "ok", "execution_count": self.execution_count, "payload": [], "user_expressions": {}}
            if not code.strip():
                return fine
            quiet = (lambda t: None) if silent else self.say
            try:
                rest, pictures, good = self.runner.run(cell_id, code, quiet)
            except KeyboardInterrupt:
                return {"status": "abort", "execution_count": self.execution_count}
            except OSError as e:
                rest, pictures, good = "elya: cannot start %s: %s" % (self.runner.elya, e), [], False
            if good:
                if rest:
                    quiet(rest)
            if not silent:
                for p in pictures:
                    self.send_response(self.iopub_socket, "display_data", {
                        "data": {"image/png": base64.b64encode(p).decode("ascii"), "text/plain": "a picture"}, "metadata": {}})
            if good:
                return fine
            first = next((l for l in rest.split("\n") if re.match(r"\[E0|elya: ", l)), "wrong")
            m = re.match(r"\[(E\d+)\] (?:Error: )?(.*)", first)
            wrong = {"ename": m.group(1) if m else "elya", "evalue": m.group(2) if m else first.replace("elya: ", "", 1),
                     "traceback": rest.strip("\n").split("\n")}
            if not silent:
                self.send_response(self.iopub_socket, "error", wrong)
            return dict(wrong, status="error", execution_count=self.execution_count)

        def known(self):
            if self.library is None:
                self.library = library()
            return self.library

        def do_complete(self, code, cursor_pos):
            w = word_at(code, cursor_pos)
            names = set(KEYWORDS)
            for _, c in self.runner.cells:
                names |= set(x for x in declares(c) if " " not in x) | set(re.findall(r"^let (\w+)", c, re.M))
            if "." in w:
                names = set(self.known())
            fits = sorted(x for x in names if w and x.startswith(w))
            return {"status": "ok", "matches": fits, "cursor_start": cursor_pos - len(w), "cursor_end": cursor_pos, "metadata": {}}

        def do_inspect(self, code, cursor_pos, detail_level=0, omit_sections=()):
            end = cursor_pos + len(re.match(r"\w*", code[cursor_pos:]).group(0))
            got = self.known().get(word_at(code, end))
            data = {} if got is None else {"text/plain": got[0] + ("\n\n" + got[1] if got[1] else "")}
            return {"status": "ok", "found": got is not None, "data": data, "metadata": {}}

        def do_is_complete(self, code):
            bare = re.sub(r'"(?:\\.|[^"\\\n])*"|//.*', "", code)
            deep = sum(bare.count(c) for c in "([{") - sum(bare.count(c) for c in ")]}")
            return {"status": "incomplete", "indent": "  " * deep} if deep > 0 else {"status": "complete"}

        def do_shutdown(self, restart):
            self.runner.close()
            return {"status": "ok", "restart": restart}

    return ElyaKernel


def install(elya):
    try:
        import ipykernel  # noqa: F401
        from jupyter_client.kernelspec import KernelSpecManager
    except ImportError:
        print("elya: this Python (%s) has no Jupyter. Install it with\n  %s -m pip install jupyterlab ipykernel\nand run `elya notebook --jupyter` again."
              % (sys.executable, sys.executable), file=sys.stderr)
        return 1
    d = tempfile.mkdtemp()
    try:
        spec = {"argv": [sys.executable, os.path.abspath(__file__), "-f", "{connection_file}"], "display_name": "Elya",
                "language": "elya", "interrupt_mode": "signal", "env": {"ELYA": elya}}
        with open(os.path.join(d, "kernel.json"), "w", encoding="utf-8") as f:
            json.dump(spec, f, indent=1)
        where = KernelSpecManager().install_kernel_spec(d, kernel_name="elya", user=True)
    finally:
        shutil.rmtree(d, ignore_errors=True)
    print("Elya is in Jupyter now (%s).\nStart `jupyter lab` and choose Elya for a new notebook." % where)
    return 0


if __name__ == "__main__":
    if len(sys.argv) > 1 and sys.argv[1] == "install":
        sys.exit(install(sys.argv[2] if len(sys.argv) > 2 else shutil.which("elya") or "elya"))
    from ipykernel.kernelapp import IPKernelApp

    IPKernelApp.launch_instance(kernel_class=kernel_class())
