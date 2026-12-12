// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
use std::process::ExitCode;

/// Reads the program's imports from disk: module `a/b` is the file `a/b.elya` in
/// the program's directory (spec 2026-10-23-elya-modules-part-1 D1, D7).
fn files(program: &str) -> impl FnMut(&str) -> Option<(String, String)> {
    let dir = std::path::Path::new(program)
        .parent()
        .map(std::path::Path::to_path_buf)
        .unwrap_or_default();
    move |module: &str| {
        let file = dir.join(format!("{module}.elya"));
        std::fs::read_to_string(&file)
            .ok()
            .map(|text| (file.display().to_string(), text))
    }
}

/// The compiler's stack: 1 GiB, reserved rather than committed, as native
/// programs run on (`elya_start`). The front end and every Core pass recurse on
/// the host stack -- down an expression (bounded by E0102 at 1024 levels) and
/// down a block's chain of statements (not bounded): an 8 MiB main thread
/// overflowed a debug `elya build` at about 700 statements (spec
/// 2026-10-24-elya-diagnostics-at-the-edges D5).
const COMPILER_STACK: usize = 1 << 30;

fn main() -> ExitCode {
    // `elya run ... -- <args>`: what follows the first `--` is the program's
    // (spec 2026-11-14-elya-files-and-arguments D4), never a flag of ours, and
    // kept as the operating system gave it: like a native binary, the program
    // fails by name only when it reads one that is not UTF-8 (the review's
    // finding; `std::env::args` would panic). `elya`'s own must be UTF-8.
    let raw: Vec<std::ffi::OsString> = std::env::args_os().collect();
    let (ours, program) = match raw.iter().position(|a| a == "--") {
        Some(i) if raw.get(1).is_some_and(|a| a == "run") => {
            (&raw[..i], Some(raw[i + 1..].to_vec()))
        }
        _ => (&raw[..], None),
    };
    let mut args: Vec<String> = Vec::new();
    for (i, a) in ours.iter().enumerate() {
        match a.to_str() {
            Some(a) => args.push(a.to_string()),
            None => {
                eprintln!("error: argument {i} is not UTF-8: {}", a.to_string_lossy());
                return ExitCode::from(2);
            }
        }
    }
    let shared = std::sync::Arc::new((args, program));
    let for_thread = std::sync::Arc::clone(&shared);
    let worker = std::thread::Builder::new()
        .name("elya".to_string())
        .stack_size(COMPILER_STACK)
        .spawn(move || dispatch(&for_thread.0, for_thread.1.clone()));
    match worker {
        Ok(handle) => match handle.join() {
            Ok(code) => code,
            // A compiler panic keeps its exit status (101): the panic message was
            // printed on the thread; re-raise it here.
            Err(panic) => std::panic::resume_unwind(panic),
        },
        // No room for the stack (a limit on address space): compile on the main
        // thread, as before D5, rather than refuse (the review's F3).
        Err(_) => dispatch(&shared.0, shared.1.clone()),
    }
}

/// The full usage (2026-11-28; ChatGPT's text, checked here): `elya help` and
/// `elya --help` print it on stdout with status 0, a wrong command on stderr
/// with status 2, so the two cannot drift.
fn usage() -> &'static str {
    concat!(
        "usage: elya <command> [options]\n",
        "\n",
        "Commands:\n",
        "  elya run <file.elya> [-- <args>...]                  Run a program with the evaluator.\n",
        "  elya run --value <file.elya> [-- <args>...]          Run a program and print main's value.\n",
        "  elya run --record <trace> <file.elya> [-- <args>...] Run and record the host's answers.\n",
        "  elya run --replay <trace> <file.elya>                Replay a recorded run from its trace.\n",
        "  elya check <file.elya>                               Check a program without running it.\n",
        "  elya build <file.elya> [-o <out>] [--target host|cortex-m3|riscv32]\n",
        "                                                       Compile and link a program (needs codegen).\n",
        "  elya parse --dump <file.elya>                        Print the syntax tree and diagnostics.\n",
        "  elya parse --dump-full <file.elya>                   The same, each diagnostic's labels and helps too.\n",
        "  elya check --dump <file.elya>                        Print the schemes, every node's type, diagnostics.\n",
        "  elya check --dump-full <file.elya>                   The same, each diagnostic's labels and helps too.\n",
        "  elya resolve --dump <file.elya>                      Print the merged, resolved program.\n",
        "  elya resolve --dump-full <file.elya>                 The same, each diagnostic's labels and helps too.\n",
        "  elya exhaust --dump <file.elya>                      Print the exhaustiveness diagnostics.\n",
        "  elya exhaust --dump-full <file.elya>                 The same, each diagnostic's labels and helps too.\n",
        "  elya affine --dump <file.elya>                       Print the affine analysis's facts.\n",
        "  elya core --dump <file.elya>                         Print the typed Core.\n",
        "  elya --version                                       Print the version, copyright and license.\n",
        "  elya help, elya --help                               Print this text.\n",
        "\n",
        "Options:\n",
        "  -- <args>...         The program's arguments (a live run only).\n",
        "  -o <out>             The built program's path.\n",
        "  --target host        Build for this machine (the default).\n",
        "  --target cortex-m3   Build a Cortex-M3 ELF (needs the boards feature).\n",
        "  --target riscv32     Build a 32-bit RISC-V ELF (needs the boards feature).\n",
    )
}

