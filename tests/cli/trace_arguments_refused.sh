# Misplaced trace arguments are refused before anything runs, with status 2,
# and the program's source is never overwritten (run_cli).
printf 'pub fn main() { io.println("x") }\n' > p.elya
for args in "run p.elya --record t.tr" "run --record --replay p.elya" "run --record p.elya p.elya" "run --record t.tr p.elya extra" "run --replay t.tr p.elya -- a"; do
  "$ELYA" $args > out 2> err
  echo "$args: status $? stdout $(wc -c < out | tr -d ' ') stderr-empty $([ -s err ] && echo no || echo yes)"
done
cat p.elya
ls
