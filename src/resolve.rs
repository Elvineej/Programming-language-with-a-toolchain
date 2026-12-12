// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
//! Name resolution: checks that every reference resolves to a param, a
//! local `let`, a top-level function, or a known builtin.

use crate::ast::*;
use crate::diag::Diagnostic;
use crate::span::{Span, Spanned};
use crate::Session;
use std::collections::{HashMap, HashSet};

/// The `int.*` builtins of two `Int`s (spec 2026-10-17-elya-unary-and-wrapping
/// D2): wrapping arithmetic and bit operations. Their full names are `int.` and
/// these.
pub const INT_BINARY_BUILTINS: &[&str] = &[
    "wrapping_add",
    "wrapping_sub",
    "wrapping_mul",
    "and",
    "or",
    "xor",
    "shl",
    "shr",
    "ushr",
];

/// The `float.*` conversions (spec 2026-10-24-elya-float-part-2 D3, D4):
/// `of_int : fn(Int) -> Float`, `truncate` and `round : fn(Float) -> Int`.
pub const FLOAT_CONVERSIONS: &[&str] = &[
    "of_int", "truncate", "round", "parse", "to_bits", "of_bits", "sqrt",
];

/// The `string.*` builtins (spec 2026-10-24-elya-trace-text D1): a string by
/// byte. `length : fn(String) -> Int`, `byte_at : fn(String, Int) -> Int`,
/// `slice : fn(String, Int, Int) -> String`, all pure.
pub const STRING_BUILTINS: &[&str] = &["length", "byte_at", "slice"];

/// `buffer.*` (spec 2026-11-14-elya-buffer D2): `new : fn() -> Buffer`,
/// `push : fn(Buffer, String) -> Buffer`, `finish : fn(Buffer) -> String`.
pub const BUFFER_BUILTINS: &[&str] = &["new", "push", "finish", "length"];

/// `array.*` (spec 2026-11-14-elya-arrays-and-borrowing D2): `new : fn() ->
/// Array(a)`, `push : fn(Array(a), a) -> Array(a)`, `set : fn(Array(a), Int,
/// a) -> Array(a)`, `get : fn(borrow Array(a), Int) -> a`, `length :
/// fn(borrow Array(a)) -> Int`.
pub const ARRAY_BUILTINS: &[&str] = &["new", "push", "set", "get", "length"];

/// The host's `io.*` builtins besides `println` (spec
/// 2026-11-14-elya-files-and-arguments D1), each performing `IO`:
/// `read_file : fn(String) -> String`, `file_exists : fn(String) -> Bool`,
/// `write_file : fn(String, String) -> Unit`, `read_stdin : fn() -> String`,
/// `arg_count : fn() -> Int`, `arg : fn(Int) -> String`; and `run :
/// fn(String) -> Int` (spec 2026-11-27-elya-the-switch D1).
pub const IO_BUILTINS: &[&str] = &[
    "read_file",
    "file_exists",
    "write_file",
    "read_stdin",
    "arg_count",
    "arg",
    "run",
    "exit",
    "os",
    "exe_path",
    "set_env",
    "remove_file",
];

/// How many arguments a builtin takes (every name in [`builtins`]).
pub fn builtin_arity(full: &str) -> usize {
    match full {
        "time.now_ms" | "io.read_stdin" | "io.arg_count" | "io.os" | "io.exe_path"
        | "buffer.new" | "array.new" => 0,
        "op.encode" | "op.decode" | "string.byte_at" | "io.write_file" | "io.set_env"
        | "mmio.write8" | "mmio.write16" | "mmio.write32" | "buffer.push" | "array.push"
        | "array.get" => 2,
        "string.slice" | "array.set" => 3,
        f if f
            .strip_prefix("int.")
            .is_some_and(|n| INT_BINARY_BUILTINS.contains(&n)) =>
        {
            2
        }
        _ => 1,
    }
}

