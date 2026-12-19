# meadow

[![MacOS 10.15/11.0/26.0, Windows 2025, Ubuntu 26.04/gcc16](https://github.com/tamaskenez/meadow/actions/workflows/ci.yml/badge.svg?branch=master)](https://github.com/tamaskenez/meadow/actions/workflows/ci.yml?query=branch%3Amaster)

A C++ utility library covering the various areas our ongoing projects have needed.

Development started with the core header `<meadow/cppext.h>`, which collects what is painfully missing from the language
and the STL. Today the library also contains generic C++ utilities, language and STL extensions, and specialized
functions for areas like MATLAB-style numerics, SDL and DSP.

## Requirements and dependencies

- C++23 (C++26 with GCC, for `std::inplace_vector`), CMake 3.31 or newer. These can be lowered with minor changes if
  needed.
- Tested on macOS (Apple Clang, down to the macOS 10.15 deployment target), Linux (GCC) and Windows (MSVC).

All third-party dependencies are optional. Each one has a CMake option `MEADOW_WITH_<NAME>` (`ON`, `OFF` or `AUTO`) and
the code sees the result as the macro `MEADOW_HAS_<NAME>` (0 or 1). When meadow is the top-level project the default is
`ON`, when it's added to another project it's `AUTO` (used if found).

| Dependency | What it enables |
|---|---|
| Abseil (`ABSL`) | absl's `CHECK`/`DCHECK`/`LOG` (otherwise built-in `CHECK`/`DCHECK` which ignore `<< message`), `TRY_OR_FAIL` |
| Eigen (`EIGEN`) | `matlab::polyfit`, `extremumOfParabola` |
| SDL3 (`SDL`) | everything under `sdl/` |
| SDL3_mixer (`SDL_MIXER`) | `sdl_unique_ptr` for mixer types, `get_extensions_for_mix_decoders` |
| Boost (`BOOST`) | `matlab::kaiser` where the standard library lacks `std::cyl_bessel_i` |
| magic_enum (`MAGIC_ENUM`) | `enum.h` |
| fmt (`FMT`) | `format`/`print` where the standard library lacks a usable `std::format` (e.g. libc++ before macOS 13.3) |

## Building

The dependencies are installed with [Conan 2](https://conan.io) into `id/`, which is also the default
`CMAKE_PREFIX_PATH`:

```sh
./1_build_conan.sh            # conan install for Debug and Release, see conanfile.txt
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build
```

The tests (`*_test.cpp`, next to the sources they test) use GoogleTest; turn them off with `-DBUILD_TESTING=OFF`.

## Using it in a project

The consuming project must provide the dependencies it wants meadow to use, preferably via Conan. Add meadow
as a subdirectory and link the `meadow::meadow` target. Headers are included with the `meadow/` prefix:

```cmake
add_subdirectory(meadow)
target_link_libraries(my_app PRIVATE meadow::meadow)
```

```cpp
#include <meadow/cppext.h>
#include <meadow/math.h>
```

Most headers build on `cppext.h`, which brings common `std` names into the global namespace (there's
an opt-out, see below).

## API overview

### Language extensions: `cppext.h`

The foundation the rest of the library is written with.

- **Global names:** `using std::vector`, `string`, `span`, `optional`, `expected`, `variant`, `format`, `println`, ...
  and the namespace aliases `chr`, `fs`, `num`, `ra`, `vi`, `this_thread`. Define `MEADOW_NO_USING_STD` to opt out.
  The float math functions (`sqrt`, `floor`, ...) are pulled in too, so `float` arguments don't silently go to the
  `double` C functions.
- **Checks/macros:** `CHECK(cond)`, `DCHECK(cond)` (absl's if available, otherwise built-in fallbacks), `NODIS`,
  `UNUSED`, `MOVE(x)`, `NOP`, `BEGIN_END(c)`, `HOLDS(variant, Type)`.
- **Checked numeric conversions** (Zig-inspired casts, assert on out-of-range values instead of undefined behaviour):
  - float → int: `ifloor<R>`, `iround<R>`, `iceil<R>`, and the `try_` versions returning `optional`;
  - int → int: `iicast<To>`; signedness: `scast`, `ucast`, `uscast`, `sucast`;
  - explicit, warning-free casts: `ffcast<To>` (float → float), `ifcast<To>` (int → float);
  - `signed_subtract(x, y)` for any mix of integer types.
- **Variants:** `overloaded{...}`, `switch_variant(v, lambdas...)`.
- **Ranges:** `indices_of(c)`, `vi_iota<R>(b, e)`, a `views::enumerate` backport, `remove_prefix`/`remove_postfix`,
  `without_prefix`/`without_postfix` for spans.
- **`std::expected` helpers:** `TRY_OR_RETURN_UNEXPECTED`, `TRY_ASSIGN_OR_RETURN_UNEXPECTED`, `TRY_OR_RUNTIME_ERROR`,
  `TRY_OR_FAIL`.
- **Hashing:** `hash_value`, `hash_combine`, `hash_range`, `std::hash<std::pair>`.
- **Misc:** `try_fopen`, `to_void_ptr`.

### Small utilities

| Header | Contents |
|---|---|
| `compat.h` | `compat::format`, `print`, `println`: `std::` where available, fmt otherwise (`cppext.h` makes them the unqualified `format`, ...) |
| `array.h` | `AF2`..`AF4`, `AD2`..`AD4`, `AI2`..`AI4`: small `array<float/double/int, N>` aliases |
| `span.h` | `span_from_data_size`, `mdspan_using_data_and_size`, `mdspan_from_data_size_stride` |
| `vector.h` | `erase_with_back`: O(1) unordered erase |
| `ring.h` | `SaturatingRingVector<T, N>`: preallocated ring buffer keeping the last N items |
| `inplace_vector.h` | `std::inplace_vector`: the standard one if available, otherwise a vendored implementation |
| `unique_token.h` | `unique_token`: movable, non-copyable member that tracks whether its owner was moved from |
| `evariant.h` | `EVARIANT_DECLARE_E_V`, `EVARIANT_CASE`: a variant with a parallel enum, to `switch` on the alternatives |
| `enum.h` | `Flags<E>`: a set of scoped-enum flags; `enum_cast_from_any_int`, `enum_cast_from_round_float` (magic_enum) |
| `ranges.h` | `range_plus_equals`, `range_minus_equals`, `range_multiply_equals`, `range_divide_equals`: element-wise ops |
| `string.h` | `expected_from_all_chars` (`from_chars` that must consume the whole string), `toupper(string_view)` |
| `errno.h` | `strerrno_or_int`: a description of an `errno` value |
| `file.h` | `read_file_to_string`, `write_string_to_file`, returning `expected` |
| `filesystem.h` | `try_temp_directory_path` |

### Math: `math.h`

- Integer division with a chosen rounding: `divide_and_floor`, `divide_and_ceil`, `divide_and_round_upwards`,
  `divide_and_round_away`; `modulo` (in `[0, y)`, also for negative `x`); `is_even`, `is_odd`, `sgn`, `square`.
- Ranges and comparisons: `in_cc_range`, `in_co_range`, `in_oo_range`, `equal_epsilon` (scalars and spans),
  `round_to_digits`, `minus_round`, `floor_frac`, `ifloor_frac`.
- `regspace(begin, step, end)`: like MATLAB's `begin:step:end`, robust to rounding at the end.
- `extremum_of_parabola(ym1, y0, yp1)`: peak interpolation from three samples; `extremumOfParabola` fits a parabola to
  any number of points (Eigen).
- `RunningStat`: streaming count, mean, min, max, variance and standard deviation.

### Rational numbers: `rational.h`

`Rational`: an exact fraction with `int64_t` numerator and denominator, for example for note durations and positions
on a beat grid. It's based on `boost::rational`, but overflow, a zero denominator and division by zero fail like
`CHECK` in every build instead of being undefined behaviour or throwing. Values are always normalized, and comparison
can't overflow. It works with integers on either side of the operators, `constexpr`, `format` (`"3/8"`), streams and
`std::hash`.

### MATLAB-style numerics: `matlab.h`, `matlab_signal.h`, `matlab_statistics.h`

Functions in the `matlab` namespace that behave like their MATLAB counterparts, which makes porting MATLAB prototypes
straightforward.

- **General:** `linspace`, `logspace`, `interp1`, `nextpow2`, `mean`, `sum`, `rad2deg`, `deg2rad`, `datenum`.
- **Polynomials:** `polyval`, `polyder` (also allocation-free), `polyfit1`, `polyfit` (Eigen), `real_roots2`.
- **Statistics:** `var`, `std`, `cov`, `corr`.
- **Signal processing:**
  - `mag2db`, `db2mag`, `pow2db`, `db2pow`;
  - windows: `blackman`, `gausswin`, `hann_poisson`, `kaiser`, `sinc`, and `*_fn` versions returning the window
    function itself;
  - filters: `butter` (Butterworth low/high/band-pass/stop, as `TransferFunctionCoeffs`), `freqz`, `bilinear`.
- **Output:** `save_ascii` writes vectors or matrices (`MatrixReader`) in a format MATLAB's `load` reads.

### Statistics and finance

- `iosr_statistics_quantile.h`: `iosr::statistics::quantile`, weighted quantiles with three Hyndman-Fan methods
  (`HyndmanFanMethodType`: R-4, R-7, R-8), ported from the IoSR MATLAB toolbox.
- `finance.h`: `sharpe`, the Sharpe ratio with arithmetic or geometric excess returns.

### Audio and DSP

- `music.h`: `hz2midi`, `midi2hz`, `ratio2semitones`, `semitones2ratio`, `midi_note_name_to_number` (`"C#4"` → 61).
- `dsp/PowerFilterBank.h`: a bank of logarithmically spaced Butterworth band-pass filters with a running power
  estimate per band, for spectrum analyzers and level meters. Real-time safe: it allocates only when constructed,
  and processes several bands at once (SIMD-friendly).
- `dsp/quantile_lod.h`: levels of detail for waveform display. For each downsampled position it computes the
  quantiles of a weighted window around it. There is a straightforward reference implementation, a fast multithreaded
  one that can compute tiles independently, and an approximation through stochastic decimation for high levels.

### Physics: `physics.h`

`integrate_newton_dynamics`: one time step of position and velocity, given an acceleration function, with a choice of
integrator (`NewtonDynamicsIntegrator`: Euler, semi-implicit Euler, velocity Verlet, Runge-Kutta 2 and 4).

### Reactive state: `rse/ReactiveStateEngine.h`

`ReactiveStateEngine` manages a reactive graph of values and derived, lazily computed, versioned variables. It was
designed to hold the entire state of an interactive application, where recomputing everything each time the user
changes a setting would be wasteful. Changing a value only marks the computed variables downstream of it dirty; their
updater functions are called when their values are next needed.

The design is as lightweight as possible: `rse::Value<T>` and `rse::Computed<T>` are standalone class templates that
communicate through a single, central `ReactiveStateEngine` object instantiated by the user. The engine also discovers
the dependencies automatically and dynamically. Undo/redo support is coming.

```cpp
struct State {
    ReactiveStateEngine engine; // Must precede the nodes.
    rse::Value<int> a, b;
    rse::Computed<int> c;
} state;

state.c.register_updater([&state] { return state.a.get() + state.b.get(); });
state.a.set(1);
state.b.set(2);
println("c: {}", state.c.get()); // 3
```

The same model is the core of several well-known frameworks: dependencies are recorded automatically while a derived
value is computed, invalidation is pushed downstream, and recomputation is pulled lazily.

- Swift: the [Observation](https://developer.apple.com/documentation/observation) framework (`@Observable`), one of
  the closest relatives. While a SwiftUI view's `body` runs, `withObservationTracking` records which properties of
  `@Observable` objects it reads. A change to any of them invalidates the view, and the body is re-evaluated on the
  next update.
- JavaScript: [Knockout.js](https://knockoutjs.com) computed observables, which popularized it, then
  [MobX](https://mobx.js.org) computed values, [Vue](https://vuejs.org/guide/essentials/computed)'s `computed`, and the
  signals of [SolidJS](https://www.solidjs.com), [Preact](https://preactjs.com/guide/v10/signals/) and
  [Angular](https://angular.dev/guide/signals). There is also a
  [TC39 proposal](https://github.com/tc39/proposal-signals) to standardize signals in the language.
- Rust: [Salsa](https://github.com/salsa-rs/salsa), the incremental computation engine of rust-analyzer. It also uses
  revision numbers to decide what is out of date, like the timestamps here.
- Spreadsheets, where a formula cell is a computed node.

JUCE's [`ValueTree`](https://docs.juce.com/master/classValueTree.html) is related but different: it's an observable tree
of properties, and listeners are notified synchronously of each change. Nothing records what a derived value depends
on, so the listeners have to be wired up and the derived values updated by hand. That bookkeeping is what
`ReactiveStateEngine` automates.

### SDL3: `sdl/`

- `sdl.h`:
  - `sdl_unique_ptr<T>`: a `unique_ptr` calling the right `SDL_Destroy*` for windows, renderers, textures, surfaces,
    palettes, GPU devices, audio streams and SDL_mixer objects;
  - `CHECK_SDL(call)`, `EXPECT_SDL(call)`: check an SDL call's result and log `SDL_GetError()` with the location;
  - events: `sdl_event_cast<T>` for typed access to events, `push_sdl_user_event_any` / `sdl_user_event_cast`
    to send any C++ value through the event queue, `sdl_get_event_description`;
  - `sdl_clock`: a `std::chrono` clock on `SDL_GetTicksNS`;
  - diagnostics: `sdl_get_render_drivers`, `sdl_enumerate_properties`, `sdl_get_property_as_string`,
    `get_sdl_renderer_info`, `get_extensions_for_mix_decoders`.
- `SDLApp.h` and `sdl_main.h`: SDL's main callbacks as a class. Derive from `SDLApp`, implement
  `make_sdl_app(argc, argv)` and include `sdl_main.h` in one source file.

### Vendored third-party code

`inplace_vector.h` (Gonzalo Brito Gadeschi's `std::inplace_vector`), `dynamic_bitset.h` (`sul::dynamic_bitset`),
`lewissbaker_generator.h` (a `std::generator` implementation).

## Documentation

- The headers document each function's contract.
- [`doc/test_plan.md`](doc/test_plan.md): an inventory of all constructs, in dependency order, with their tests.