/// `args` are `elya`'s own; `program`, what followed `--` after `run`.
fn dispatch(args: &[String], program: Option<Vec<std::ffi::OsString>>) -> ExitCode {
    let host = elya::eval::Host {
        args: program.clone().unwrap_or_default(),
        stdin: None,
    };
    match args.get(1).map(String::as_str) {
        Some("help" | "--help") if args.len() == 2 => {
            print!("{}", usage());
            ExitCode::SUCCESS
        }
        // The watermark (runtime.c's `elya_watermark` is the built program's).
        Some("--version") if args.len() == 2 => {
            println!(
                "elya {}\nCopyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).\nLicensed under the PolyForm Strict License 1.0.0.",
                env!("CARGO_PKG_VERSION")
            );
            ExitCode::SUCCESS
        }
        Some("run")
            if matches!(
                args.get(2).map(String::as_str),
                Some("--record" | "--replay")
            ) =>
        {
            if args[2] == "--replay" && program.is_some() {
                eprintln!("error: a replay's arguments are its trace's: `--` and what follows it are for a live run");
                eprintln!("usage: elya run --replay <trace> <file.elya>");
                return ExitCode::from(2);
            }
            trace_cmd(args, host)
        }
        Some("run") if args.get(2).map(String::as_str) == Some("--value") => value_cmd(args, host),
        Some("run") if args.len() > 3 => {
            eprintln!("usage: elya run <file.elya> [-- <args>...]  (flags go before the program: elya run --record <trace> <file.elya>)");
            ExitCode::from(2)
        }
        Some("run") => cmd(args, Some(host)),
        Some("check") if args.get(2).map(String::as_str) == Some("--dump") => {
            check_dump_cmd(args, false)
        }
        Some("check") if args.get(2).map(String::as_str) == Some("--dump-full") => {
            check_dump_cmd(args, true)
        }
        Some("check") => cmd(args, None),
        Some("parse") if args.get(2).map(String::as_str) == Some("--dump") => {
            parse_dump_cmd(args, false)
        }
        Some("parse") if args.get(2).map(String::as_str) == Some("--dump-full") => {
            parse_dump_cmd(args, true)
        }
        Some("core") if args.get(2).map(String::as_str) == Some("--dump") => core_dump_cmd(args),
        Some("resolve") if args.get(2).map(String::as_str) == Some("--dump") => {
            resolve_dump_cmd(args, false)
        }
        Some("resolve") if args.get(2).map(String::as_str) == Some("--dump-full") => {
            resolve_dump_cmd(args, true)
        }
        Some(pass @ ("exhaust" | "affine"))
            if args.get(2).map(String::as_str) == Some("--dump") =>
        {
            pass_dump_cmd(pass, args, false)
        }
        Some("exhaust") if args.get(2).map(String::as_str) == Some("--dump-full") => {
            pass_dump_cmd("exhaust", args, true)
        }
        #[cfg(feature = "codegen")]
        Some("build") => build_cmd(args),
        _ => {
            eprint!("{}", usage());
            ExitCode::from(2)
        }
    }
}