pub fn builtins() -> &'static [&'static str] {
    &[
        "io.println",
        // Standard error (spec 2026-12-12-elya-stderr E1).
        "io.eprintln",
        // Files, standard input and arguments (2026-11-14, spec
        // 2026-11-14-elya-files-and-arguments D1).
        "io.read_file",
        "io.file_exists",
        "io.write_file",
        "io.read_stdin",
        "io.arg_count",
        "io.arg",
        // Running a program (2026-11-27, spec 2026-11-27-elya-the-switch D1).
        "io.run",
        // Ending with a status (2026-11-28, spec 2026-11-28-elya-io-exit D1).
        "io.exit",
        // The platform (2026-11-28, spec 2026-11-28-elya-io-os D1).
        "io.os",
        // The running executable (2026-12-11, spec 2026-12-11-elya-the-seed E1).
        "io.exe_path",
        // An environment variable for the programs `io.run` starts (spec
        // 2026-12-12-elya-driver-parity P2).
        "io.set_env",
        // A file removed (spec 2026-12-12-elya-cli-tests C3).
        "io.remove_file",
        // A linear text buffer (spec 2026-11-14-elya-buffer D2).
        "buffer.new",
        "buffer.push",
        "buffer.finish",
        "buffer.length",
        // A linear array (spec 2026-11-14-elya-arrays-and-borrowing D2).
        "array.new",
        "array.push",
        "array.set",
        "array.get",
        "array.length",
        "int.to_string",
        // A float's literal text (2026-10-23, spec 2026-10-23-elya-float-natively D5).
        "float.to_string",
        // Conversions (2026-10-24, spec 2026-10-24-elya-float-part-2 D3, D4).
        "float.of_int",
        "float.truncate",
        "float.round",
        // A float's text and bits (2026-11-28, spec 2026-11-28-elya-float-in-elya D1).
        "float.parse",
        "float.to_bits",
        "float.of_bits",
        // The square root, correctly rounded (spec 2026-12-12-elya-float-sqrt).
        "float.sqrt",
        // A string by byte (2026-10-30, spec 2026-10-24-elya-trace-text D1).
        "string.length",
        "string.byte_at",
        "string.slice",
        // Explicit wrapping and bit arithmetic (2026-10-17, spec
        // 2026-10-17-elya-unary-and-wrapping D2).
        "int.wrapping_add",
        "int.wrapping_sub",
        "int.wrapping_mul",
        "int.and",
        "int.or",
        "int.xor",
        "int.shl",
        "int.shr",
        "int.ushr",
        "time.now_ms",
        "time.sleep_ms",
        // Device registers on a board (spec 2026-12-12-elya-bare-metal B2).
        "mmio.read8",
        "mmio.read16",
        "mmio.read32",
        "mmio.write8",
        "mmio.write16",
        "mmio.write32",
        // Interrupts on a board, by polling (spec 2026-12-12-elya-bare-metal B4).
        "irq.enable",
        "irq.disable",
        "irq.pending",
        // On an operation `o` of a `with any` clause (2026-10-16).
        "op.name",
        "op.show",
        "op.perform",
        "op.encode",
        "op.decode",
    ]
}

pub fn check(_session: &Session, module: &Module) -> Vec<Diagnostic> {
    walk(module).0
}

/// Slice 5c-2: the spans of call-site CALLEES that name an operation but are
/// bound by a LOCAL (let, parameter, lambda or clause parameter, match binder)
/// in scope -- calls of the local, not performs. Computed by the same scope
/// walk that decides E0200, so Core lowering cannot disagree with `check`.
/// (Inference and the evaluator consult their own environments, which under
/// E0205 can only hold such a name as a local.)
pub fn locally_shadowed_op_calls(module: &Module) -> HashSet<Span> {
    walk(module).1
}

