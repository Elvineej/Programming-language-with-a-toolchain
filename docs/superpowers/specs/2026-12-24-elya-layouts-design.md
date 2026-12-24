# How arrays of records are laid out (design)

Date: 2026-12-24. Status: done (`selfhost/layout.elya`).

`Array(Vec3)` was an array of addresses, each of a vector somewhere on the heap: a read met the cache twice, a write made an object, and no
kernel could make or read one.

- **L1, records in a row.** After monomorphization, an array of a type with one constructor whose fields are numbers (Int, Float, Float32,
  Bool), or such types again, 1 to 8 numbers in all, is an array of those numbers: element `i`'s from `i * k` on. If all are Floats
  it is an `Array(Float)`; if all are Float32, four bytes each; else a word each, a Float as its bits. The program is the
  same: its reads, pushes, writes, `array.build`, and its messages, which have the element's number and the array's length. Nothing after the
  pass knows of such arrays, and one that a type or a function holds is changed with it, since every type is known by then.
- **L2, field by field.** `Columns(a)` is a table made once: `columns.build(n, f)`, `columns.get(t, i)`, `columns.length(t)`. It has
  every record's first number, then every second. A loop that reads one field of many meets only that field's numbers. It is an
  ordinary value, like a `Frozen`. Of any other type it is an array of them.
- **L3, kernels.** An element may be up to 8 numbers, on the cores and on a card; reading such arrays is reading numbers. `columns.build`
  makes the records in a row by a kernel, then turns the table (`elya_columns_turn`).
- **L4, one check.** `$array.at(a, i, k)` says where record `i` begins once it is there; its numbers are then read without asking again.

A million records of eight numbers, each read, moved and written ten times: 1,450 ms before, 29 after. One field of each, twenty times: 84 ms before, 53 in a
row, 15 in columns.

Not here: types of several constructors, or with text in them; loops that push records by hand are not made kernels, as those that push numbers are;
changing a `Columns`.

## Checks

`record_arrays` (every operation, by hand; in kernels; a `Held(a)`; the message out of range), the golden programs that have arrays of records, on boards and in a page.
