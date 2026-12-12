# A hosted program has no device registers: mmio fails by name, after what
# was printed before (spec 2026-12-12-elya-bare-metal B2).
printf 'pub fn main() {\n  io.println("before")\n  io.println(int.to_string(mmio.read32(1073905664)))\n}\n' > m.elya
"$ELYA" run m.elya
echo "status $?"
"$ELYA" check m.elya
echo "status $?"