fn walk(module: &Module) -> (Vec<Diagnostic>, HashSet<Span>) {
    let mut fn_names: HashSet<String> = HashSet::new();
    let mut op_names: HashSet<String> = HashSet::new();
    let mut ctor_names: HashSet<String> = HashSet::new();
    // Slice 5c-1: op name -> its ONE declaring effect. A perform cannot be
    // qualified, and every op index downstream (`Infer.ops`, the evaluator's
    // `op_table`, `ast::op_effects`) is keyed by op name, so a second
    // declaration is E0202 rather than a silent overwrite.
    let mut op_effect: HashMap<String, String> = HashMap::new();
    // Where each operation was first declared (D2 of the diagnostics spec).
    let mut op_span: HashMap<String, crate::span::Span> = HashMap::new();
    let mut op_arity: HashMap<String, usize> = HashMap::new();
    // E0207: each effect's operations, in declaration order, with their
    // declared parameter names (for the clauses the help suggests).
    let mut effect_ops: HashMap<String, Vec<(String, Vec<String>)>> = HashMap::new();
    let mut dup_ops: HashSet<String> = HashSet::new();
    let mut effect_names: HashSet<String> = HashSet::new();
    // Effects declared more than once (E0209): their handlers are not checked
    // for coverage (spec 2026-10-30-elya-name-clashes D2).
    let mut dup_effects: HashSet<String> = HashSet::new();
    let mut dup_diags: Vec<Diagnostic> = Vec::new();
    // E0209 (2026-10-16): a function, type, constructor or effect name declared
    // twice was a silent overwrite -- whichever declaration a pass consulted
    // won -- and an empty match on a name declared once empty and once not
    // accepted a real value (the failure slice's review). Each kind is its own
    // namespace.
    //
    // Both declarations are labelled, the first in its own file (spec
    // 2026-10-24-elya-diagnostics-at-the-edges D2).
    let mut seen: HashMap<(&str, String), crate::span::Span> = HashMap::new();
    let mut dup =
        |kind: &'static str, name: &str, span: crate::span::Span, out: &mut Vec<Diagnostic>| {
            match seen.get(&(kind, name.to_string())) {
                Some(first) => {
                    // Functions are qualified across files (modules part 1); the
                    // other kinds are one name space for the whole program.
                    let scope = if kind == "function" {
                        "within its file"
                    } else {
                        "across the program, imported files included"
                    };
                    out.push(
                        Diagnostic::error(
                            "E0209",
                            format!("{kind} `{name}` is declared more than once"),
                        )
                        .with_label(span, "a second declaration of this name")
                        .with_label(*first, "first declared here")
                        .with_help(format!(
                            "rename one of them: {} {kind} name is unique {scope}",
                            if kind == "effect" { "an" } else { "a" }
                        )),
                    );
                }
                None => {
                    seen.insert((kind, name.to_string()), span);
                }
            }
        };
    for d in &module.decls {
        match &d.node {
            Decl::Fn(f) => {
                dup("function", &f.name, d.span, &mut dup_diags);
                fn_names.insert(f.name.clone());
            }
            Decl::Effect(e) => {
                dup("effect", &e.name, d.span, &mut dup_diags);
                // Spec 2026-10-22 D4: the language declared `IO` first. A
                // handler never dispatches it, and every back-end pass reads
                // "a user effect" as a label other than `IO`.
                if e.name == "IO" {
                    dup_diags.push(
                        Diagnostic::error("E0209", "effect `IO` is built in")
                            .with_label(d.span, "the built-in effect already has this name")
                            .with_help("rename this effect: `IO` is the effect `io.*` performs"),
                    );
                }
                if !effect_names.insert(e.name.clone()) {
                    dup_effects.insert(e.name.clone());
                }
                for op in &e.ops {
                    let name = &op.node.name;
                    if let (Some(first), Some(first_span)) =
                        (op_effect.get(name), op_span.get(name))
                    {
                        dup_ops.insert(name.clone());
                        dup_diags.push(
                            Diagnostic::error(
                                "E0202",
                                format!("operation `{name}` is declared more than once"),
                            )
                            .with_label(
                                op.span,
                                format!("`{name}` is already declared by effect `{first}`"),
                            )
                            .with_label(*first_span, "first declared here")
                            .with_help(
                                "operation names are unique across a module: a perform names only the operation, so it must say which effect it performs",
                            ),
                        );
                    } else {
                        op_effect.insert(name.clone(), e.name.clone());
                        op_span.insert(name.clone(), op.span);
                        op_arity.insert(name.clone(), op.node.param_tys.len());
                        effect_ops.entry(e.name.clone()).or_default().push((
                            name.clone(),
                            op.node.params.iter().map(|p| p.node.name.clone()).collect(),
                        ));
                    }
                    op_names.insert(name.clone());
                }
            }
            Decl::Type(t) => {
                dup("type", &t.name, d.span, &mut dup_diags);
                // `Buffer` is the builtin's name (spec 2026-11-14-elya-buffer
                // D1): a declared type of that name would be the same type to
                // inference, and its values forged buffers (the review's P1).
                if t.name == "Buffer" {
                    dup_diags.push(
                        Diagnostic::error("E0211", "`Buffer` is a builtin type")
                            .with_label(d.span, "this declares a type named `Buffer`")
                            .with_help(
                                "`Buffer` is the linear text buffer of `buffer.new`, `buffer.push` and `buffer.finish`: give this type another name",
                            ),
                    );
                }
                // And `Array` (spec 2026-11-14-elya-arrays-and-borrowing D1).
                if t.name == "Array" {
                    dup_diags.push(
                        Diagnostic::error("E0211", "`Array` is a builtin type")
                            .with_label(d.span, "this declares a type named `Array`")
                            .with_help(
                                "`Array` is the linear array of `array.new`, `array.push`, `array.set` and `array.get`: give this type another name",
                            ),
                    );
                }
                for v in &t.variants {
                    dup("constructor", &v.node.name, v.span, &mut dup_diags);
                    ctor_names.insert(v.node.name.clone());
                }
            }
        }
    }
    // E0205 (slice 5c-2): a top-level function named like an operation could
    // never be called -- a call of that name performs -- so it is an error.
    // Checked after every declaration is seen; effects may follow functions.
    for d in &module.decls {
        if let Decl::Fn(f) = &d.node {
            if let Some(effect) = op_effect.get(&f.name) {
                dup_diags.push(
                    Diagnostic::error(
                        "E0205",
                        format!(
                            "function `{}` has the name of an operation of `{effect}`",
                            f.name
                        ),
                    )
                    .with_label(d.span, "a call of this name performs the operation instead")
                    .with_help("rename the function; a local binding may shadow an operation, a top-level function may not"),
                );
            }
        }
    }
    let mut cx = Cx {
        fns: &fn_names,
        ops: &op_names,
        ctors: &ctor_names,
        op_effect: &op_effect,
        op_arity: &op_arity,
        effect_ops: &effect_ops,
        dup_ops: &dup_ops,
        dup_effects: &dup_effects,
        effects: &effect_names,
        in_handler: 0,
        diags: dup_diags,
        shadowed_calls: HashSet::new(),
    };
    for d in &module.decls {
        match &d.node {
            Decl::Fn(f) => {
                let mut scope: Vec<HashSet<String>> = vec![HashSet::new()];
                for p in &f.params {
                    scope.last_mut().unwrap().insert(p.node.name.clone());
                }
                cx.check_block(&f.body.node, &mut scope);
            }
            Decl::Effect(_) => {} // effect operation bodies are just signatures
            Decl::Type(_) => {}   // type declarations are signatures only
        }
    }
    (cx.diags, cx.shadowed_calls)
}

