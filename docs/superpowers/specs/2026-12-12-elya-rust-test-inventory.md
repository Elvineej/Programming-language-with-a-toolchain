# Rust test inventory (2026-12-12)

Which Rust test files the golden programs already cover, measured by running
the whole Rust suite with each program the front end read logged against the
test that read it (`golden-capture`, 5,993 reads, at a4f7ffe), then
classifying each test: **golden** (every program it reads is a golden
program, so `tests/golden` checks what it checks), **gap** (it reads a
program that is not golden), **internal** (it reads no program: it tests
Rust's internals, or runs the CLI as a subprocess, which the log does not see).

Counts per file are golden / gap / internal tests. 610 tests are golden, 84
gaps, 324 internal. Nothing is deleted on this list's strength alone: a file
goes when its row says so and the maintainer has seen the list.

## Golden: covered, can go with Rust (57 files)

| file | tests |
|---|---|
| adt | 12 |
| affine | 18 |
| annotations | 16 |
| array | 9 |
| block_tails_and_exponents | 4 |
| buffer | 3 |
| check_dump | 2 |
| effect_closures | 6 |
| effects_run | 8 |
| elya_cek | 2 |
| failure | 3 |
| float_bits | 2 |
| float_ops | 3 |
| float_text | 2 |
| fn_fields | 8 |
| generic_effects | 3 |
| handle_recursion | 6 |
| handler_coverage | 10 |
| int_arith | 4 |
| io_exit | 3 |
| literals_layout | 11 |
| native_aliases | 2 |
| native_any | 13 |
| native_arith | 2 |
| native_buffer | 3 |
| native_float_bits | 2 |
| native_gc_stress | 1 |
| native_io_exit | 3 |
| native_literals | 2 |
| native_modules | 1 |
| native_op_values | 9 |
| native_roots | 5 |
| native_row_parameters | 4 |
| native_short_circuit | 1 |
| native_std_async | 4 |
| native_std_capabilities | 1 |
| native_std_replay | 1 |
| native_string_bytes | 3 |
| native_upcast_data | 6 |
| parse_recovery | 5 |
| replay | 5 |
| resume_row | 20 |
| row_polymorphism | 4 |
| row_soundness | 6 |
| row_variables | 9 |
| state_effect | 3 |
| std_capabilities | 5 |
| std_map | 5 |
| string_bytes | 6 |
| strings | 4 |
| structural_eq | 4 |
| sub_effecting | 10 |
| tce_closure | 3 |
| tce_effects | 3 |
| tce_match | 2 |
| ui | 18 |
| watermark | 1 |

## Mixed: golden plus internal tests, no gaps (14 files)

The golden tests are covered; the internal ones check Rust's types or
diagnostic plumbing and go when Rust goes.

| file | golden / internal |
|---|---|
| any_handler | 22 / 1 |
| clause_resolution | 6 / 4 |
| diagnostics_edges | 4 / 4 |
| effect_types | 2 / 22 |
| guide_effects | 2 / 1 |
| guide_testing | 5 / 1 |
| guide_types | 2 / 1 |
| int_wrapping | 3 / 1 |
| name_rules | 5 / 11 |
| native_float | 7 / 1 |
| native_optimise | 2 / 1 |
| occurs_in_rows | 1 / 2 |
| row_parameters | 12 / 1 |
| short_circuit | 7 / 1 |

## Internal only (27 files)

These test the Rust implementation (Core lowering, type tables, the GC's
pages, span audits) or drive the Rust CLI as a subprocess. The CLI ones
(`run_cli`, `build_cli`, `help_cli`, `build_target`) need a replacement
that runs any `elya` binary: the CLI test set (next step). The rest go
with Rust.

| file | internal tests |
|---|---|
| arch | 2 |
| ast_dump | 2 |
| build_cli | 9 |
| call_graph | 4 |
| checker_stack | 3 |
| core_lowering | 29 |
| crosscheck | 2 |
| eval_value | 4 |
| golden | 2 |
| help_cli | 3 |
| levels_agree | 6 |
| long_blocks | 1 |
| native_gc_pages | 12 |
| native_golden | 1 |
| native_long_blocks | 2 |
| native_wide | 4 |
| run_cli | 129 |
| selfhost_backend | 2 |
| selfhost_parse | 2 |
| selfhost_switch | 1 |
| span_audit | 1 |
| std_async | 10 |
| tce | 3 |
| type_schemes | 1 |
| typed_inference | 11 |
| typed_table | 2 |
| types | 6 |

## Gaps (35 files, 84 tests)

Each reads a program that is not golden: mostly host-bound ones (files,
arguments, `io.run`, `io.os`, `io.exe_path`, timers, traces) that the golden
set leaves out on purpose, plus complexity tests (programs generated at a
size), and the self-hosted pass tests, which compare a pass in Elya with
Rust's and go with Rust. The host-bound ones move to the CLI test set.

| file | golden / gap / internal | gap tests |
|---|---|---|
| effect_syntax | 1 / 1 / 4 | a3_polymorphic_effects_are_refused_nowhere_in_the_front_end |
| elya | 1 / 6 / 0 | elya, main, tests::check_source_is_ok_for_valid_program, tests::run_source_executes_hello_world, tests::run_source_reports_diagnostics, types::tests::value_restriction_keeps_values_polymorphic |
| eval_complexity | 8 / 1 / 1 | a_name_used_down_a_long_block_costs_linearly |
| examples | 9 / 1 / 0 | timers |
| files_and_arguments | 3 / 5 / 0 | a_file_written_is_read_back_and_checked, a_replay_checks_each_answer_against_its_type, elya_host_gives_files_the_hosts_meaning, every_answer_is_recorded_and_replayed, reading_and_writing_fail_by_name |
| guide_modules | 0 / 2 / 1 | every_program_prints_what_the_page_shows, the_wrong_programs_fail_as_the_page_says |
| infer_complexity | 6 / 6 / 0 | a_long_block_infers_linearly, a_recursive_group_with_local_lets_infers_linearly, affine_bindings_down_a_block_infer_linearly, aliases_of_a_function_parameter_infer_linearly, closures_calling_a_value_infer_linearly, open_lets_beside_generalized_ones_infer_linearly |
| io_exe_path | 0 / 2 / 0 | io_exe_path_is_recorded_and_replayed, io_exe_path_names_the_running_executable |
| io_os | 0 / 2 / 0 | io_os_is_recorded_and_replayed, io_os_names_the_platform |
| io_run | 0 / 2 / 0 | io_run_answers_exit_statuses, io_run_fails_by_name |
| modules | 23 / 1 / 1 | a_name_from_a_module_not_imported_is_e0605 |
| name_clashes | 5 / 1 / 0 | every_kind_of_own_name_is_visible |
| native_array | 3 / 1 / 0 | reading_an_array_by_index_is_linear_natively |
| native_codegen | 132 / 3 / 3 | a_native_stack_overflow_is_named, the_clock_advances_natively, the_timers_example_runs_natively |
| native_files | 1 / 4 / 0 | a_native_replay_touches_no_file, files_natively_are_the_evaluators, native_failures_have_the_evaluators_words, native_traces_are_the_evaluators_both_ways |
| native_io_exe_path | 0 / 2 / 0 | io_exe_path_natively_is_recorded_and_replayed, io_exe_path_natively_names_the_program_and_its_copy |
| native_io_os | 0 / 2 / 0 | io_os_natively_answers_as_the_evaluator_does, io_os_natively_is_recorded_and_replayed |
| native_io_run | 0 / 3 / 0 | io_run_is_recorded_and_a_replay_runs_nothing, io_run_natively_answers_statuses_in_order, io_run_natively_fails_by_name |
| native_main_values | 3 / 1 / 0 | a_value_line_comes_after_the_replay_check |
| native_platform | 8 / 1 / 1 | a_board_has_no_files_no_arguments_and_no_input |
| native_scalability | 4 / 3 / 0 | a_parameter_used_down_a_long_block_compiles_linearly, calls_down_a_long_block_compile_linearly, closures_down_a_long_block_compile_linearly |
| native_std_map | 1 / 1 / 0 | a_million_entries_natively_in_linear_time |
| native_std_math | 0 / 1 / 0 | every_case_natively_prints_the_evaluators_lines |
| native_trace | 1 / 7 / 0 | a_failing_native_run_still_writes_its_trace, a_native_trace_replays_in_both, a_trace_that_cannot_be_written_stops_the_run, an_evaluator_trace_replays_natively, replay_failures_have_the_evaluators_words, the_native_reader_splits_at_the_first_separator_outside_quotes, the_trace_is_read_as_the_evaluator_reads_it |
| selfhost_affine | 0 / 1 / 1 | the_affine_pass_in_elya_agrees |
| selfhost_check | 0 / 2 / 1 | the_checker_in_elya_agrees_on_its_stages, the_checker_in_elya_agrees_on_what_imports_grant |
| selfhost_core | 0 / 1 / 1 | core_in_elya_agrees |
| selfhost_exhaust | 0 / 1 / 1 | exhaustiveness_in_elya_agrees |
| selfhost_lex | 0 / 3 / 0 | edge_cases_agree, repository_and_shared_programs_agree, sample_and_invalid_file_boundary |
| selfhost_render | 0 / 3 / 1 | the_renderer_in_elya_agrees, the_renderer_in_elya_agrees_on_layouts_the_corpus_misses, the_renderer_in_elya_agrees_on_random_layouts |
| selfhost_resolve | 0 / 1 / 2 | the_builtin_tables_are_their_rust_twins |
| std_math | 2 / 1 / 0 | every_case_prints_what_rusts_arithmetic_says |
| std_replay | 7 / 1 / 0 | parse_reads_every_short_trace_as_the_host_does |
| timers | 1 / 3 / 0 | an_expired_timer_fires_while_other_tasks_run, the_clock_advances_by_at_least_the_sleep, time_builtins_have_their_types_and_perform_io |
| trace | 0 / 8 / 0 | a_divergence_stops_by_name_at_its_entry, a_failing_run_still_writes_its_trace, a_line_splits_at_the_first_separator_outside_quotes, a_recorded_run_replays_to_the_same_output, a_trace_is_read_ignoring_surrounding_whitespace, an_answer_of_the_wrong_type_is_refused, the_trace_is_the_world, unread_entries_are_an_error |
