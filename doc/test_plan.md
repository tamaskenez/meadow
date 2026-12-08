# Test plan: inventory of constructs

All functions, types and macros in `src/meadow`, in dependency order: every construct comes **after** everything it
depends on. Writing tests in this order means each test only relies on constructs that already have tests.

- **Depends on** lists project constructs only (not the standard library or third-party libraries). Numbers refer to
  the `#` column.
- **Existing tests** lists the current `Suite.test` cases that exercise the construct directly. `—` means none yet.
- Constructs in anonymous namespaces and private members are listed with *(internal)*: test them through the public
  construct that uses them.
- Dependency cycles inside one class (e.g. mutually recursive members) are listed together as one entry.

## Layer 0: no project dependencies

| # | Construct | Kind | Where | Depends on | Existing tests |
|---|-----------|------|-------|------------|----------------|
| 1 | `std::inplace_vector` (vendored, Gonzalo Brito Gadeschi) | class template | `detail/inplace_vector_impl.h` | — | ✅ Done: `inplace_vector.*` (32 tests converted from the author's tests; only built without `__cpp_lib_inplace_vector`) |
| 2 | `inplace_vector.h` selection: `<inplace_vector>` if `__cpp_lib_inplace_vector`, else #1 | header switch | `inplace_vector.h` | 1 | ✅ Done (through `inplace_vector.*`) |
| 3 | `sul::dynamic_bitset` (vendored, pinam45, unused in the project) | class template | `dynamic_bitset.h` | — | ✅ Done: relies on upstream's tests (v1.3.3) |
| 4 | `std::generator` (vendored, Lewis Baker, unused in the project) | class template | `lewissbaker_generator.h` | — | — (vendored) |
| 5 | `eigen_dense.h` (Eigen include with warnings suppressed) | header wrapper | `eigen_dense.h` | — | — |
| 6 | `compat::format_string` | alias | `compat.h` | — | — |
| 7 | `compat::detail::Format`, `compat::format` | function object / using | `compat.h` | 6 | `compat.format`, `compat.unqualified_call_with_std_arguments` |
| 8 | `compat::detail::Print`, `compat::print` | function object / using | `compat.h` | 6 | `compat.print` |
| 9 | `compat::detail::Println`, `compat::println` | function object / using | `compat.h` | 6 | — |
| 10 | `detail::is_float_in_int_range`, `detail::float_to_int_cast_core` | function templates | `detail/float_to_int_cast_core.h` | — | (via `cppext.ifloor_iround_iceil_more`, `cppext.ifloor_iround_iceil_out_of_range_asserts`, `cppext.try_ifloor_iround_iceil`; upper bound fixed: `max()` of 64-bit types (and 32-bit with `float`) rounded up to 2^N and was accepted) |
| 11 | `AF2`, `AF3`, `AF4`, `AI2`, `AI3`, `AI4`, `AD2`, `AD3`, `AD4` | type aliases | `array.h` | — | — |
| 12 | `span_from_data_size` | function template | `span.h` | — | ✅ Done: `span.span_from_data_size_vector`, `span.span_from_data_size_const_and_empty`, `span.span_from_data_size_array_string_and_signed_size` |
| 13 | `mdspan_using_data_and_size` | function template | `span.h` | — | ✅ Done: `span.mdspan_using_data_and_size` |
| 14 | `mdspan_from_data_size_stride` | function template | `span.h` | — | ✅ Done: `span.mdspan_from_data_size_stride` |
| 15 | `erase_with_back` | function template | `vector.h` | — | ✅ Done: `vector.erase_with_back_middle_moves_last_into_place`, `vector.erase_with_back_first_and_last`, `vector.erase_with_back_single_element`, `vector.erase_with_back_until_empty`, `vector.erase_with_back_move_only` |
| 16 | `SaturatingRingVector<T, N>` (`push_back` ×2, `emplace_back`) | class template | `ring.h` | — | `ring.emplace_back_fills_then_wraps`, `ring.push_back_then_emplace_back`, `ring.emplace_back_multiple_arguments` |
| 17 | `unique_token` | class | `unique_token.h` | — | ✅ Done: `unique_token.default_is_valid`, `unique_token.invalidate`, `unique_token.move_construct`, `unique_token.move_assign`, `unique_token.self_move_assign_keeps_state`, `unique_token.resource_pattern_releases_once` |
| 18 | `EVARIANT_DECLARE_E_V` (generates `V`, `E`, `enum_of`) | macro | `evariant.h` | — | ✅ Done: `evariant.T1`, `evariant.T2`, `evariant.enum_of_follows_index`, `evariant.builtin_alternative` |
| 19 | `EVARIANT_CASE` | macro | `evariant.h` | 18 | ✅ Done: `evariant.T1`, `evariant.T2`, `evariant.case_gives_mutable_reference`, `evariant.case_on_const_variant`, `evariant.builtin_alternative` |
| 20 | `strerrno_or_int` | function | `errno.h` | — | ✅ Done: `test_errno.strerrno_or_int`, `test_errno.strerrno_or_int_more_values`, `test_errno.strerrno_or_int_aliases` |
| 21 | `expected_from_all_chars` | function template | `string.h` | — | ✅ Done: `string.expected_from_all_chars_int`, `string.expected_from_all_chars_other_types` |
| 22 | `toupper(std::string_view)` | function | `string.h` | — | ✅ Done: `string.toupper`, `string.toupper_non_ascii` |
| 23 | `DEFINE_RANGE_COMPOUND_ASSIGNMENT_OPERATOR` (#undef'd after use) | macro | `ranges.h` | — | ✅ Done: (via 24–27) |
| 24 | `range_plus_equals` | function template | `ranges.h` | 23 | ✅ Done: `ranges.plus_equals`, `ranges.mixed_element_types_and_empty` |
| 25 | `range_minus_equals` | function template | `ranges.h` | 23 | ✅ Done: `ranges.minus_equals` |
| 26 | `range_multiply_equals` | function template | `ranges.h` | 23 | ✅ Done: `ranges.multiply_equals`, `ranges.mixed_element_types_and_empty` |
| 27 | `range_divide_equals` | function template | `ranges.h` | 23 | ✅ Done: `ranges.divide_equals`, `ranges.mixed_element_types_and_empty` |
| 28 | `ratio2semitones` | function template | `music.h` | — | ✅ Done: `music.ratio2semitones`, `music.conversions_accept_integer_and_float_arguments`, `music.conversions_round_trip` |
| 29 | `semitones2ratio` | function template | `music.h` | — | ✅ Done: `music.semitones2ratio`, `music.conversions_accept_integer_and_float_arguments`, `music.conversions_round_trip` |
| 30 | `hz2midi` | function template | `music.h` | 28 | ✅ Done: `music.hz2midi`, `music.conversions_accept_integer_and_float_arguments`, `music.conversions_round_trip` |
| 31 | `midi2hz` | function template | `music.h` | 29 | ✅ Done: `music.midi2hz`, `music.conversions_accept_integer_and_float_arguments`, `music.conversions_round_trip` |
| 32 | `musical_note_letter_to_semitones_from_c` | function | `music.h` | — | ✅ Done: `music.musical_note_letter_to_semitones_from_c`, `music.musical_note_letter_to_semitones_from_c_all_german_letters` |
| 33 | `midi_note_name_to_number` | function | `music.h` | 32 | ✅ Done: `music.midi_note_name_to_number`, `music.midi_note_name_to_number_more`, `music.midi_note_name_to_number_case_insensitive`, `music.midi_note_name_to_number_rejects_out_of_range` |
| 34 | `NewtonDynamicsIntegrator` | enum | `physics.h` | — | (via 36) |
| 35 | `detail::add_to_itself` | function template | `physics.h` | — | (via 36) |
| 36 | `integrate_newton_dynamics` | function template | `physics.h` | 34, 35 | `physics.integrators_spring_mass_*` (4 tests) |
| 37 | `matlab::mag2db` | function template | `matlab_signal.h` | — | ✅ Done: `matlab_signal.mag2db`, `matlab_signal.db_conversions_*` (4 tests) |
| 38 | `matlab::pow2db` | function template | `matlab_signal.h` | — | ✅ Done: `matlab_signal.pow2db`, `matlab_signal.db_conversions_*` (4 tests) |
| 39 | `matlab::db2mag` | function template | `matlab_signal.h` | — | ✅ Done: `matlab_signal.db2mag`, `matlab_signal.db_conversions_*` (4 tests) |
| 40 | `matlab::db2pow` | function template | `matlab_signal.h` | — | ✅ Done: `matlab_signal.db2pow`, `matlab_signal.db_conversions_*` (4 tests) |
| 41 | `matlab::FilterType::LowPass`, `HighPass`, `BandPass`, `BandStop`, `V` | structs / variant alias | `matlab_signal.h` | — | ✅ Done: plain data, through the `matlab_signal.butter_*` tests |
| 42 | `matlab::TransferFunctionCoeffs` (`b_as_static_span`, `a_as_static_span`) | struct | `matlab_signal.h` | — | ✅ Done: `matlab_signal.transfer_function_coeffs_static_span` |
| 43 | `matlab::rectwin_fn` | function | `matlab_signal.h` | — | ✅ Done: `matlab_signal.rectwin_fn`, `matlab_signal.rectwin_fn_outside_window` |
| 44 | `matlab::detail::sinc_pi` | function | `matlab_signal.cpp` | — | ✅ Done: through `matlab_signal.sinc`, `matlab_signal.sinc_symmetry_and_known_values`, `matlab_signal.sinc_series_threshold` |
| 45 | `SDLApp` (abstract: `SDL_AppIterate`, `SDL_AppEvent`, `SDL_AppQuit`) | class | `sdl/SDLApp.h` | — | ✅ Done: `sdl_main.init_failure`, `sdl_main.callbacks_forward_to_app` (with a fake `SDLApp`) |
| 46 | `make_sdl_app` (declared, implemented by the consumer) | function declaration | `sdl/sdl_main.h` | 45 | ✅ Done: `sdl_main.init_failure`, `sdl_main.callbacks_forward_to_app` (the test defines it) |
| 47 | `SDL_AppInit`, `SDL_AppIterate`, `SDL_AppEvent`, `SDL_AppQuit` (SDL callbacks) | inline functions | `sdl/sdl_main.h` | 45, 46 | ✅ Done: `sdl_main.init_failure`, `sdl_main.callbacks_forward_to_app` (`SDL_MAIN_HANDLED`, no SDL needed) |
| 48 | `sdl_clock` (`now`, `from_ticks_ns`, `duration_from_seconds`, `is_steady`) | class (clock) | `sdl/sdl.h` | — | ✅ Done: `sdl_clock.from_ticks_ns`, `sdl_clock.duration_from_seconds`, `sdl_clock.now_uses_sdl_ticks` |
| 49 | `SDLGPUDeviceInfo` | struct | `sdl/sdl.h` | — | — (plain data, test through `get_sdl_renderer_info`, 225) |
| 50 | `SDLRendererInfo` | struct | `sdl/sdl.h` | 49 | — (plain data, test through `get_sdl_renderer_info`, 225) |

## Layer 1: `cppext.h` (the prelude used by everything else)

| # | Construct | Kind | Where | Depends on | Existing tests |
|---|-----------|------|-------|------------|----------------|
| 51 | Namespace aliases `chr`, `fs`, `num`, `ra`, `this_thread`, `vi` | namespace aliases | `cppext.h` | — | — |
| 52 | Global `using std::...` declarations (`MEADOW_NO_USING_STD` opt-out), incl. `format`/`print`/`println` and float math overloads | using-declarations | `cppext.h` | 7, 8, 9 | `compat.unqualified_call_with_std_arguments` |
| 53 | `BEGIN_END` | macro | `cppext.h` | — | — |
| 54 | `MOVE` | macro | `cppext.h` | — | — |
| 55 | `meadow_inline_void_function_with_empty_body`, `NOP` | function / macro | `cppext.h` | — | — |
| 56 | `UNUSED` | macro | `cppext.h` | — | — |
| 57 | `NODIS` | macro | `cppext.h` | — | — |
| 58 | `MEADOW_PP_CAT_II`, `MEADOW_PP_CAT_I`, `MEADOW_PP_CAT` | macros | `cppext.h` | — | ✅ Done: `cppext.PP_CAT` |
| 59 | `MEADOW_PP_STRINGIZE_I`, `MEADOW_PP_STRINGIZE_A`, `MEADOW_PP_STRINGIZE` | macros | `cppext.h` | — | ✅ Done: `cppext.PP_STRINGIZE` |
| 60 | `HOLDS` | macro | `cppext.h` | — | ✅ Done: `cppext.HOLDS` |
| 61 | `meadow_check_failed_handler`, `detail::CheckFailed` (without absl) | function / class | `cppext.h` / `.cpp` | 52 | ✅ Done (via 62; run without absl locally, CI always has absl) |
| 62 | `CHECK`, `DCHECK` (without absl: 61 through `detail::CheckFailed`, `<< message` is accepted and ignored, `DCHECK` is compiled but not evaluated with `NDEBUG`; with absl: absl's) | macros | `cppext.h` | 61 | ✅ Done: `cppext.CHECK_passes`, `DCHECK_is_not_evaluated_with_NDEBUG`, `cppextDeathTest.CHECK_fails` |
| 63 | `overloaded` + deduction guide | struct template | `cppext.h` | — | (via 64) |
| 64 | `switch_variant` | function template | `cppext.h` | 63 | — |
| 65 | `indices_of` | function | `cppext.h` | — | ✅ Done: `cppext.indices_of` |
| 66 | `std::ranges::views::enumerate` backport (only without `__cpp_lib_ranges_enumerate`) | function template | `cppext.h` | — | ✅ Done: `cppext.enumerate`, `cppext.enumerate_index_type`, `cppext.enumerate_sized_common` |
| 67 | `ifloor`, `iround`, `iceil` | function templates | `cppext.h` | 10, 52 | ✅ Done: `cppext.ifloor`, `cppext.iround`, `cppext.iceil`, `cppext.ifloor_iround_iceil_more`, `cppext.ifloor_iround_iceil_out_of_range_asserts` |
| 68 | `detail::try_float_to_int_cast_core` | function template | `cppext.h` | 10 | ✅ Done (via 69) |
| 69 | `try_ifloor`, `try_iround`, `try_iceil` | function templates | `cppext.h` | 68, 52 | ✅ Done: `cppext.try_ifloor_iround_iceil` |
| 70 | `iicast` | function template | `cppext.h` | — | ✅ Done: `cppext.iicast`, `cppext.iicast_out_of_range_asserts` |
| 71 | `ffcast` | function template | `cppext.h` | — | ✅ Done: `cppext.ffcast` |
| 72 | `ifcast` | function template | `cppext.h` | — | ✅ Done: `cppext.ifcast` |
| 73 | `uscast` | function template | `cppext.h` | — | ✅ Done: `cppext.uscast`, `cppext.signedness_casts_out_of_range_assert` |
| 74 | `sucast` | function template | `cppext.h` | — | ✅ Done: `cppext.sucast`, `cppext.signedness_casts_out_of_range_assert` |
| 75 | `scast` | function template | `cppext.h` | — | ✅ Done: `cppext.scast`, `cppext.signedness_casts_out_of_range_assert` |
| 76 | `ucast` | function template | `cppext.h` | — | ✅ Done: `cppext.ucast`, `cppext.signedness_casts_out_of_range_assert` |
| 77 | `TRY_OR_FAIL` (absl only; `void` specialization) | function template | `cppext.h` | 54, 57 | ✅ Done: `cppext.TRY_OR_FAIL`, `cppext.TRY_OR_FAIL_dies_with_error_message` (absl builds only) |
| 78 | `TRY_OR_RUNTIME_ERROR` (`void` specialization) | function template | `cppext.h` | 54, 57 | ✅ Done: `cppext.TRY_OR_RUNTIME_ERROR` |
| 79 | `TRY_OR_RETURN_UNEXPECTED` | macro | `cppext.h` | — | ✅ Done: `cppext.TRY_OR_RETURN_UNEXPECTED` |
| 80 | `_MEADOW_TRY_ASSIGN_OR_RETURN_UNEXPECTED_CORE` | macro | `cppext.h` | — | ✅ Done (via 81) |
| 81 | `TRY_ASSIGN_OR_RETURN_UNEXPECTED` | macro | `cppext.h` | 58, 80 | ✅ Done: `cppext.TRY_ASSIGN_OR_RETURN_UNEXPECTED` |
| 82 | `hash_value` | function template | `cppext.h` | — | ✅ Done: `cppext.hash_value` |
| 83 | `hash_combine` | function template | `cppext.h` | 82 | ✅ Done: `cppext.hash_combine` |
| 84 | `hash_range(first, last)`, `hash_range(seed, first, last)` | function templates | `cppext.h` | 83 | ✅ Done: `cppext.hash_range` |
| 85 | `std::hash<std::pair<A, B>>` | class template specialization | `cppext.h` | 82, 83 | ✅ Done: `cppext.hash_pair` |
| 86 | `remove_prefix`, `remove_postfix` | function templates | `cppext.h` | 73 | ✅ Done: `cppext.remove_prefix`, `cppext.remove_postfix`, `cppext.remove_prefix_postfix_const_and_empty`, `cppext.remove_prefix_postfix_out_of_range_asserts` |
| 87 | `without_prefix`, `without_postfix` | function templates | `cppext.h` | 86 | ✅ Done: `cppext.without_prefix_postfix`, `cppext.remove_prefix_postfix_out_of_range_asserts` |
| 88 | `vi_iota` | function template | `cppext.h` | 51, 70 | ✅ Done: `cppext.vi_iota`, `cppext.vi_iota_out_of_range_asserts` |
| 89 | `to_void_ptr` | function template | `cppext.h` | — | ✅ Done: `cppext.to_void_ptr` |
| 90 | `detail::signed_subtract_core` | function | `cppext.h` | — | ✅ Done (via 91) |
| 91 | `signed_subtract` | function template | `cppext.h` | 70, 90 | ✅ Done: `cppext.signed_subtract`, `cppext.signed_subtract_result_type_and_64_bit`, `cppext.signed_subtract_overflow_asserts` |
| 92 | `try_fopen` | function | `cppext.h` / `.cpp` | 52, 57 | ✅ Done: `cppext.try_fopen` |

## Layer 2: small modules built on `cppext.h`

| # | Construct | Kind | Where | Depends on | Existing tests |
|---|-----------|------|-------|------------|----------------|
| 93 | `IfMissing` | enum | `file.h` | — | — |
| 94 | `read_file_to_string` | function | `file.h` / `.cpp` | 51, 52, 57, 70, 93 | — |
| 95 | `write_string_to_file` | function | `file.h` / `.cpp` | 51, 52, 57, 70 | ✅ Done: `file.write_string_to_file_and_read_back`, `file.write_string_to_file_errors` |
| 96 | `try_temp_directory_path` | function | `filesystem.h` / `.cpp` | 51, 57 | ✅ Done: `filesystem.try_temp_directory_path`, `filesystem.try_temp_directory_path_error` (POSIX only) |
| 97 | `enum_cast_from_any_int` (magic_enum only) | function template | `enum.h` | — | ✅ Done: `enum.enum_cast_from_any_int` |
| 98 | `enum_cast_from_round_float` (magic_enum only) | function template | `enum.h` | 69 | ✅ Done: `enum.enum_cast_from_round_float` |
| 99 | `Flags<E>` (`operator&`, `operator|`, `any`, `all`) (magic_enum only) | class template | `enum.h` | — | ✅ Done: `enum.T1`, `enum.Flags`, `enum.Flags_constexpr` |
| 100 | `operator|(E, E)` → `Flags<E>` | function template | `enum.h` | 99 | ✅ Done: `enum.T1`, `enum.Flags`, `enum.Flags_constexpr` |
| 101 | `square` | function template | `math.h` | — | ✅ Done: `math.square` |
| 102 | `extremum_of_parabola(ym1, y0, yp1)` | function | `math.h` / `.cpp` | — | ✅ Done: `math.extremum_of_parabola`, `math.extremum_of_parabola_more` |
| 103 | `is_even`, `is_odd` | function templates | `math.h` | — | ✅ Done: `math.is_even`, `math.is_odd`, `math.is_even_is_odd_types_and_limits` |
| 104 | `sgn` (floating, signed, unsigned overloads) | function templates | `math.h` | — | ✅ Done: `math.sgn_floating`, `math.sgn_signed_integral`, `math.sgn_unsigned_integral`, `math.sgn_more` |
| 105 | `modulo` (floating, integral overloads) | function templates | `math.h` | — | ✅ Done: `math.modulo_floating_point`, `math.module_integral`, `math.modulo_integral_types_and_limits`, `math.modulo_floating_point_more`, `math.modulo_non_positive_divisor_asserts` (fixed: integral overload overflowed in `x % y + y` and accepted mixed signedness) |
| 106 | `detail::integrals_of_same_signedness` | concept | `math.h` | — | ✅ Done: `math.integer_division_signedness_and_types`, `math.modulo_integral_types_and_limits` |
| 107 | `detail::sign_of_twice_abs_remainder_minus_abs_divisor` | function template | `math.h` | — | ✅ Done (via 109) |
| 108 | `detail::HalfRounding` | enum | `math.h` | — | ✅ Done (via 109) |
| 109 | `detail::divide_and_round_to_nearest` | function template | `math.h` | 107, 108 | ✅ Done (via 111, 112) |
| 110 | `divide_and_floor`, `divide_and_ceil` | function templates | `math.h` | 106 | ✅ Done: `math.divide_and_floor`, `math.divide_and_ceil`, `math.integer_division_*` |
| 111 | `divide_and_round_upwards` | function template | `math.h` | 106, 109 | ✅ Done: `math.divide_and_round_upwards`, `math.integer_division_*` |
| 112 | `divide_and_round_away` | function template | `math.h` | 106, 109 | ✅ Done: `math.divide_and_round_away`, `math.integer_division_*` |
| 113 | `in_cc_range` | function template | `math.h` | — | ✅ Done: `math.in_cc_co_oo_range`, `math.in_range_mixed_signedness`, `math.in_range_invalid_range_asserts` (fixed: mixed-signedness integers compared by value via `detail::range_less[_equal]`) |
| 114 | `in_co_range` | function template | `math.h` | 52 | ✅ Done: `math.in_cc_co_oo_range`, `math.in_range_mixed_signedness`, `math.in_range_invalid_range_asserts` |
| 115 | `in_oo_range` | function template | `math.h` | — | ✅ Done: `math.in_cc_co_oo_range`, `math.in_range_mixed_signedness`, `math.in_range_invalid_range_asserts` |
| 116 | `minus_round` | function template | `math.h` | 52 | ✅ Done: `math.minus_round` |
| 117 | `equal_epsilon(x, y, eps)` | function template | `math.h` | 113 | ✅ Done: `math.equal_epsilon`, `math.equal_epsilon_negative_epsilon_asserts` |
| 118 | `equal_epsilon(span, span, eps)` | function template | `math.h` | 117 | ✅ Done: `math.equal_epsilon_span` |
| 119 | `round_to_digits` | function template | `math.h` | 52, 71 | ✅ Done: `math.round_to_digits` |
| 120 | `regspace` (floating overload) | function template | `math.h` | 67, 72 | ✅ Done: `math.regspace`, `math.regspace_end_with_rounding_error`, `math.regspace_invalid_asserts` (fixed: end dropped when `(end - begin) / step` rounded below an integer, now MATLAB's colon rule via `detail::regspace_num_steps`) |
| 121 | `regspace` (integral overload) | function template | `math.h` | 70 | ✅ Done: `math.regspace`, `math.regspace_integral_types`, `math.regspace_invalid_asserts` |
| 122 | `floor_frac` | function template | `math.h` | 52 | ✅ Done: `math.floor_frac`, `math.floor_frac_more` |
| 123 | `ifloor_frac` | function template | `math.h` | 10, 52 | ✅ Done: `math.ifloor_frac`, `math.ifloor_frac_more`, `math.ifloor_frac_out_of_range_asserts` |
| 124 | `VarianceNorm` | enum | `math.h` | — | ✅ Done (via 125) |
| 125 | `RunningStat` (`operator()`, `reset`, `count`, `mean`, `min`, `max`, `range`, `var`, `stddev`) | class | `math.h` / `.cpp` | 57, 72, 124 | ✅ Done: `math.RunningStat_*` (8 tests) |

## Layer 3: `matlab`, statistics, signal, finance

| # | Construct | Kind | Where | Depends on | Existing tests |
|---|-----------|------|-------|------------|----------------|
| 126 | `MatrixReader<T>` | struct template | `matlab.h` | 54 | ✅ Done: `matlab.MatrixReader` |
| 127 | `matlab::rad2deg`, `matlab::deg2rad` | function templates | `matlab.h` | 51 | ✅ Done: `matlab.rad2deg`, `matlab.deg2rad`, `matlab.rad2deg_deg2rad_more` |
| 128 | `matlab::detail::save_ascii_core` | function | `matlab.h` / `.cpp` | 20, 52, 62, 92 | ✅ Done (via 129: `matlab.save_ascii_error`) |
| 129 | `matlab::save_ascii(path, span)`, `matlab::save_ascii(path, MatrixReader)` | function templates | `matlab.h` | 52, 126, 128 | ✅ Done: `matlab.save_ascii_span`, `matlab.save_ascii_MatrixReader`, `matlab.save_ascii_error` (the MatrixReader overload now takes a `path`, like the span overload) |
| 130 | `matlab::mean<R>(xs)` | function template | `matlab.h` | 51, 62, 72 | ✅ Done: `matlab.mean_int`, `matlab.mean_more`, `matlab.mean_empty_dies` |
| 131 | `matlab::mean(xs)` (floating element type) | function template | `matlab.h` | 130 | ✅ Done: `matlab.mean`, `matlab.mean_more` |
| 132 | `matlab::interp1` | function template | `matlab.h` | 51, 52 | ✅ Done: `matlab.interp1`, `matlab.interp1_more` (fixed: a NaN query returned v[0], now NaN like MATLAB; mixed float/double types didn't compile) |
| 133 | `matlab::nextpow2` | function template | `matlab.h` | 70 | ✅ Done: `matlab.nextpow2_int8_t`, `matlab.nextpow2_uint8_t` (fixed: the loops skipped the last value), `matlab.nextpow2_int`, `matlab.nextpow2_more` |
| 134 | `matlab::sum` | function | `matlab.h` / `.cpp` | 53 | ✅ Done: `matlab.sum` |
| 135 | `matlab::operator/=(vector<double>&, double)` | function | `matlab.h` / `.cpp` | — | ✅ Done: `matlab.divide_assign` |
| 136 | `matlab::polyfit1` | function template (float, double) | `matlab.h` / `.cpp` | 51, 62, 72, 101 | ✅ Done: `matlab.polyfit1`, `matlab.polyfit1_more` |
| 137 | `matlab::polyval` (float, double, complex instantiations) | function template | `matlab.h` / `.cpp` | — | ✅ Done: `matlab.polyval`, `matlab.polyval_more` |
| 138 | `matlab::detail::polyder_noalloc_core` | function template | `matlab.h` / `.cpp` | 62, 72, 88 | ✅ Done (via 139, 140) |
| 139 | `matlab::polyder` | function template | `matlab.h` / `.cpp` | 138 | ✅ Done: `matlab.polyder`, `matlab.polyder_more` |
| 140 | `matlab::polyder_noalloc<N>` | function template | `matlab.h` | 2, 138 | ✅ Done: `matlab.polyder_noalloc`, `matlab.polyder_more` |
| 141 | `matlab::real_roots2` | function template | `matlab.h` / `.cpp` | 2, 101 | ✅ Done: `matlab.roots2`, `matlab.real_roots2_more` (added docs; now supports a zero leading coefficient and uses the cancellation-free formula) |
| 142 | `matlab::polyfit` (Eigen only) | function | `matlab.h` / `.cpp` | 5, 52, 62, 70, 74 | ✅ Done: `matlab.polyfit`, `matlab.polyfit_more` (now guarded by `MEADOW_HAS_EIGEN`) |
| 143 | `matlab::linspace` | function | `matlab.h` / `.cpp` | 72 | ✅ Done: `matlab.linspace`, `matlab.linspace_more` (fixed: n = 1 returned NaN, now {x2} like MATLAB; the last point wasn't always exactly x2, e.g. n = 50) |
| 144 | `matlab::logspace` | function | `matlab.h` / `.cpp` | 52, 72 | ✅ Done: `matlab.logspace`, `matlab.logspace_more` (fixed: same as 143) |
| 145 | `matlab::datenum(local_days)` | function | `matlab.h` / `.cpp` | 51, 72 | ✅ Done: `matlab.datenum`, `matlab.datenum_more` |
| 146 | `matlab::datenum(year_month_day)` | function | `matlab.h` / `.cpp` | 145 | ✅ Done: `matlab.datenum_more`, `matlab.datenum_invalid_date_asserts` |
| 147 | `matlab::datenum(int y, int m, int d)` | function | `matlab.h` / `.cpp` | 70, 146 | ✅ Done: `matlab.datenum`, `matlab.datenum_more`, `matlab.datenum_invalid_date_asserts` |
| 148 | `matlab::normalizationDivisor` *(internal)* | function | `matlab.cpp` | 62, 72 | ✅ Done (via 150, 151: `matlab.cov_var_std_invalid_arguments_die`) |
| 149 | `matlab::DeviationSums`, `matlab::deviationSums` *(internal)* | struct / function | `matlab.cpp` | 62, 101, 131 | ✅ Done (via 150: `matlab.cov_var_std_more`) |
| 150 | `matlab::cov` | function | `matlab.h` / `.cpp` | 148, 149 | ✅ Done: `matlab.cov`, `matlab.cov2`, `matlab.cov_var_std_more`, `matlab.cov_var_std_invalid_arguments_die` |
| 151 | `matlab::var` | function | `matlab.h` / `.cpp` | 101, 131, 148 | ✅ Done: `matlab.var`, `matlab.cov_var_std_more`, `matlab.cov_var_std_invalid_arguments_die` |
| 152 | `matlab::std` | function | `matlab.h` / `.cpp` | 151 | ✅ Done: `matlab.std`, `matlab.cov_var_std_more`, `matlab.cov_var_std_invalid_arguments_die` |
| 153 | `extremumOfParabola<R>(span xs, span ys)` (Eigen only) | function template | `math.h` / `.cpp` | 5, 71, 73, 101, 130 | ✅ Done: `math.extremumOfParabola2`, `math.extremumOfParabola_float_instantiations` |
| 154 | `matlab::corr` | function | `matlab_statistics.h` / `.cpp` | 150 | ✅ Done: `matlab_statistics.corr`, `matlab_statistics.corr2`, `matlab_statistics.corr_more`, `matlab_statistics.corr_invalid_arguments_die` |
| 155 | `matlab::blackman_fn` | function | `matlab_signal.h` / `.cpp` | 51 | ✅ Done: `matlab_signal.blackman_fn`, `matlab_signal.blackman` |
| 156 | `matlab::blackman` | function | `matlab_signal.h` / `.cpp` | 51, 74, 88 | ✅ Done: `matlab_signal.blackman`, `matlab_signal.windows_negative_length_die` (fixed: L = 1 returned NaN, now {1} like MATLAB; added the missing `CHECK(L >= 0)`) |
| 157 | `matlab::gausswin_fn` | function | `matlab_signal.h` / `.cpp` | 72, 101 | ✅ Done: `matlab_signal.gausswin_fn`, `matlab_signal.gausswin` |
| 158 | `matlab::gausswin` | function | `matlab_signal.h` / `.cpp` | 62, 72, 74, 101 | ✅ Done: `matlab_signal.gausswin`, `matlab_signal.windows_negative_length_die` (fixed: L = 1 returned NaN, now {1} like MATLAB) |
| 159 | `matlab::hann_poisson_fn` | function | `matlab_signal.h` / `.cpp` | 51 | ✅ Done: `matlab_signal.hann_poisson_fn`, `matlab_signal.hann_poisson_more` |
| 160 | `matlab::hann_poisson` | function | `matlab_signal.h` / `.cpp` | 51, 62, 74 | ✅ Done: `matlab_signal.hann_poisson`, `matlab_signal.hann_poisson_more` (fixed: L = 1 returned NaN, now {1}) |
| 161 | `matlab::kaiser_fn` (`cyl_bessel_i` or Boost only) | function | `matlab_signal.h` / `.cpp` | 101 | ✅ Done: `matlab_signal.kaiser_fn`, `matlab_signal.kaiser_more` |
| 162 | `matlab::kaiser` (`cyl_bessel_i` or Boost only) | function | `matlab_signal.h` / `.cpp` | 62, 74, 101 | ✅ Done: `matlab_signal.kaiser`, `matlab_signal.kaiser_more` (fixed: L = 1 returned NaN, now {1} like MATLAB) |
| 163 | `matlab::sinc` | function | `matlab_signal.h` / `.cpp` | 44, 51 | ✅ Done: `matlab_signal.sinc`, `matlab_signal.sinc_symmetry_and_known_values`, `matlab_signal.sinc_series_threshold` |
| 164 | `matlab::analog_proto_poles` *(internal)* | function | `matlab_signal.cpp` | 72 | ✅ Done (via 172) |
| 165 | `matlab::bilinear(complex s)` *(internal)* | function | `matlab_signal.cpp` | — | ✅ Done (via 172) |
| 166 | `matlab::poly_from_roots` *(internal)* | function | `matlab_signal.cpp` | — | ✅ Done (via 172) |
| 167 | `matlab::polyval(vector<complex>, complex)` *(internal)* | function | `matlab_signal.cpp` | 137 | ✅ Done (via 172) |
| 168 | `matlab::real_coeffs` *(internal)* | function | `matlab_signal.cpp` | — | ✅ Done (via 172) |
| 169 | `matlab::make_coeffs` *(internal)* | function | `matlab_signal.cpp` | 42, 166, 167, 168 | ✅ Done (via 172) |
| 170 | `matlab::butter_lp`, `butter_hp`, `butter_bp`, `butter_bs` *(internal)* | functions | `matlab_signal.cpp` | 164, 165, 169 | ✅ Done (via 172) |
| 171 | `matlab::poly_mul` *(internal)* | function | `matlab_signal.cpp` | — | ✅ Done (via 174) |
| 172 | `matlab::butter` | function | `matlab_signal.h` / `.cpp` | 41, 42, 74, 170 | ✅ Done: `matlab_signal.butter_*` (17 tests) |
| 173 | `matlab::freqz` | function | `matlab_signal.h` / `.cpp` | 137 | ✅ Done: `matlab_signal.freqz`, `matlab_signal.freqz_more` (fixed: wrong phase if b and a have different sizes) |
| 174 | `matlab::bilinear(b, a, fs, fp)` | function | `matlab_signal.h` / `.cpp` | 42, 171 | ✅ Done: `matlab_signal.bilinear_*` (7 tests) (empty b or a is now a CHECK, which also fixes the GCC Release `-Wnull-dereference`) |
| 175 | `SharpeInputType`, `SharpeAggregation` | enums | `finance.h` | — | ✅ Done (via 177) |
| 176 | `excessReturn` *(internal)* | function | `finance.cpp` | 175 | ✅ Done (via 177) |
| 177 | `sharpe(span asset, span riskless, ...)`, `sharpe(span asset, double riskless, ...)` | functions | `finance.h` / `.cpp` | 62, 125, 175, 176 | ✅ Done: `finance.sharpe_*` (9 tests) (fixed: the documented assert on non-finite excess returns was missing) |
| 178 | `iosr::statistics::HyndmanFanMethodType` | enum | `iosr_statistics_quantile.h` | — | ✅ Done (via 182) |
| 179 | `iosr::statistics::detail::HyndmanFanMethod` | struct | `iosr_statistics_quantile.h` | — | ✅ Done (via 180) |
| 180 | `iosr::statistics::detail::hyndman_fan_method` | function | `iosr_statistics_quantile.h` / `.cpp` | 178, 179 | ✅ Done: `iosr_statistics_quantile.hyndman_fan_method` |
| 181 | `iosr::statistics::weighted_index` *(internal)* | function | `iosr_statistics_quantile.cpp` | — | ✅ Done (via 182) |
| 182 | `iosr::statistics::quantile` | function | `iosr_statistics_quantile.h` / `.cpp` | 52, 62, 180, 181 | ✅ Done: `iosr_statistics_quantile.*` (8 tests) |

## Layer 4: DSP, reactive state engine, SDL

| # | Construct | Kind | Where | Depends on | Existing tests |
|---|-----------|------|-------|------------|----------------|
| 183 | `compute_quantile_lod_reference_impl` *(internal)* | function | `dsp/quantile_lod.cpp` | 62, 182 | ✅ Done (via 184) |
| 184 | `compute_quantile_lod_reference` (weights, unweighted_length overloads) | functions | `dsp/quantile_lod.h` / `.cpp` | 62, 183 | ✅ Done: `quantile_lod.reference`, `reference_even_window`, `reference_lod0`, `reference_weighted_window_equals_quantile`, `empty_inputs`, `quantile_lod_DeathTest.invalid_arguments` |
| 185 | `Item`, `item_less`, `radix_key` *(internal)* | struct / functions | `dsp/quantile_lod.cpp` | — | ✅ Done (via 186) |
| 186 | `sort_items` (LSD radix sort, `std::sort` below 64) *(internal)* | function | `dsp/quantile_lod.cpp` | 185 | ✅ Done (via 187: `optimized_equals_reference_large` (radix sort, -0), `optimized_infinities_and_extremes` (±inf, ±max, denormals)) |
| 187 | `compute_quantile_lod_optimized(..., i_begin, i_end, max_threads)` (sliding window, multi-threaded) | function | `dsp/quantile_lod.h` / `.cpp` | 62, 180, 186 | ✅ Done: `quantile_lod.optimized_equals_reference*`, `optimized_range_tiles_equal_whole`, `optimized_with_zero_weights_equals_reference`, `optimized_infinities_and_extremes`, `quantile_lod_DeathTest.invalid_arguments` |
| 188 | `compute_quantile_lod_optimized(...)` (whole range) | function | `dsp/quantile_lod.h` / `.cpp` | 62, 187 | ✅ Done: `quantile_lod.optimized_equals_reference*`, `empty_inputs` |
| 189 | `hash64` (SplitMix64) *(internal)* | function | `dsp/quantile_lod.cpp` | — | ✅ Done (via 190) |
| 190 | `compute_quantile_lod_decimated` | function | `dsp/quantile_lod.h` / `.cpp` | 62, 110, 188, 189 | ✅ Done: `quantile_lod.decimated_*` (4 tests), `empty_inputs`, `quantile_lod_DeathTest.invalid_arguments` |
| 191 | `k_flush_to_zero_threshold`, `k_max_lpf_freq_fs_ratio`, `flush_to_zero` *(internal)* | constants / function | `dsp/PowerFilterBank.cpp` | — | ✅ Done (via `PowerFilterBank.silence_flushes_to_zero`) |
| 192 | `PowerFilterBank::AnalogSection`, `Section`, `Band` *(internal)* | nested structs | `dsp/PowerFilterBank.h` | — | ✅ Done (via 193) |
| 193 | `PowerFilterBank` 5-arg constructor (no power low-pass); `num_bands`, `band_freqs`, `band_powers` | constructor / accessors | `dsp/PowerFilterBank.h` / `.cpp` | 51, 52, 62, 67, 70, 72, 192 | ✅ Done: `PowerFilterBank.band_freqs`, `single_band_and_initial_powers`, `PowerFilterBankDeathTest.invalid_arguments` |
| 194 | `PowerFilterBank` 7-arg constructor (with power low-pass) | constructor | `dsp/PowerFilterBank.h` / `.cpp` | 193 | ✅ Done: `PowerFilterBank.sine_peaks_in_its_band*`, `lpf_smooths_power`, `PowerFilterBankDeathTest.invalid_arguments` |
| 195 | `PowerFilterBank::Q_for_bands_per_octave` | static function | `dsp/PowerFilterBank.h` / `.cpp` | — | ✅ Done: `PowerFilterBank.Q_for_bands_per_octave`, `Q_for_bands_per_octave_band_edges` |
| 196 | `PowerFilterBank::reset`, `prepare_to_play` (`prepare_to_play` calls `reset`) | member functions | `dsp/PowerFilterBank.h` / `.cpp` | 51, 62, 192 | ✅ Done: `PowerFilterBank.bands_near_nyquist_are_inactive`, `block_size_invariance_and_reset`, `prepare_to_play_with_other_sample_rate`, `PowerFilterBankDeathTest.invalid_arguments` |
| 197 | `PowerFilterBank::set_lanes`, `k_default_lanes`, `k_supported_lanes` | member function / constants | `dsp/PowerFilterBank.h` / `.cpp` | 62 | ✅ Done: `PowerFilterBank.lanes_match_scalar`, `PowerFilterBankDeathTest.invalid_arguments` |
| 198 | `PowerFilterBank::process_bands<NS, Lanes>` *(internal)* | member function template | `dsp/PowerFilterBank.cpp` | 71, 191, 192 | ✅ Done (via 200) |
| 199 | `PowerFilterBank::process_block_with_num_sections<NS>` *(internal)* | member function template | `dsp/PowerFilterBank.cpp` | 197, 198 | ✅ Done (via 200) |
| 200 | `PowerFilterBank::process_block` | member function | `dsp/PowerFilterBank.h` / `.cpp` | 196, 199 | ✅ Done: `PowerFilterBank.response_at_center_and_band_edges`, `higher_order_is_more_selective`, `no_lpf_complex_exponential_has_constant_power`, `block_size_invariance_and_reset` (also empty blocks), `all_instantiations_agree`, `PowerFilterBankDeathTest.process_block_before_prepare_to_play_asserts` |
| 201 | `last_created_rse` | global variable | `rse/ReactiveStateEngine.h` / `.cpp` | — | (via 203) |
| 202 | `rse::Timestamp` | alias | `rse/ReactiveStateEngine.h` | — | — |
| 203 | `rse::NodeBase` (constructor; `add_downstream_node`, `remove_downstream_node`, `set_timestamp_and_mark_downstream_nodes_out_of_date`) and `rse::ComputedNodeBase` (`register_out_of_date_observer`, `mark_this_and_downstream_nodes_out_of_date`, `call_out_of_date_observer`): mutually recursive, test together | classes | `rse/ReactiveStateEngine.h` / `.cpp` | 15, 54, 62, 201, 202 | (via 208) |
| 204 | `rse::UpstreamNode` | variant alias | `rse/ReactiveStateEngine.h` | 203 | — |
| 205 | `rse::as_upstream_node_pointer` | function template | `rse/ReactiveStateEngine.h` | 203, 204 | — |
| 206 | `rse::as_node_base` *(internal)* | function | `rse/ReactiveStateEngine.cpp` | 64, 204 | (via 208) |
| 207 | `ReactiveStateEngine` private core: `add_to_input_collector_if_needed`, `max_upstream_timestamp`, `update_if_needed_core`, `update_if_needed_core2`, `compute_and_update_upstream_nodes`, `register_updater_core_finalize`, `register_updater_core`, `register_modifier_core` *(internal)* | member functions | `rse/ReactiveStateEngine.h` / `.cpp` | 54, 62, 64, 203, 205, 206 | (via 208) |
| 208 | `ReactiveStateEngine` public API: constructor/destructor, `register_updater` (×2), `register_modifier` (×2), `register_version`, `update_if_needed`, `get` (×2), `get_timestamp`, `update_if_needed_get_timestamp`, `mark_all_computed_nodes_out_of_date`, `set`, `set_as_different`, `exchange`, `mark_changed_get_ref`, `insert`, `push_back` | class | `rse/ReactiveStateEngine.h` / `.cpp` | 201, 207 | `ReactiveStateEngine.*` (8 tests), `ReactiveStateEngineDeathTest.*` (5 tests) |
| 209 | `rse::Computed<V>` (`register_updater`, `register_modifier`, `register_version`, `update_if_needed`, `get`, `update_if_needed_get_timestamp`): forwards to 208 | class template | `rse/ReactiveStateEngine.h` | 203, 208 | `ReactiveStateEngine.*` |
| 210 | `rse::Value<V>` (`get`, `get_timestamp`, `set`, `set_as_different`, `exchange`, `mark_changed_get_ref`, `insert`, `push_back`): forwards to 208 | class template | `rse/ReactiveStateEngine.h` | 203, 208 | `ReactiveStateEngine.*` (`get`/`set` only) |
| 211 | `sdl_unique_ptr<T>` + deduction guide; `DEFINE_SDL_UNIQUE_PTR` (#undef'd) generating `*_Deleter` and specializations for `SDL_Window`, `SDL_Renderer`, `SDL_Texture`, `SDL_Surface`, `SDL_Palette`, `SDL_GPUDevice`, `SDL_AudioStream` (+ `MIX_Mixer`, `MIX_Audio`, `MIX_Track`, `MIX_AudioDecoder` with SDL_mixer) | class template / macro | `sdl/sdl.h` | — | ✅ Done: `sdl_unique_ptr_traits` static_asserts (all types: explicit, move-only, deduction guide, pointer-sized), `sdl_unique_ptr.default_is_empty`, `destroys_surface_and_palette` (via refcounts, also move/reset/release), `renderer_texture_audio_stream` |
| 212 | `detail::check_sdl_handle_failure` | function | `sdl/sdl.h` / `.cpp` | 52 | ✅ Done (via 213) |
| 213 | `check_sdl` | function template | `sdl/sdl.h` | 212 | ✅ Done: `sdl.check_sdl_success_returns_the_result`, `sdlDeathTest.check_sdl_failure_terminates`, `expect_sdl_failure_asserts_in_debug` / `sdl.expect_sdl_failure_returns_the_result_in_release` |
| 214 | `CHECK_SDL`, `EXPECT_SDL` | macros | `sdl/sdl.h` | 213 | ✅ Done (via 213) |
| 215 | `get_user_event_type_any` | function | `sdl/sdl.h` / `.cpp` | 214 | ✅ Done: `sdl.get_user_event_type_any` |
| 216 | `detail::push_sdl_user_event_any(std::any*)` | function | `sdl/sdl.h` / `.cpp` | 215 | ✅ Done (via 217) |
| 217 | `push_sdl_user_event_any(T&&)` | function template | `sdl/sdl.h` | 216 | ✅ Done: `sdl.push_sdl_user_event_any` |
| 218 | `sdl_user_event_cast` | function | `sdl/sdl.h` / `.cpp` | — | ✅ Done: `sdl.sdl_user_event_cast` |
| 219 | `sdl_event_cast<T>`; `DEFINE_SDL_EVENT_CAST_1`, `_2`, `_3`, `_FROM_TO` generating specializations for `SDL_QuitEvent`, `SDL_MouseMotionEvent`, `SDL_KeyboardEvent`, `SDL_MouseButtonEvent`, `SDL_TouchFingerEvent`, `SDL_WindowEvent` | function template / macros | `sdl/sdl.h` / `.cpp` | — | ✅ Done: `sdl.sdl_event_cast` |
| 220 | `sdl_get_event_description` | function | `sdl/sdl.h` / `.cpp` | 70 | ✅ Done: `sdl.sdl_get_event_description` (fixed: the last character was cut off) |
| 221 | `sdl_get_render_drivers` | function | `sdl/sdl.h` / `.cpp` | 62 | ✅ Done: `sdl.sdl_get_render_drivers` |
| 222 | `sdl_enumerate_properties_callback` *(internal)*, `sdl_enumerate_properties` | functions | `sdl/sdl.h` / `.cpp` | 214 | ✅ Done: `sdl.properties` |
| 223 | `sdl_get_property_as_string` | function | `sdl/sdl.h` / `.cpp` | 52 | ✅ Done: `sdl.properties` (all property types, invalid name dies) |
| 224 | `get_extensions_for_mix_decoders` (SDL_mixer only) | function | `sdl/sdl.h` / `.cpp` | 51, 214 | ✅ Done: `sdl.get_extensions_for_mix_decoders` |
| 225 | `k_sdl_gpu_shader_formats` *(internal)*, `get_sdl_renderer_info` | constant / function | `sdl/sdl.h` / `.cpp` | 50, 52, 214, 222, 223 | ✅ Done: `sdl.get_sdl_renderer_info_software` (software renderer, no GPU device) |

## Notes

### Untested public constructs (candidates for the next tests), in dependency order

- **Layer 0:** `compat::println` (9), `array.h` aliases (11).
- **Layer 1 (`cppext.h`):** `BEGIN_END`, `MOVE`, `NOP`, `HOLDS`, `CHECK` (53–62), `switch_variant` (64),
  `try_ifloor`/`try_iround`/`try_iceil` (69), `ffcast`, `ifcast`, `uscast`, `sucast`, `scast`, `ucast` (71–76),
  `TRY_OR_FAIL`, `TRY_OR_RUNTIME_ERROR`, `TRY_OR_RETURN_UNEXPECTED`, `TRY_ASSIGN_OR_RETURN_UNEXPECTED` (77–81),
  the hash functions (82–85), `without_prefix`/`without_postfix` (87), `vi_iota` (88), `to_void_ptr` (89),
  `try_fopen` (92).
- **Layer 2:** `read_file_to_string`, `write_string_to_file` (94, 95), `try_temp_directory_path` (96),
  `enum_cast_from_any_int`, `enum_cast_from_round_float` (97, 98), `square` (101), `in_cc_range`, `in_co_range`,
  `in_oo_range` (113–115), `minus_round` (116), `equal_epsilon` (117, 118), `round_to_digits` (119).
- **Layer 3:** `MatrixReader`, `save_ascii` (126, 129), `matlab::sum`, `matlab::operator/=` (134, 135), `blackman` (156),
  `gausswin` (158).
- **Layer 4:** `Value::set_as_different`, `exchange`, `mark_changed_get_ref`, `insert`, `push_back` (210).

### Issues noticed while building the inventory

Fixed:

- `sul::dynamic_bitset` updated from v1.3.2 to v1.3.3 (`set`/`reset` with `len == 0` now accept `pos == size()`).
- `span.h` called `mdspan(...)` unqualified (only compiled through `cppext.h`'s `using std::mdspan`) and used
  unqualified `size_t`; `vector.h` used `std::prev` without `<iterator>`.
- `unique_token`: self-move-assignment invalidated the token (with the documented resource pattern the resource
  would never be released). Covered by `unique_token.self_move_assign_keeps_state`.
- `toupper(std::string_view)` and `musical_note_letter_to_semitones_from_c` passed a plain `char` to
  `toupper`/`tolower`: undefined behaviour for negative chars (non-ASCII bytes). They now cast to `unsigned char`.
  `music.cpp` also used unqualified `nullopt` (only compiled through the PCH).
- `unique_token::operator bool` is now `explicit` (`int x = token;` compiled before).
- `midi_note_name_to_number` now rejects notes outside the MIDI range 0..127 (`"cb-1"` gave -1, `"g#9"` gave 128,
  huge octaves overflowed `int`) and accepts an uppercase `B` as flat (`"EB2"`), so it is really case-insensitive.
  Covered by `music.midi_note_name_to_number_case_insensitive` and
  `music.midi_note_name_to_number_rejects_out_of_range`.
- `conanfile.txt` no longer sets `sdl/*:metal=False`: that option only dropped the Metal framework from the SDL
  package's link interface while `libSDL3.a` still contained the Metal renderer, so linking SDL code on macOS failed.
- `sdl_get_event_description` cut off the last character (`SDL_GetEventDescription` is like `snprintf`, it got a
  buffer length without room for the terminating null). `sdl.h` had a duplicated `#pragma once` and used
  `std::optional`/`uint32_t` without `<optional>`/`<cstdint>`.
- `SaturatingRingVector` (`ring.h`): the first push wrote `vs[0]` of an empty vector (`push_head > vs.size()` was
  never true), and `emplace_back` only compiled with exactly one argument. Covered by the `ring.*` tests.
- `sdl/sdl_main.h` included `"meadow/SDLApp.h"` instead of `"meadow/sdl/SDLApp.h"`.
- `math.h`, `enum.h` (now include `cppext.h`) and `ranges.h`, `ring.h` (now include `<cassert>`/`<cstddef>`) relied on
  the precompiled header for some of their dependencies; they now compile on their own.

Still relevant for testing:

- Conditionally compiled constructs need the matching configuration to be tested: absl (`TRY_OR_FAIL`, absl `CHECK`
  vs. 61/62, and `PowerFilterBank`, which streams into `CHECK` and so needs absl), fmt
  (`compat::detail::*`), Eigen (142, 153), `cyl_bessel_i`/Boost (161, 162), magic_enum (97–100), SDL/SDL_mixer
  (211–225), `__cpp_lib_ranges_enumerate` (66), `__cpp_lib_inplace_vector` (1, 2).
- Dead code: the `#if 0` undo/redo parts of `ReactiveStateEngine` (`UndoableValue`, `ScopedUndoables`, `*_with_undo`,
  `UndoRedoNode*`) are not listed above. `evariant.cpp` contains only an include.