struct Cx<'a> {
    fns: &'a HashSet<String>,
    ops: &'a HashSet<String>,
    ctors: &'a HashSet<String>,
    /// Op name -> its declaring effect (unique by E0202), and the declared
    /// effect names: what a handler clause must resolve against (E0203).
    op_effect: &'a HashMap<String, String>,
    /// Op name -> its parameter count; a clause must bind exactly that many.
    op_arity: &'a HashMap<String, usize>,
    /// Effect -> its operations in declaration order, with parameter names.
    effect_ops: &'a HashMap<String, Vec<(String, Vec<String>)>>,
    /// Op names already reported E0202: a clause on one is not checked again
    /// (its owner is ambiguous, so any E0203 there would be noise or false).
    dup_ops: &'a HashSet<String>,
    /// Effects already reported E0209: which declaration's operations a handler
    /// of one must cover is the question E0209 asks, so E0207 is not checked
    /// (spec 2026-10-30-elya-name-clashes D2: a root's `effect Console` made five
    /// E0207s inside `elya/console.elya`).
    dup_effects: &'a HashSet<String>,
    effects: &'a HashSet<String>,
    /// Nesting depth of handler clauses currently being checked. `resume` is
    /// only legal where this is nonzero (E0210 otherwise).
    in_handler: usize,
    diags: Vec<Diagnostic>,
    /// See `locally_shadowed_op_calls`.
    shadowed_calls: HashSet<Span>,
}

