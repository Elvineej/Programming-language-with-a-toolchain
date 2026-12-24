# What the libraries say when they stop the program (spec 2026-12-24-elya-fail).
try() { printf "import elya/$1\npub fn main() { $2 }\n" > p.elya; "$ELYA" run p.elya 2>&1; echo "status $?"; }
try bigint 'io.println(bigint.to_string(bigint.div(bigint.one(), bigint.zero())))'
try bigint 'io.println(bigint.to_string(bigint.parse("12x")))'
try bigint 'io.println(int.to_string(bigint.to_int(bigint.pow(bigint.of_int(2), 63))))'
try rational 'io.println(rational.to_string(rational.of_ints(1, 0)))'
try bigfloat 'io.println(bigfloat.to_string(bigfloat.log(bigfloat.zero(), 5)))'
try bigfloat 'io.println(bigfloat.to_string(bigfloat.parse("1.2.3")))'
try matrix 'let a = matrix.zeros(2, 3)  let b = matrix.zeros(4, 5)  let c = matrix.mul(a, b)  io.println(matrix.to_string(c))'
try matrix 'let a = matrix.zeros(2, 3)  io.println(float.to_string(matrix.det(a)))'
try matrix 'let a = matrix.zeros(2, 2)  let b = matrix.inverse(a)  io.println(matrix.to_string(b))'
try matrix 'let a = matrix.zeros(2, 2)  io.println(float.to_string(matrix.get(a, 0, 2)))'
