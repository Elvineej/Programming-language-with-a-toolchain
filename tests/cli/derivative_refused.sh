# What has no derivative is refused, by name (spec 2026-12-24-elya-derivatives).
try() { printf '%b\n' "$1" > p.elya; "$ELYA" build p.elya -o p; echo "status $?"; }
try 'fn f(x: Float) / {IO} -> Float { io.println("hi")\n x }\npub fn main() -> Float { float.derivative(f, 1.0) }'
try 'fn g(f: fn(Float) -> Float) -> Float { float.derivative(f, 1.0) }\npub fn main() -> Float { g(fn(x: Float) { x *. x }) }'
try 'fn f(x: Float) -> Float { float.of_bits(float.to_bits(x)) }\npub fn main() -> Float { float.derivative(f, 1.0) }'
try 'fn f(x: Float) -> Float { float32.to_float(float32.of_float(x)) }\npub fn main() -> Float { float.derivative(f, 1.0) }'
try 'type P { P(Float) }\nfn f(x: Float) -> Float { if P(x) == P(1.0) { x } else { 0.0 } }\npub fn main() -> Float { float.derivative(f, 1.0) }'
