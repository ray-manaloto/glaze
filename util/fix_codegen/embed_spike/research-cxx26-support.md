# C++26 support for compile-time FIX Orchestra codegen (research, 2026-11-09)

Scope: three compilers, to decide between (1) `#embed` + consteval parse + `define_aggregate` and (2) a build tool that writes headers.

Compilers:
- GCC 16.2.0 (Homebrew), `-std=c++26 -freflection`
- Bloomberg clang-p2996, commit 562409c7942690d59ea470762515f88f24b16e23, `-freflection -fexpansion-statements -stdlib=libc++`
- Homebrew LLVM/Clang 23.1.5 (upstream)

Marking: **V** = verified (primary source read, or run locally by me). **U** = unverified.
"Local probe" means I compiled a test file with that compiler on this machine on 2026-11-09.

## 1. Summary

- GCC 16.2 has reflection (P2996), annotations (P3394), `define_static_*` (P3491), expansion statements (P1306), constexpr exceptions (P3068), contracts (P2900, needs `-fcontracts`) and `#embed`. It does not have `define_enum`. `std::map` does not work in consteval there.
- The Bloomberg fork has reflection, and is the only compiler here with `define_enum` (flag `-freflection-latest`). It is based on LLVM 21, is labelled experimental, and does not have constexpr exceptions, contracts or token injection.
- Upstream Clang 23.1.5 has no usable reflection. The `-freflection` flag is accepted and ignored. `^^int` does not parse and there is no `<meta>`. `#embed` works.
- No compiler has token injection (P3294/P4380) or `define_enum` in the C++26 standard. `define_enum` is P4033, aimed at C++29.
- Generating aggregates from embedded data works today on GCC 16 and the fork. Generating enums works only on the fork. A build tool writing headers is the only route that works on all three.

## 2. Feature x compiler x status x source

