# uw-ui

The widgets the Unlikelyware plugin editors share, drawn with NanoVG through
[DPF](https://github.com/DISTRHO/DPF)'s DGL. Header-only, C++17, MIT licensed; see
[LICENSE](LICENSE).

## Using it

```cmake
add_subdirectory(external/uw-ui EXCLUDE_FROM_ALL)
target_link_libraries(myplugin_core PRIVATE uw::ui)   # PRIVATE: it adds a source file on macOS
```

The target also needs DGL on its include path, and its own `DGL_NAMESPACE`: two plugins in one host
may have different versions of these classes. The widgets' headers are `"uw/ui/<Widget>.hpp"`.

Before making any widget, the editor sets its panels' colours:

```cpp
uiTheme().panel       = Color(42, 34, 26);
uiTheme().panelBorder = Color(74, 62, 48);
```

An editor with a light theme also sets `well`, `wellBorder`, `wellText` and `track`, each time its theme
changes, and repaints. The other widgets are drawn for a dark editor only.

## The settings

| Setting | Value | The knobs |
|---|---|---|
| `UW_UI_KNOBS` | `ring` (default) | a quiet cap with a light pointer; the value ring has the section's colour |
| | `cap` | the cap has the section's colour, with a dark pointer and a thinner ring |
| `UW_UI_CAPS` | `panel` (default) | ring's cap is `UiTheme::panel`, lightened |
| | `neutral` | ring's cap is a grey, `UiTheme::neutralCap` |
| `UW_UI_CAP_SHADE` | -50 to 50 (default -15) | either form's cap, that many percent darker or lighter. The pointer changes between dark and light if it would be hard to see |

A project that wants another look sets it before `add_subdirectory()`:

```cmake
set(UW_UI_KNOBS "cap" CACHE STRING "Knobs: ring or cap")
```

`UW_UI_CAPS` does nothing with `cap`. All of them can be tried on a build without an edit, for example
`cmake build -DUW_UI_KNOBS=cap`. `Theme.hpp` has the rest: the greys the plugins share, and
`curveWidth`, the envelope graphs' line.

## What's here

| Header | What |
|---|---|
| `Knob.hpp` | a rotary knob. `setOrigin()` is for a value with a neutral setting: it goes to the top, with a mark, and the ring fills from it. `setInteger()` is for whole numbers: the pointer clicks from step to step, a wheel click is one step, and a range of up to 20 steps has ticks. Off unless set: `setTypedEntry()`, a click on the value box to type one; `setShiftFine()`, Shift for the fine drag; `setResettable(false)`. `Knob::SharedContext` is for a knob made while the editor is open |
| `EnvelopeGraph.hpp` | a (D)ADSR drawn and edited as a curve |
| `Slider.hpp`, `Toggle.hpp` | a vertical fader, a checkbox |
| `Dropdown.hpp`, `PopupMenu.hpp` | a menu's box, and the one menu an editor shares among them |
| `TabBar.hpp`, `TextButton.hpp`, `HeaderButton.hpp`, `HelpButton.hpp` | tabs and buttons |
| `GroupBox.hpp` | a titled panel that lays out its controls, flowed or on a grid |
| `Label.hpp`, `Logo.hpp`, `TitleText.hpp` | text and the header's logo and wordmark (`TitleText` needs uw-core's headers) |
| `ParamEdit.hpp` | the callback for a widget that edits several parameters |
| `BackingScale.hpp` | the host window's Retina scale now (macOS) |
| `KnobLaw.hpp`, `PanelLayout.hpp` | the knob's travel and the panel's layout, without DGL |

A widget only one plugin has stays in that plugin.

## Testing

```sh
cmake -S . -B build -G Ninja && cmake --build build && ctest --test-dir build --output-on-failure
```

That covers `KnobLaw.hpp` and `PanelLayout.hpp`. The widgets are checked in the plugins' editors.
