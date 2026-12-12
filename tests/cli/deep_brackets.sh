# Brackets nested past the parser's limit are E0102, not a crash.
{ printf 'pub fn main() -> Int { '; i=0; while [ $i -lt 5000 ]; do printf '('; i=$((i+1)); done; printf '1'; i=0; while [ $i -lt 5000 ]; do printf ')'; i=$((i+1)); done; printf ' }\n'; } > deep.elya
"$ELYA" check deep.elya > out 2> err
echo "status $?"
grep -c "E0102" err