/// `elya parse --dump <file>`: the parser's tree and diagnostics as text
/// (`elya::ast_dump`, spec 2026-11-15-elya-parser-in-elya D2), what the
/// parser in Elya prints. Exit 1 when the file has a parse error.
fn parse_dump_cmd(args: &[String], full: bool) -> ExitCode {
    let Some(path) = args.get(3) else {
        let flag = if full { "--dump-full" } else { "--dump" };
        eprintln!("usage: elya parse {flag} <file.elya>");
        return ExitCode::from(2);
    };
    let text = match std::fs::read_to_string(path) {
        Ok(t) => t,
        Err(e) => {
            eprintln!("error: cannot read {path}: {e}");
            return ExitCode::from(2);
        }
    };
    let (module, diags) = elya::parse::parse_module(&elya::Session::new(), &text);
    print!("{}", elya::ast_dump::dump(&module, &text));
    if full {
        print!("{}", elya::ast_dump::dump_diagnostics_full(&diags));
    } else {
        print!("{}", elya::ast_dump::dump_diagnostics(&diags));
    }
    if diags.is_empty() {
        ExitCode::SUCCESS
    } else {
        ExitCode::from(1)
    }
}

/// `elya resolve --dump <file>`: the program its modules merge into and the
/// diagnostics of loading and resolving it (`elya::resolved`, spec
/// 2026-11-15-elya-resolution-in-elya D1), what the resolver in Elya prints.
/// Exit 1 when there is an error.
fn resolve_dump_cmd(args: &[String], full: bool) -> ExitCode {
    let Some(path) = args.get(3) else {
        let flag = if full { "--dump-full" } else { "--dump" };
        eprintln!("usage: elya resolve {flag} <file.elya>");
        return ExitCode::from(2);
    };
    let text = match std::fs::read_to_string(path) {
        Ok(t) => t,
        Err(e) => {
            eprintln!("error: cannot read {path}: {e}");
            return ExitCode::from(2);
        }
    };
    let (program, diags) = elya::resolved(&elya::Session::new(), path, &text, &mut files(path));
    let merged = elya::merged_text(&program.sources);
    print!("{}", elya::ast_dump::dump(&program.module, &merged));
    if full {
        print!("{}", elya::ast_dump::dump_diagnostics_full(&diags));
    } else {
        print!("{}", elya::ast_dump::dump_diagnostics(&diags));
    }
    if diags
        .iter()
        .any(|d| d.severity == elya::diag::Severity::Error)
    {
        ExitCode::from(1)
    } else {
        ExitCode::SUCCESS
    }
}

/// `elya exhaust --dump <file>` and `elya affine --dump <file>` (spec
/// 2026-11-15-elya-checker-in-elya D2): a checker pass that reads only the
/// syntax, run on the resolved program; when loading or resolving it failed,
/// those diagnostics alone. Exit 1 when there is an error.
fn pass_dump_cmd(pass: &str, args: &[String], full: bool) -> ExitCode {
    let Some(path) = args.get(3) else {
        let flag = if full { "--dump-full" } else { "--dump" };
        eprintln!("usage: elya {pass} {flag} <file.elya>");
        return ExitCode::from(2);
    };
    let text = match std::fs::read_to_string(path) {
        Ok(t) => t,
        Err(e) => {
            eprintln!("error: cannot read {path}: {e}");
            return ExitCode::from(2);
        }
    };
    let (program, diags) = elya::resolved(&elya::Session::new(), path, &text, &mut files(path));
    let is_error = |d: &elya::diag::Diagnostic| d.severity == elya::diag::Severity::Error;
    let dump = |ds: &[elya::diag::Diagnostic]| {
        if full {
            elya::ast_dump::dump_diagnostics_full(ds)
        } else {
            elya::ast_dump::dump_diagnostics(ds)
        }
    };
    if diags.iter().any(is_error) {
        print!("{}", dump(&diags));
        return ExitCode::from(1);
    }
    if pass == "exhaust" {
        let found = elya::exhaust::check(&program.module);
        print!("{}", dump(&found));
        if found.iter().any(is_error) {
            return ExitCode::from(1);
        }
    } else {
        print!(
            "{}",
            elya::check_dump::affine_facts(&elya::affine::analyze(&program.module))
        );
    }
    ExitCode::SUCCESS
}

