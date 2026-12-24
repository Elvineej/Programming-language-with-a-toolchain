# Quantum programs

`elya/quantum` has gates as an effect, so a quantum program is written like any other, with functions, loops, and `if` on what was
measured. A handler tries it on this computer, or writes it down for a real machine.

```elya
import elya/chance / {Chance}
import elya/quantum / {Quantum}

fn pair() / {Quantum} -> Bool {
  quantum.h(0)                    // qubit 0 both 0 and 1
  quantum.cx(0, 1)                // qubit 1 with it
  measure(0) == measure(1)
}
pub fn main() {
  let r = quantum.outcomes(2, pair)
  io.println(float.to_string(chance.chance_of(r, fn(same) { same })))     // 1.0
  io.println(quantum.qasm(2, pair))
}
```

- **Gates**: `x`, `y`, `z`, `h`, `s`, `t`, `rx(angle, q)`, `ry`, `rz`, `phase(angle, q)`; `cx(a, b)`, `cz`, `cphase(angle, a, b)`, `ccx(a, b, c)`, `swap`;
  `fourier(from, n)`. `measure(q)` gives a `Bool`; `number(from, n)` measures several as an `Int`.
- **`quantum.run(n, seed, body)`** is one run on `n` qubits; **`outcomes(n, body)`** is everything it can give with its chance, for the
  functions of [`elya/chance`](chance.md); **`state(n, body)`** the state it ends in, up to 26 qubits.
- **`quantum.qasm(n, body)`** is the program as OpenQASM 3, which IBM's and other makers' machines take. A program that does something else
  depending on what it measures has no such text here, and is refused.