impl Cx<'_> {
    /// E0203: a clause must name a declared operation, and its qualifier, if
    /// written, must be that operation's effect (slice 3 spec §7.2, enforced
    /// from slice 5c-1). An unqualified clause then means the op's effect.
    /// Returns whether it reported (so E0204 does not judge the same clause).
    fn check_clause_names_an_op(&mut self, clause: &OpClause, span: Span) -> bool {
        let op = &clause.op;
        if self.dup_ops.contains(op) {
            return false;
        }
        let msg = match (self.op_effect.get(op), &clause.effect) {
            (None, Some(q)) if !self.effects.contains(q) => {
                format!("`{q}` is not a declared effect")
            }
            (None, _) => format!("no effect declares an operation `{op}`"),
            (Some(_), Some(q)) if !self.effects.contains(q) => {
                format!("`{q}` is not a declared effect")
            }
            (Some(owner), Some(q)) if owner != q => {
                format!("`{op}` is an operation of `{owner}`, not `{q}`")
            }
            // Pre-existing hole closed here (review of 5c-1): a clause binding
            // the wrong number of arguments checked clean, then failed at run
            // time ("unbound variable") or crashed natively.
            _ => match self.op_arity.get(op) {
                Some(&n) if n != clause.params.len() => {
                    let plural = if n == 1 { "" } else { "s" };
                    format!(
                        "`{op}` takes {n} argument{plural}, but this clause binds {}",
                        clause.params.len()
                    )
                }
                _ => return false,
            },
        };
        let mut d = Diagnostic::error("E0203", "this clause does not match a declared operation")
            .with_label(span, msg);
        // The qualifier fix-it only where the qualifier is what is wrong.
        let qualifier_wrong = clause
            .effect
            .as_ref()
            .is_some_and(|q| self.op_effect.get(op) != Some(q));
        if let (Some(owner), true) = (self.op_effect.get(op), qualifier_wrong) {
            d = d.with_help(format!("write `{owner}.{op}(…)`, or just `{op}(…)`"));
        }
        self.diags.push(d);
        true
    }

    /// E0207 (the maintainer's decision, 2026-10-08): a handler must give a
    /// clause for EVERY operation of the effect it handles. A partial handler
    /// checked clean and was typed as discharging the whole effect, while at
    /// run time the uncovered operations went to an outer handler -- or to no
    /// handler at all ("unhandled effect reached the machine"). An op some
    /// clause already names (even a malformed clause, E0203) is not reported
    /// again here.
    fn check_handler_covers_its_effect(&mut self, handler: &crate::ast::Handler, span: Span) {
        let named: HashSet<&str> = handler.clauses.iter().map(|c| c.node.op.as_str()).collect();
        // The effect the clauses handle. A clause on a duplicated op (E0202)
        // has no owner to credit; clauses spanning two effects are E0423 (the
        // type checker's single-effect rule), and "add the missing clauses"
        // would only lead there -- so no E0207 for those (the review).
        let mut effects: Vec<&String> = handler
            .clauses
            .iter()
            .filter(|c| !self.dup_ops.contains(&c.node.op))
            .filter_map(|c| self.op_effect.get(&c.node.op))
            .collect();
        effects.sort();
        effects.dedup();
        let [eff] = effects.as_slice() else {
            return;
        };
        if self.dup_effects.contains(*eff) {
            return;
        }
        let Some(ops) = self.effect_ops.get(*eff) else {
            return;
        };
        let missing: Vec<&(String, Vec<String>)> = ops
            .iter()
            .filter(|(op, _)| !named.contains(op.as_str()) && !self.dup_ops.contains(op))
            .collect();
        if missing.is_empty() {
            return;
        }
        let list = missing
            .iter()
            .map(|(op, _)| format!("`{op}`"))
            .collect::<Vec<_>>()
            .join(", ");
        let stubs = missing
            .iter()
            .map(|(op, ps)| format!("`{eff}.{op}({}) -> …`", ps.join(", ")))
            .collect::<Vec<_>>()
            .join(", ");
        self.diags.push(
            Diagnostic::error(
                "E0207",
                format!("this handler does not cover every operation of `{eff}`"),
            )
            .with_label(span, format!("no clause for {list}"))
            .with_help(format!("a handler handles its whole effect: add {stubs}")),
        );
    }

    /// E0200: the name must resolve to a local, function, operation or
    /// constructor.
    fn check_name(&mut self, name: &str, span: Span, scope: &[HashSet<String>]) {
        if !self.resolves_var(name, scope) {
            self.diags.push(
                Diagnostic::error("E0200", format!("unresolved name `{name}`"))
                    .with_label(span, "not found in this scope"),
            );
        }
    }

    fn resolves_var(&self, name: &str, scope: &[HashSet<String>]) -> bool {
        scope.iter().rev().any(|s| s.contains(name))
            || self.fns.contains(name)
            || self.ops.contains(name)
            || self.ctors.contains(name)
    }

    /// Walk a pattern: bind its variables into `scope`, and validate that each
    /// constructor name is known (`E0432` otherwise).
    fn bind_pattern(&mut self, pat: &Spanned<Pattern>, scope: &mut HashSet<String>) {
        match &pat.node {
            Pattern::Wild | Pattern::Lit(_) => {}
            Pattern::Var(x) => {
                scope.insert(x.clone());
            }
            Pattern::Ctor { name, args } => {
                if !self.ctors.contains(name) {
                    self.diags.push(
                        Diagnostic::error("E0432", format!("unknown constructor `{name}`"))
                            .with_label(pat.span, "no such constructor"),
                    );
                }
                for a in args {
                    self.bind_pattern(a, scope);
                }
            }
        }
    }

    fn check_block(&mut self, b: &Block, scope: &mut Vec<HashSet<String>>) {
        scope.push(HashSet::new());
        for st in b.stmts.iter() {
            match &st.node {
                Stmt::Let { name, value, .. } => {
                    self.check_expr(&value.node, value.span, scope);
                    scope.last_mut().unwrap().insert(name.clone());
                }
                Stmt::Expr(e) => self.check_expr(&e.node, e.span, scope),
            }
        }
        if let Some(tail) = &b.tail {
            self.check_expr(&tail.node, tail.span, scope);
        }
        scope.pop();
    }

    fn check_expr(&mut self, e: &Expr, span: Span, scope: &mut Vec<HashSet<String>>) {
        match e {
            Expr::Int(_)
            | Expr::Float(_)
            | Expr::Str(_)
            | Expr::Bool(_)
            | Expr::Unit
            | Expr::Error => {}
            Expr::Var(name) => self.check_var(name, span, scope),
            Expr::Qualified { module, name } => self.check_builtin_value(module, name, span),
            Expr::Call { callee, args } => {
                // Locals before ops (5c-2): an op name bound by a local in scope
                // is a call of the local.
                if let Expr::Var(name) = &callee.node {
                    if self.ops.contains(name) && scope.iter().any(|s| s.contains(name)) {
                        self.shadowed_calls.insert(callee.span);
                    }
                }
                // A callee that is a bare name only has to resolve; it is the one
                // place an operation name may appear (E0206 is for the others).
                match &callee.node {
                    Expr::Var(name) => self.check_name(name, callee.span, scope),
                    // A called builtin only has to exist.
                    Expr::Qualified { module, name } => {
                        self.check_called_builtin(module, name, callee.span)
                    }
                    other => self.check_expr(other, callee.span, scope),
                }
                for a in args.iter() {
                    self.check_expr(&a.node, a.span, scope);
                }
            }
            Expr::Unary { expr, .. } => self.check_expr(&expr.node, expr.span, scope),
            Expr::Binary { lhs, rhs, .. } => {
                self.check_expr(&lhs.node, lhs.span, scope);
                self.check_expr(&rhs.node, rhs.span, scope);
            }
            Expr::If {
                cond,
                then_block,
                else_block,
            } => {
                self.check_expr(&cond.node, cond.span, scope);
                self.check_block(&then_block.node, scope);
                self.check_block(&else_block.node, scope);
            }
            Expr::Block(b) => self.check_block(b, scope),
            Expr::Handle { body, handler } => self.check_handle(body, handler, span, scope),
            Expr::Resume { arg } => {
                if self.in_handler == 0 {
                    self.report_resume_outside(span);
                }
                self.check_expr(&arg.node, arg.span, scope);
            }
            Expr::Match { scrutinee, arms } => {
                self.check_expr(&scrutinee.node, scrutinee.span, scope);
                for arm in arms.iter() {
                    let mut bound = HashSet::new();
                    self.bind_pattern(&arm.node.pat, &mut bound);
                    scope.push(bound);
                    self.check_expr(&arm.node.body.node, arm.node.body.span, scope);
                    scope.pop();
                }
            }
            Expr::Lambda { params, body } => {
                scope.push(HashSet::new());
                for p in params {
                    scope.last_mut().unwrap().insert(p.node.name.clone());
                }
                self.check_block(&body.node, scope);
                scope.pop();
            }
        }
    }

    /// A name used as a value (off `check_expr`'s recursive path, as are the
    /// helpers below: its frame holds only what every arm needs).
    #[inline(never)]
    fn check_var(&mut self, name: &str, span: Span, scope: &[HashSet<String>]) {
        self.check_name(name, span, scope);
        // E0206 (slice 5c-3): an operation may only be called. Named
        // anywhere else -- and not shadowed by a local -- it checked
        // clean and failed at run time ("unbound variable"). The callee
        // of a call never reaches here (see `Expr::Call`).
        let local = scope.iter().any(|s| s.contains(name));
        // A name that is also a top-level fn is already E0205; renaming
        // the fn clears both, so E0206 there would be noise.
        if self.ops.contains(name) && !local && !self.fns.contains(name) {
            // The wrapper passes the op's own arguments through.
            let n = self.op_arity.get(name).copied().unwrap_or(0);
            // a, b, … z, then a26, a27, … (from_u32 never fails here,
            // so the old fallback produced `{`, `|`, `}` past z).
            let ps: Vec<String> = (0..n)
                .map(|i| match char::from_u32('a' as u32 + i as u32) {
                    Some(c) if i < 26 => c.to_string(),
                    _ => format!("a{i}"),
                })
                .collect();
            let ps = ps.join(", ");
            self.diags.push(
                Diagnostic::error("E0206", format!("operation `{name}` used as a value"))
                    .with_label(span, "an operation can only be called")
                    .with_help(format!(
                        "to pass it on, wrap it in a function: `fn({ps}) {{ {name}({ps}) }}`"
                    )),
            );
        }
    }

    /// A builtin named not in call position.
    #[inline(never)]
    fn check_builtin_value(&mut self, module: &str, name: &str, span: Span) {
        // Not in call position (a callee is checked in the `Call` arm):
        // a builtin can only be called, like an operation (E0206). The
        // native-strings review (2026-10-15): `let f = int.to_string`
        // passed `check`, then failed at run time.
        let full = format!("{module}.{name}");
        if !builtins().contains(&full.as_str()) {
            self.diags.push(
                Diagnostic::error("E0201", format!("unknown builtin `{full}`"))
                    .with_label(span, "no such function"),
            );
        } else {
            // At the builtin's own arity (the 2026-10-17 review's L1:
            // `fn(x) { int.xor(x) }` was itself an arity error).
            let ps = ["a", "b", "c"][..builtin_arity(&full)].join(", ");
            self.diags.push(
                Diagnostic::error("E0208", format!("builtin `{full}` used as a value"))
                    .with_label(span, "a builtin can only be called")
                    .with_help(format!(
                        "to pass it on, wrap it in a function: `fn({ps}) {{ {full}({ps}) }}`"
                    )),
            );
        }
    }

    /// A called builtin only has to exist.
    #[inline(never)]
    fn check_called_builtin(&mut self, module: &str, name: &str, span: Span) {
        let full = format!("{module}.{name}");
        if !builtins().contains(&full.as_str()) {
            self.diags.push(
                Diagnostic::error("E0201", format!("unknown builtin `{full}`"))
                    .with_label(span, "no such function"),
            );
        }
    }

    /// `handle body with handler`.
    fn check_handle(
        &mut self,
        body: &Spanned<Expr>,
        handler: &Handler,
        span: Span,
        scope: &mut Vec<HashSet<String>>,
    ) {
        // The handled computation is not itself inside a clause, so a
        // bare `resume` here is still an error (in_handler unchanged).
        self.check_expr(&body.node, body.span, scope);
        self.in_handler += 1;
        let mut handled: HashSet<&str> = HashSet::new();
        for c in &handler.clauses {
            let clause = &c.node;
            if handler.any {
                // `op(o)` names no operation: it is every one (the parser
                // admits nothing else in a `with any` handler).
                scope.push(HashSet::new());
                for p in &clause.params {
                    scope.last_mut().unwrap().insert(p.node.name.clone());
                }
                self.check_expr(&clause.body.node, clause.body.span, scope);
                scope.pop();
                continue;
            }
            let malformed = self.check_clause_names_an_op(clause, c.span);
            // E0204 (5c-2): one clause per op. Op names are unique, so the
            // op name decides whatever the spelling. A clause already
            // reported (E0202 op, or E0203) is not judged again, and does
            // not count as the op's clause.
            let known = !malformed
                && self.op_effect.contains_key(&clause.op)
                && !self.dup_ops.contains(&clause.op);
            if known && !handled.insert(clause.op.as_str()) {
                self.report_duplicate_clause(&clause.op, c.span);
            }
            scope.push(HashSet::new());
            for p in &clause.params {
                scope.last_mut().unwrap().insert(p.node.name.clone());
            }
            self.check_expr(&clause.body.node, clause.body.span, scope);
            scope.pop();
        }
        self.in_handler -= 1;
        if !handler.any {
            self.check_handler_covers_its_effect(handler, span);
        }
        if let Some(ret) = &handler.ret {
            // The return clause runs after the computation completes;
            // `resume` is not in scope there.
            scope.push(HashSet::new());
            scope.last_mut().unwrap().insert(ret.binder.clone());
            self.check_expr(&ret.body.node, ret.body.span, scope);
            scope.pop();
        }
    }

    /// E0204 (5c-2): one clause per op.
    #[inline(never)]
    fn report_duplicate_clause(&mut self, op: &str, at: Span) {
        self.diags.push(
            Diagnostic::error(
                "E0204",
                "a handler has more than one clause for an operation",
            )
            .with_label(
                at,
                format!(
                    "`{}` already has a clause in this handler; this one can never run",
                    op
                ),
            ),
        );
    }

    /// E0210.
    #[inline(never)]
    fn report_resume_outside(&mut self, span: Span) {
        self.diags.push(
            Diagnostic::error("E0210", "`resume` used outside a handler")
                .with_label(span, "`resume` is only valid inside a handler clause"),
        );
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::parse::parse_module;
    use crate::Session;

    fn diags(src: &str) -> Vec<crate::diag::Diagnostic> {
        let (m, pdiags) = parse_module(&Session::new(), src);
        assert!(pdiags.is_empty(), "parse diags: {pdiags:?}");
        check(&Session::new(), &m)
    }

    #[test]
    fn undefined_variable_is_e0200() {
        let d = diags("fn f() { x }\n");
        assert_eq!(d.len(), 1);
        assert_eq!(d[0].code, "E0200");
    }

    #[test]
    fn params_lets_and_fns_resolve() {
        let d = diags("fn g() { 1 }\nfn f(a) { let b = a\n g() }\n");
        assert!(d.is_empty(), "unexpected: {d:?}");
    }

    #[test]
    fn unknown_builtin_is_e0201() {
        let d = diags(r#"fn f() { io.nope("x") }"#);
        assert_eq!(d.len(), 1);
        assert_eq!(d[0].code, "E0201");
    }

    #[test]
    fn known_builtin_resolves() {
        let d = diags(r#"fn f() { io.println("x") }"#);
        assert!(d.is_empty(), "unexpected: {d:?}");
    }

    #[test]
    fn operation_call_resolves() {
        let d =
            diags("effect Log {\n  fn log(msg: String) -> Unit\n}\nfn f() {\n  log(\"hi\")\n}\n");
        assert!(d.is_empty(), "unexpected: {d:?}");
    }

    #[test]
    fn resume_inside_handler_resolves() {
        let src = "effect Log {\n  fn log(msg: String) -> Unit\n}\n\
                   fn g() { 1 }\n\
                   fn f() {\n  handle g() with {\n    Log.log(m) -> resume(m)\n    return(r) -> r\n  }\n}\n";
        let d = diags(src);
        assert!(d.is_empty(), "unexpected: {d:?}");
    }

    #[test]
    fn resume_outside_handler_is_e0210() {
        let d = diags("fn f() {\n  resume(1)\n}\n");
        assert_eq!(d.len(), 1, "expected one diag, got: {d:?}");
        assert_eq!(d[0].code, "E0210");
    }
}