/// `elya check --dump <file>`: the checker's verdict as text (`elya::check_dump`):
/// schemes, every node's type, diagnostics. Exit 1 when the program has an error.
/// `elya core --dump <file>`: the typed Core a program that checks lowers to,
/// `core::pretty_typed` (spec 2026-11-27-elya-backend-in-elya D3), what Core
/// in Elya prints. A program that does not check prints its diagnostics and
/// exits 1; one Core refuses prints the refusal and exits 1.
fn core_dump_cmd(args: &[String]) -> ExitCode {
    let Some(path) = args.get(3) else {
        eprintln!("usage: elya core --dump <file.elya>");
        return ExitCode::from(2);
    };
    let text = match std::fs::read_to_string(path) {
        Ok(t) => t,
        Err(e) => {
            eprintln!("error: cannot read {path}: {e}");
            return ExitCode::from(2);
        }
    };
    let (module, diags, _) = elya::front_end_with(path, &text, &mut files(path));
    let errors: Vec<_> = diags
        .iter()
        .filter(|d| d.severity == elya::diag::Severity::Error)
        .cloned()
        .collect();
    if !errors.is_empty() {
        print!("{}", elya::ast_dump::dump_diagnostics(&errors));
        return ExitCode::from(1);
    }
    let (_, table) = elya::types::infer_typed_table(&elya::Session::new(), &module);
    match elya::core::lower_module(&module, &table) {
        Ok(core) => {
            println!(
                "{}",
                elya::core::pretty_typed(&core, &mut elya::types::TyPrinter::new())
            );
            ExitCode::SUCCESS
        }
        Err(e) => {
            println!("refused {e:?}");
            ExitCode::from(1)
        }
    }
}

fn check_dump_cmd(args: &[String], full: bool) -> ExitCode {
    let Some(path) = args.get(3) else {
        let flag = if full { "--dump-full" } else { "--dump" };
        eprintln!("usage: elya check {flag} <file.elya>");
        return ExitCode::from(2);
    };
    let text = match std::fs::read_to_string(path) {
        Ok(t) => t,
        Err(e) => {
            eprintln!("error: cannot read {path}: {e}");
            return ExitCode::from(2);
        }
    };
    let (module, diags, _) = elya::front_end_with(path, &text, &mut files(path));
    // Errors before the checker (parsing, names, modules: every code outside
    // the checker's E04xx) are printed alone: there is no verdict to dump.
    let before: Vec<_> = diags
        .iter()
        .filter(|d| d.severity == elya::diag::Severity::Error && !d.code.starts_with("E04"))
        .cloned()
        .collect();
    if !before.is_empty() {
        print!(
            "{}",
            if full {
                elya::ast_dump::dump_diagnostics_full(&before)
            } else {
                elya::ast_dump::dump_diagnostics(&before)
            }
        );
        return ExitCode::from(1);
    }
    print!("{}", elya::check_dump::dump_with(&module, full));
    if diags
        .iter()
        .any(|d| d.severity == elya::diag::Severity::Error)
    {
        ExitCode::from(1)
    } else {
        ExitCode::SUCCESS
    }
}

/// `elya check <file>` (`host` None) or `elya run <file>`, its program given
/// `host`'s arguments.
fn cmd(args: &[String], host: Option<elya::eval::Host>) -> ExitCode {
    let Some(path) = args.get(2) else {
        eprintln!("error: missing file path");
        return ExitCode::from(2);
    };
    let text = match std::fs::read_to_string(path) {
        Ok(t) => t,
        Err(e) => {
            eprintln!("error: cannot read {path}: {e}");
            return ExitCode::from(2);
        }
    };
    if let Some(host) = host {
        // D1: the output a failing run produced is printed before its error.
        let o = elya::run_source_outcome_host(path, &text, &mut files(path), host);
        print!("{}", o.output);
        eprint!("{}", o.errors);
        if let Some(status) = o.status {
            return ExitCode::from(status as u8);
        }
        match o.error {
            None => {
                surface_warnings(path, &text);
                ExitCode::SUCCESS
            }
            Some(diags) => {
                eprint!("{diags}");
                ExitCode::FAILURE
            }
        }
    } else {
        match elya::check_source_with(path, &text, &mut files(path)) {
            Ok(()) => {
                surface_warnings(path, &text);
                println!("ok");
                ExitCode::SUCCESS
            }
            Err(diags) => {
                eprint!("{diags}");
                ExitCode::FAILURE
            }
        }
    }
}

