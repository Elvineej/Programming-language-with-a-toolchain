# --version names the author and the license; help is on stdout with 0; a
# wrong command prints the usage on stderr with 2.
"$ELYA" --version | sed -n '2,3p'
echo "status $?"
"$ELYA" help > out 2> err
echo "help: status $? stdout-empty $([ -s out ] && echo no || echo yes) stderr $(wc -c < err | tr -d ' ')"
grep -c "build" out
"$ELYA" frobnicate > out 2> err
echo "wrong: status $? stdout $(wc -c < out | tr -d ' ') stderr-empty $([ -s err ] && echo no || echo yes)"
