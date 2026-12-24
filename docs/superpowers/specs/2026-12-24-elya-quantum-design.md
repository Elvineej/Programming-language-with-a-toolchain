# Quantum programs (design)

Date: 2026-12-24. Status: done (phase 7).

- **Q1.** `effect multi Quantum { gate(Gate); measure(Int) -> Bool }`; the named gates are functions that perform `gate`.
- **Q2, trying**: 2^n pairs of numbers, a gate one `array.build` for each half, so on every core. `run` measures by a seed; `outcomes` resumes a
  measurement both ways, each with its chance.
- **Q3, `qasm`** writes the gates down. It runs the program with every measurement 0 and again with every one 1: where the texts differ, the program depends on
  what it measures and is refused.

Checked against Qiskit: 141 random gates on 5 qubits, through the text: the states differ by 1e-15. Golden `quantum_circuits`: a state sent on, Grover's search.