/// `elya run --value <file.elya>` (spec 2026-10-16-elya-differential-sweep,
/// D2): `elya run`, then main's value as the native shim prints it, so an
/// evaluator run and a native run compare byte for byte.
fn value_cmd(args: &[String], host: elya::eval::Host) -> ExitCode {
    let (Some(path), None) = (args.get(3), args.get(4)) else {
        eprintln!("usage: elya run --value <file.elya> [-- <args>...]");
        return ExitCode::from(2);
    };
    let text = match std::fs::read_to_string(path) {
        Ok(t) => t,
        Err(e) => {
            eprintln!("error: cannot read {path}: {e}");
            return ExitCode::from(2);
        }
    };
    let o = elya::run_source_outcome_host(path, &text, &mut files(path), host);
    print!("{}", o.output);
    eprint!("{}", o.errors);
    if let Some(status) = o.status {
        return ExitCode::from(status as u8);
    }
    if let Some(diags) = o.error {
        eprint!("{diags}");
        return ExitCode::FAILURE;
    }
    surface_warnings(path, &text);
    match o.line {
        Some(Ok(line)) => {
            print!("{}", elya::with_line("", &line));
            ExitCode::SUCCESS
        }
        Some(Err(why)) => {
            eprintln!("error: {why}");
            ExitCode::FAILURE
        }
        None => ExitCode::FAILURE,
    }
}

/// On a successful compile, render any non-fatal warnings (e.g. `E0426`,
/// `E0431`) to stderr so the lint still reaches the user.
fn surface_warnings(path: &str, text: &str) {
    if let Some(warns) = elya::warnings_with(path, text, &mut files(path)) {
        eprint!("{warns}");
    }
}

/// `elya build <file.elya> [-o <out>] [--target <machine>]` (Slice 5b-1 §7;
/// spec 2026-11-14-elya-build-target): the front end runs exactly as `elya
/// check` — same diagnostics, same warning surfacing — and only then does the
/// program go to Core, to an object, and through the link. Default output is
/// the input stem plus the platform exe suffix, or `.elf` for a board.
#[cfg(feature = "codegen")]
fn build_cmd(args: &[String]) -> ExitCode {
    const USAGE: &str =
        "usage: elya build <file.elya> [-o <out>] [--target host|cortex-m3|riscv32]";
    let mut path: Option<&String> = None;
    let mut out_path: Option<std::path::PathBuf> = None;
    let mut target: Option<&str> = None;
    let mut rest = args.iter().skip(2);
    while let Some(a) = rest.next() {
        match a.as_str() {
            "-o" if out_path.is_none() => match rest.next() {
                Some(o) => out_path = Some(std::path::PathBuf::from(o)),
                None => {
                    eprintln!("{USAGE}");
                    return ExitCode::from(2);
                }
            },
            "--target" if target.is_none() => match rest.next() {
                Some(t) => target = Some(t),
                None => {
                    eprintln!("{USAGE}");
                    return ExitCode::from(2);
                }
            },
            _ if path.is_none() && !a.starts_with('-') => path = Some(a),
            _ => {
                eprintln!("{USAGE}");
                return ExitCode::from(2);
            }
        }
    }
    let Some(path) = path else {
        eprintln!("error: missing file path");
        return ExitCode::from(2);
    };
    // The machine is settled before anything is read: a board this compiler
    // cannot build for is a usage error, not a late link failure.
    let board = match target {
        None | Some("host") => None,
        Some(name) => match elya_codegen::Board::named(name) {
            Some(b) if elya_codegen::BOARDS => Some(b),
            Some(_) => {
                eprintln!(
                    "error: `--target {name}` needs an elya built with the boards feature \
                     (cargo build -p elya-cli --features boards)"
                );
                return ExitCode::from(2);
            }
            None => {
                let names: Vec<&str> = elya_codegen::Board::ALL.iter().map(|b| b.name()).collect();
                eprintln!(
                    "error: unknown target `{name}`: the targets are host, {}",
                    names.join(", ")
                );
                return ExitCode::from(2);
            }
        },
    };
    let text = match std::fs::read_to_string(path) {
        Ok(t) => t,
        Err(e) => {
            eprintln!("error: cannot read {path}: {e}");
            return ExitCode::from(2);
        }
    };

    // Front end first: a program that does not `check` never reaches codegen.
    if let Err(diags) = elya::check_source_with(path, &text, &mut files(path)) {
        eprint!("{diags}");
        return ExitCode::FAILURE;
    }
    surface_warnings(path, &text);

    // The check has passed, so loading and inference cannot fail here; the
    // backend needs the merged module and the typed table, which the convenience
    // API does not return.
    let session = elya::Session::new();
    let (module, _, _) = elya::front_end_with(path, &text, &mut files(path));
    let (diags, table) = elya::types::infer_typed_table(&session, &module);
    // Warnings (E0426, E0431) are expected here: `check_source` passed them
    // through (the 2026-10-16 sweep found this asserting no diagnostics at all).
    debug_assert!(
        diags
            .iter()
            .all(|d| d.severity != elya::diag::Severity::Error),
        "check_source passed but inference errored: {diags:?}"
    );
    let core = match elya::core::lower_module(&module, &table) {
        Ok(c) => c,
        Err(e) => {
            eprintln!("error: core lowering failed: {e:?}");
            return ExitCode::FAILURE;
        }
    };

    let exe = out_path.unwrap_or_else(|| {
        let ext = if board.is_some() {
            "elf"
        } else {
            std::env::consts::EXE_EXTENSION
        };
        std::path::PathBuf::from(path).with_extension(ext)
    });
    let obj = std::env::temp_dir().join(format!(
        "elya-build-{}-{}.o",
        std::process::id(),
        exe.file_stem().and_then(|s| s.to_str()).unwrap_or("out")
    ));
    let compiled = match board {
        None => elya_codegen::compile_module(&core, &obj),
        Some(b) => elya_codegen::compile_module_for(
            &core,
            &obj,
            elya_codegen::Optimise::Speed,
            &b.machine(),
        ),
    };
    if let Err(e) = compiled {
        eprintln!("error: {e}");
        return ExitCode::FAILURE;
    }
    let linked = match board {
        None => elya_codegen::link(&obj, &exe),
        Some(b) => elya_codegen::link_for(&obj, &exe, b),
    };
    let _ = std::fs::remove_file(&obj);
    if let Err(e) = linked {
        eprintln!("error: {e}");
        return ExitCode::FAILURE;
    }
    println!("built {}", exe.display());
    ExitCode::SUCCESS
}

