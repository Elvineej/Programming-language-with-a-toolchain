# Long-Running Commands (Windows / PowerShell)

Elya is built and tested with Elya alone (no Rust since December 2026). The
long commands are the bootstrap (three builds of the compiler, a minute or
two each) and the golden run (about 1,900 programs, tens of minutes). Cline
executes every command in one terminal and waits for the prompt to come back;
a command that does not return quickly hangs that terminal and forces the
user to click **"Proceed While Running"** by hand.

**The rule: every command you execute must return to the prompt within a few seconds.**
Long work runs detached, writes to a log, and is inspected on a later turn.

## Hard rules

- **Never use `Start-Sleep`, `timeout`, `pause`, `Wait-Process`, `-Wait`, `.WaitForExit()`,
  or any other blocking wait to pass time while another process finishes.** Check the log
  on a later turn instead.
- Run the long commands detached, through Git Bash, each with its own log:

```powershell
Start-Process -NoNewWindow -FilePath "bash" `
  -ArgumentList "-lc", "sh scripts/bootstrap.sh `"$env:LOCALAPPDATA/elya`" out > bootstrap.log 2>&1" `
  -RedirectStandardOutput NUL
Start-Process -NoNewWindow -FilePath "bash" `
  -ArgumentList "-lc", "sh scripts/golden.sh out/elya/bin/elya.exe > golden.log 2>&1" `
  -RedirectStandardOutput NUL
```

- Read a log with `Get-Content bootstrap.log -Tail 20`; it is done when its last line
  says so (`bootstrap: the fixed point holds`, `golden: N agree, 0 differ`).

## What is the gate

CI (`.github/workflows/release.yml`) is the gate: on Linux and Windows it bootstraps
from the latest release, then runs `scripts/golden.sh`, `scripts/cli.sh`,
`scripts/scale.sh`, `scripts/boards.sh` and `scripts/wasm.sh` with the result. A
branch reaches `main` only when that workflow passes.
