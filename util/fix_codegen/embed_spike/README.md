# #embed / reflection spike for the Orchestra generator (2026-11-09)

Question: can the FIX types be made at compile time from the Orchestra XML with `#embed` and
C++26 reflection, instead of a generator that writes headers? Compilers: GCC 16.2.0 and
clang-p2996 562409c. Run `./run.sh define` and `./run.sh enum` (seconds), `./run.sh scan` and
`./run.sh module` (minutes, several GB of RAM). The XML is copied in from the local
orchestrations clone and is not kept here.

| File | What it checks | GCC 16.2 | clang-p2996 562409c |
|---|---|---|---|
| `scan.cpp` | `#embed` the 8.6 MB OrchestraFIXLatest.xml, count `<fixr:field`, `<fixr:codeSet`, `<fixr:message` at compile time (6,203 / 694 / 181) | passes with raised limits: 103 s, 8.9 GB | passes with raised limits: 160 s, 3.0 GB; 75 s, 1.3 GB with `-fexperimental-new-constant-interpreter` |
| `define.cpp` + `mini.txt` | `define_aggregate` a struct from names in embedded text: u64, u32, string_view, 1-bit bool bit-field, tag annotation | passes (option `bit_width`, annotations work) | passes (option is `width`; no member annotations) |
| `enum.cpp` | `define_enum` for `enum class Side : char` | fails: no `define_enum` / `enumerator_spec` in GCC 16.2 | passes (non-standard p2996 extension) |
| `dict.cppm` + `use.cpp` | do the `#embed` + consteval work once in a module, import it elsewhere | module: 34 s, 3.4 GB, 12.5 MB .gcm (one count, not three); importer 0.11 s | not tried |

Notes:
- Without raised limits both compilers stop: GCC on `-Wnarrowing` for a `char` array (bytes > 127;
  use `unsigned char`), clang on "constexpr evaluation hit maximum step limit".
- `^^std::uint64_t` fails on both ("using-declaration"); reflect the underlying type instead.
- A full XML parse would cost several times a substring scan; this was not measured.