/// `elya run --record <trace> <file.elya>` and `elya run --replay <trace>
/// <file.elya>` (spec 2026-10-16-elya-cli-record-replay): the trace is the
/// host's answers; a replay reproduces the run or stops by name.
fn trace_cmd(args: &[String], host: elya::eval::Host) -> ExitCode {
    // Exactly `run <flag> <trace> <file.elya>`: a flag after the program, an
    // extra argument, or a trace path that is a flag or the program itself
    // is a usage error (the record-replay review's findings).
    let (Some(flag), Some(trace), Some(path), None) =
        (args.get(2), args.get(3), args.get(4), args.get(5))
    else {
        eprintln!("usage: elya run --record|--replay <trace> <file.elya>");
        return ExitCode::from(2);
    };
    if trace.starts_with("--") || trace == path {
        eprintln!("error: `{trace}` is not a trace path (it is a flag or the program)");
        eprintln!("usage: elya run --record|--replay <trace> <file.elya>");
        return ExitCode::from(2);
    }
    let text = match std::fs::read_to_string(path) {
        Ok(t) => t,
        Err(e) => {
            eprintln!("error: cannot read {path}: {e}");
            return ExitCode::from(2);
        }
    };
    // Spec 2026-10-23-elya-traced-run-output D1: the program's output on stdout,
    // failing or not, then the error on stderr, as `elya run` and a native binary.
    let o = if flag == "--record" {
        let (log, o) = elya::record_source_host(path, &text, &mut files(path), host);
        // Written even when the run fails: that run is the one to replay.
        if let Some(log) = log {
            if let Err(e) = std::fs::write(trace, log) {
                eprintln!("error: cannot write {trace}: {e}");
                return ExitCode::from(2);
            }
        }
        o
    } else {
        match std::fs::read_to_string(trace) {
            Ok(log) => elya::replay_source_with(path, &text, &log, &mut files(path)),
            Err(e) => {
                eprintln!("error: cannot read {trace}: {e}");
                return ExitCode::from(2);
            }
        }
    };
    print!("{}", o.output);
    eprint!("{}", o.errors);
    if let Some(status) = o.status {
        return ExitCode::from(status as u8);
    }
    match o.error {
        None => {
            surface_warnings(path, &text);
            ExitCode::SUCCESS
        }
        Some(diags) => {
            eprint!("{diags}");
            ExitCode::FAILURE
        }
    }
}