| Feature | GCC 16.2.0 | Bloomberg fork (562409c) | Clang 23.1.5 (upstream) | Source |
|---|---|---|---|---|
| P2996R13 reflection | Yes, `-freflection`, `__cpp_impl_reflection` 202603L (V, status page + local probe) | Yes, `-freflection` (V) | No. Flag accepted, no effect; `^^int` fails to parse; no `<meta>` (V, local probe). Upstream status page: "No" (trunk = Clang 24) | https://gcc.gnu.org/projects/cxx-status.html ; https://clang.llvm.org/cxx_status.html ; https://github.com/bloomberg/clang-p2996 (README, P2996.md) |
| `define_aggregate`, `data_member_spec`, `substitute` | Yes (V, local probe compiled) | Yes (V, README) | No (V) | same as above |
| P3394R4 annotations | Yes, GCC 16 (V, status page) | Listed in README as enabled with `-freflection-latest` (V for the claim; flag that gates it individually U) | No (V, status page) | status pages; fork README |
| P3491R3 `define_static_{string,object,array}` | Yes, GCC 16 (V, status page) | Listed in README as enabled with `-freflection-latest` (V claim; individual gating U) | No (V) | status pages; fork README |
| P1306R5 expansion statements (`template for`) | Yes, `__cpp_expansion_statements` 202506L (V, probe compiled) | Partial, `-fexpansion-statements`; ranges over constexpr ranges unsupported (V, P2996.md) | Partial in 23, iterating expansion statements not expanded yet (V, status page). Driver rejects `-fexpansion-statements` as unknown (V, probe) | status pages; P2996.md |
| P3068R5/R6 constexpr exceptions | Yes, `__cpp_constexpr_exceptions` 202411L (V) | No (fork issue #356) (V) | No (V, status page lists P3068R6 "No") | status pages; https://github.com/bloomberg/clang-p2996/issues/356 |
| P3528 (constexpr exceptions follow-up) | Not separately listed on the status page; not checked in `-std` probes (U) | U | U | not found as a distinct row |
| P1967R14 `#embed` | Yes (listed as GCC 15), `__cpp_pp_embed` 202502L (V) | Inherits LLVM 21 `#embed` (C23 extension in C++ mode) (U for exact warning text) | Works, but warns `#embed is a Clang extension [-Wc23-extensions]` in C++26 mode on 23.1.5 (V, probe). Status page says full support lands Clang 24; trunk notes say the extension warning is removed in C++26 mode (V) | status pages; clang 23/trunk release notes |
| `__has_embed` | Yes (V, probe) | U | Yes (V, probe) | probes |
| `--embed-dir=<dir>` | Yes, also `--embed-directory` (V, `--help`) | U (LLVM 21 has `--embed-dir`) | Yes `--embed-dir=` (V, `--help`); no `-fembed-dir` exists in either compiler (V, searched help) | compiler help output |
| P3540R3 `#embed` offset parameter | GCC 17 (V, status page) | No (U) | No (V, status page); PR #238064 open | status pages |
| P3289 consteval blocks | Yes, in the P2996 feature set (V, `define_aggregate` and `consteval {}` compiled in probes) | Yes, "on top of `-freflection`" per P2996.md; exact flag U | No (V) | P2996.md |
| P2900R14 contracts | Yes, `__cpp_contracts` 202502L, needs `-fcontracts` (V) | Not mentioned, not implemented (V by absence in README/P2996.md; U in strict sense) | No (V, status page "No") | status pages; GCC docs |
| constexpr `std::vector`/`std::string` growth | Yes (V, used by reflection probes; libstdc++ constexpr allocation since GCC 12) | Yes with libc++ (U, not probed for growth) | Yes with libc++ (U, not probed for growth) | probes; libc++ status page |
| constexpr `std::map` | **No in practice.** `__cpp_lib_constexpr_map` 202502L is defined, but `std::map`'s default constructor is not constexpr in libstdc++ and consteval use fails (V, local probe) | U (not probed) | **Compiled** against the SDK libc++ (V probe). Reason not established (U). libc++ PR #134330 (constexpr `std::map`) merged 2026-06-03 (V, gh) | probes; https://github.com/llvm/llvm-project/pull/134330 |
| `define_enum` / `enumerator_spec` (P4033R1) | **No.** Compile error "not a member of std::meta" (V, probe) | **Yes**, with `-freflection-latest` and `#include <meta>` (V, source + tests) | No (V) | https://wg21.link/p4033 ; fork tests `libcxx/test/std/experimental/reflection/p4033-define-enum.pass.cpp` |
| P3294 token injection | No (V) | No (V) | No (V) | https://wg21.link/p3294 ; P4380R1 |
| P3096R12 function parameter reflection | Yes, GCC 16 (V) | Yes, `-fparameter-reflection` (V) | No (V) | status page; Options.td |
| P3385 attribute reflection | U | Yes, `-fattribute-reflection` (V, Options.td) | No | Options.td in the fork |
| P3617 | Not identified; the task text named it with P3096/P3294 but I could not match it to a paper (U) | U | U | none |

Notes on rows:
- "Trunk" in the upstream clang status page is labelled Clang 24. Clang 23.1.5 is the Homebrew build I probed.
- GCC's `__cpp_impl_reflection` is 202506L in the GCC 16 status page text and 202603L in the 16.2.0 compiler I probed. Use 16.2.0's value.

## 3. Flags

### 3.1 GCC 16.2.0 (V, https://gcc.gnu.org/onlinedocs/gcc/C_002b_002b-Dialect-Options.html and `g++-16 --help`)

| Flag | Meaning (from the manual) |
|---|---|
| `-freflection` | "Enable experimental C++26 Reflection." |
| `-fcontracts` | Enables C++26 contracts (N5003). |
| `-fconstexpr-depth=n` | Max nested constexpr function depth. Standard minimum 512. |
| `-fconstexpr-loop-limit=n` | Max iterations of one loop in a constexpr function. Default 262144 (1<<18). |
| `-fconstexpr-ops-limit=n` | Max operations in one constexpr evaluation. Catches several nested loops that each stay under the loop limit. |
| `-fconstexpr-cache-depth=n` | Max nesting level whose results are cached. Default 8. Heuristic trading speed against memory. |
| `-fimplicit-constexpr` | Makes eligible inline functions implicitly constexpr. |
| `-fmodules` | C++20 modules; the GCC 16 changes page says support "is still experimental and must be enabled by -fmodules" (V, https://gcc.gnu.org/gcc-16/changes.html). |
| `--embed-dir=<dir>` / `--embed-directory` | Search path for `#embed`. |

Measured locally (my numbers, not general benchmarks): a 2.73 MB `#embed` array iterated element by element in a constexpr loop.
- GCC defaults fail: "'constexpr' loop iteration count exceeds limit of 262144".
- With `-fconstexpr-ops-limit=2000000000 -fconstexpr-loop-limit=100000000`, `-fsyntax-only` took 6.56 s.
- `-fconstexpr-cache-depth=8` (the default) versus other values made no difference in that test.

A third-party report (i-machine blog, 2026-05-15) says the ops limit default is too low for real `template for` use on GCC 16 and used 67108864. I did not re-measure that (U).

### 3.2 Clang 23.1.5 and the Bloomberg fork (V, https://clang.llvm.org/docs/UsersManual.html and Options.td)

| Flag | Meaning |
|---|---|
| `-fconstexpr-steps=N` | Limit on full-expressions in one constant evaluation. Default 1048576. `0` disables the limit. Also caps constexpr array and dynamic array allocation size. |
| `-fconstexpr-depth=N` | Limit on constexpr call depth. Default 512. |
| `-fconstexpr-backtrace-limit=N` | Limits backtrace lines in constexpr errors. |
| `-fexperimental-new-constant-interpreter` | Selects the bytecode constant interpreter. |
| `-fno-experimental-new-constant-interpreter` | Forces the old evaluator. |
| `--embed-dir=<dir>` | `#embed` search path. |

Fork-only flags (V, from `clang/include/clang/Driver/Options.td` and P2996.md at the pinned commit):
- `-freflection` (core)
- `-fparameter-reflection` (P3096)
- `-fattribute-reflection` (P3385)
- `-fexpansion-statements` (partial)
- `-fentity-proxy-reflection`
- `-fannotation-attributes`
- `-freflection-latest` (turns on all of the above)

Which individual flag gates P3289, P3394 and P3491 in the fork is not established (U). `-freflection-latest` is the one the `define_enum` tests use, so use that for the fork.

New constant interpreter state (V, https://developers.redhat.com/articles/2026/10/19/clang-bytecode-interpreter-update-2026): still experimental and not the default. It becomes the default only if Clang is built with `-DCLANG_USE_EXPERIMENTAL_CONST_INTERP=ON` (available since Clang 23). It gained support for expansion statements in constant expressions.

Measured locally on the 2.73 MB loop, `-fsyntax-only`:
- Clang 23.1.5, `-fconstexpr-steps=0`: 4.15 s.
- Clang 23.1.5, `-fexperimental-new-constant-interpreter -fconstexpr-steps=0`: 1.06 s.
- Default step limit: fails with "constexpr evaluation hit maximum step limit".

These are one-machine, one-workload numbers (U as general claims).

### 3.3 Do consteval results cache across TUs?

- Within one TU, GCC caches constexpr call results up to `-fconstexpr-cache-depth` (V, manual).
- Across TUs there is no cache. Each TU re-evaluates (V in the sense that I found no mechanism in either compiler's manual; absence of a feature is U in the strict sense).
- `std::meta::info` values are consteval-only and cannot be stored, so repeated `nonstatic_data_members_of` calls are re-evaluated. avendish PR #110 (https://github.com/celtera/avendish/pull/110) measured a 256-port struct at 82.6 s on the fork versus 1.8 s with structured bindings; GCC 56 s versus 45 s (V as a report, U as general).
- Whether a module BMI preserves the values of `constexpr` variables, so importing avoids re-parsing: not verified (U).
- PCH caches parsed header declarations only. Romeo's numbers (V as a report, via https://wrocpp.github.io/posts/reflection-compile-time-cost/, GCC 16.1.1 release build): `<meta>` costs about 181 ms per TU; with PCH about 74 ms; `import std` measured 280-397 ms in a basic case, worse than PCH; algorithm cost about 0.07 ms per enumerator. An earlier version of those numbers came from an assertions-enabled build and was corrected by the author.

## 4. Modules, `import std`, CMake

Sources: https://cmake.org/cmake/help/latest/manual/cmake-cxxmodules.7.html (CMake 4.4.2 docs) (V).

- Module dependency scanning: GCC 14+, Clang 16+, MSVC 14.34+.
- `import std` ("Added in version 4.5" section): Clang 18.1.2+ with libc++ or libstdc++, MSVC 14.36+, GCC 15+ (except macOS), GCC 16+ on macOS. Ninja generators only. Header units not supported.
- Experimental gate: Kitware commit 70c1f0f (2026-02-04) removed `CMAKE_EXPERIMENTAL_CXX_IMPORT_STD`; a CMake Discourse reply of 2026-03-01 says it was restored because toolchains do not reliably ship the initialization symbol. The per-version UUID list for 3.30 through 4.4 is on the Discourse thread (V as a report; whether the gate is currently required on 4.5 is U).
- Variables seen in working reports: `CMAKE_CXX_SCAN_FOR_MODULES`, `CMAKE_CXX_MODULE_STD=ON`, `CMAKE_CXX_COMPILER_IMPORT_STD=23;26`.
- GCC 16: modules need `-fmodules` and are experimental (V, GCC 16 changes page). One Discourse report shows `import std` through CMake failing because g++-16 does not know `-stdlib=libstdc++`; it is a 2026 report and may be fixed (U).
- Clang 23: `__cpp_modules` is 1 (V, probe). Clang 23.1.0 release notes: "Fixed a crash when #embed is used with C++ modules (#195350)" (V). Upstream Clang supports `import std` with libc++ via `libc++.modules.json`.
- On this machine I did not check the CMake version, Ninja, or the presence of `libc++.modules.json` (U). Run those checks before choosing a modules-based design.
- Fork: it is built on LLVM 21 and ships its own libc++ (`-stdlib=libc++`). `import std` with it was not tested (U).

## 5. The `define_enum` answer

- It is not in C++26. P4033R1 "Synthesizing enum at compile time with define_enum" (Aurelien Cassagnes, Bloomberg, 2026-06-08), audience SG7/EWG, target C++29. https://wg21.link/p4033 (V).
- It proposes `std::meta::define_enum` and `enumerator_spec`.
- GCC 16.2.0: absent. Local probe fails with both names "not a member of std::meta" (V).
- Bloomberg fork: present. Commit 8d4d081152 "define_enum (#263)" landed 2026-03-28, followed by #274, #283, #284, #285, #337. Tests `p4033-define-enum.pass.cpp` and `p4033-define-unscoped-enum.*` use `-freflection-latest` and `#include <meta>`; the call looks like `define_enum(^^Color, {enumerator_spec({.name="Red"}), ...})` (V).
- Upstream Clang 23.1.5: absent (no reflection at all) (V).
- P4033R1's own motivating example is a FIX dictionary: embed the dictionary, parse it in consteval, define a `Tags` enum with annotations, then use `define_aggregate` for message structs. That is the design under evaluation.
- The paper says the limits of `define_aggregate` are described in P3294R2 (V, text of the paper). Token injection (P3294R2, 2024-10-15, syntax `^{...}`) is labelled SG7, needs-revision, C++29 (cplusplus/papers issue #1946). Successors P4380R0 (2026-09-22) and P4380R1 (2026-10-22) "Token Sequence Injection" are implemented only in a Clang prototype build on Compiler Explorer (V). No shipping compiler has it.

## 6. Upstream LLVM (question C)

- Upstream LLVM 23 does not ship P2996 (V). Upstream status page: P2996R13, P3394R4, P3293R3, P3491R3, P3096R12, P3598R0 all "No"; trunk is Clang 24.
- Flag: `-freflection` exists in the driver (`--help`: "Enable C++26 reflection") but compilation reports "argument unused" and `^^int` does not parse (V, probe on 23.1.5).
- Upstreaming status (V via `gh api`):
  - PR #164692 "reflection operator parsing for primitive types", merged 2026-02-06; parsing of `^^` with a `CXXReflectExpr` placeholder only.
  - PR #211653 "implement std::meta::is_type", merged 2026-10-30.
  - Open: #232074 (reflecting arbitrary types and aliases), #236991, #237637, #166287 (P3394 annotations), #188665 (consteval blocks), #238064 (P3540 `#embed` offset).
  - #165195 (expansion statements) closed unmerged, though 23.1 has partial expansion statements from other work.
  - Fork issue #189 "Upstream to LLVM" is open.
- wro.cpp (2026-08-17) says reflection exists only in the Bloomberg fork for Clang and that an upstreaming working group meets (V as a report). LLVM clang-language-wg notes from 2025 show the implementers are cautious (V as a report).
- No dated plan for a usable upstream release was found (U).
- The fork's README says it is experimental and not for production artifacts; default GitHub branch is `purpose`; the `p2996` branch tip is 562409c "Return each instance in attributes_of, similar to annotations (#364)", dated 2026-11-03; base LLVM 21.0.0 (V).

## 7. Section D: projects that build types from `#embed` data with reflection

All read via Exa unless noted. None gave measurements of multi-MB consteval parsing.

| Project | What it does | Compiler | Source |
|---|---|---|---|
| Barry Revzin, "Reflecting JSON into C++ Objects" (2025-06-26) | `#embed` JSON, parse in consteval, `define_aggregate`; uses a `substitute` trick to deduplicate identical types | Reflection-capable compilers of 2025 (fork/EDG) | https://brevzin.github.io/c++/2025/06/26/json-reflection/ |
| Daniel Lemire, "Parsing JSON at compile time with C++26 static reflection" (2026-06-14) | `simdjson::compile_time::parse_json<json_data>()` over `#embed`ed data; needs `SIMDJSON_STATIC_REFLECTION=1` | GCC 16, `-std=c++26 -freflection` | https://lemire.me/blog/2026/06/14/parsing-json-at-compile-time-with-c26-static-reflection/ ; https://github.com/simdjson/simdjson ; simdjson `p2996/README.md` |
| wro.cpp, "Parsing your config file before the program exists" (2026-10-17) | `#embed` config + reflection to build typed config | GCC 16 | https://wrocpp.github.io/posts/embed-reflect-config/ |
| wro.cpp, reflection compile-time cost | The measurements in section 3.3 | GCC 16.1.1 | https://wrocpp.github.io/posts/reflection-compile-time-cost/ |
| cppnext.com post (2026-06-02) | `#embed` plus reflection | not recorded (U) | cppnext.com |
| 4diac-forte Discussion #928 (2026-05-10) | Proposal: CMake manifest + `#embed` + consteval XML parse. Mentions a non-existent `inject_class`; a commenter notes `define_aggregate` needs an incomplete type | n/a (discussion) | github.com/eclipse-4diac/4diac-forte discussion 928 |
| Steve Downey, JSON at compile time (seen via Andreas Fertig's blog) | consteval JSON parse | fork | Fertig blog (U on exact URL) |
| P4033R1 | FIX dictionary example (see section 5) | fork | https://wg21.link/p4033 |
| i-machine blog (2026-05-15) | GCC 16 reflection, `REGISTER_TOOL`; reports ops-limit trouble | GCC 16 | blog (U on exact URL) |
| P1040R5 (std::embed) | `#embed` timings on GCC: 4 MB in 0.300 s, 40 MB in 1.069 s, versus xxd-generated arrays at 23.6 s for 4 MB. Embedding only, not parsing | GCC | https://wg21.link/p1040 |

Measured costs found: the numbers in sections 3.1-3.3 (mine and third-party). Nothing found for parsing an XML/Orchestra-sized file (hundreds of KB to a few MB) with reflection building hundreds of types. That is the main unknown.

## 8. Design implications

1. Types by `define_aggregate`: possible on GCC 16.2 and the fork; impossible on Clang 23.
2. Enums (for tags): possible only on the fork. On GCC 16.2 they would have to be constants in a generated `constexpr` table or `static_assert`-checked values, not an enum type.
3. A consteval parser must avoid `std::map` on GCC 16.2 (use sorted vectors / flat structures). `std::vector` and `std::string` are fine.
4. Parsing megabytes needs raised limits: GCC `-fconstexpr-ops-limit`, `-fconstexpr-loop-limit`; Clang `-fconstexpr-steps=0`. Compile time is per TU and not cached; keep the generated-type definitions in one header/module that every TU includes only once, or precompile.
5. Reflection plus `#embed` is portable only across GCC 16 and the fork, and the fork is experimental and based on LLVM 21. A build tool that writes headers works with all three compilers, including Clang 23 with no reflection. A hybrid (build tool for enums and the data tables, reflection only where it saves code) is possible but I did not test it.

## 9. Tools that ran / failed

Ran:
- Exa `web_search_exa` and `web_fetch_exa` (blogs, WG21 papers, CMake Discourse, HN, GitHub pages)
- `gh` CLI (`gh api` for PRs, commits, issues; `gh search prs`)
- `curl --compressed` (GCC and Clang manuals, status pages, release notes, fork README/P2996.md/Options.td)
- Local compiler probes: `g++-16` 16.2.0, Homebrew `clang++` 23.1.5, with `-fsyntax-only` and timing
- ToolSearch (to load the Exa and Firecrawl tools)

Failed:
- Firecrawl `firecrawl_search`: "Insufficient credits". Not retried.
- clion MCP server: ECONNREFUSED (not needed).

Not used:
- Context7 (library docs were not needed for compiler status questions; its absence means nothing here was cross-checked against it).
- Last30Days.
- The fork itself was not built locally; fork claims come from its source, README and tests at the pinned commit, not from running it.
