# Output written before a run-time failure is kept; the status is 1.
printf 'fn boom(n: Int) -> Int { 10 / n }\npub fn main() {\n  io.println("kept")\n  io.println(int.to_string(boom(0)))\n}\n' > r.elya
"$ELYA" run r.elya 2> err
echo "status $?"
grep -c "division by zero" err
