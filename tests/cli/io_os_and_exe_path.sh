# io.os names the platform; io.exe_path names the running program, a file.
cat > main.elya <<'P'
pub fn main() {
  let os = io.os()
  io.println(if os == "linux" || os == "windows" || os == "macos" { "a known platform" } else { "unknown: " <> os })
  io.println(if io.file_exists(io.exe_path()) { "exe_path is a file" } else { "exe_path is not a file" })
}
P
"$ELYA" run main.elya
echo "status $?"
