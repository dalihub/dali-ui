# QueryInterface sample

Two custom views implement the app's `IResettable` interface. **Reset all**
iterates over three `BaseHandle` objects, calls `ResetContent()` on the two
cards and skips a plain `Label`. Both card handles derive from `Ui::View`.

- [ResetAll](query-interface-example.cpp) shows the complete lookup and call.
- [IResettable](interfaces/resettable.h) declares the contract.
- [cards.h](cards.h) defines the handles. [cards-impl.h](cards-impl.h) and
  [cards.cpp](cards.cpp) implement the cards.
- The QueryInterface guide ([English](../../wiki/QueryInterface.md) /
  [한국어](../../wiki/QueryInterface-%28kr%29.md)) covers lookup, ownership,
  multiple interfaces and code generation.

## Build and run on Ubuntu

Start in the **dali-ui repository root** with the DALi development environment
loaded. Use a shared SDK with the core QueryInterface runtime, generator and
registration header, plus adaptor, UI foundation and UI components. Set
`PKG_CONFIG_PATH` and `LD_LIBRARY_PATH` to that SDK's pkg-config and library
directories. The sample passes the Core, Adaptor and UI Foundation manifests
to the generator so it can check for duplicate interface declarations.
The generator needs C++17 with RTTI, Python 3.9+ and matching Clang
Python bindings and libclang 10+. Set `DALI_QUERY_INTERFACE_PYTHON` if the
bindings are installed in a separate Python environment.

```sh
cmake -S samples/query-interface -B /tmp/dali-query-interface-sample -DCMAKE_BUILD_TYPE=Release
cmake --build /tmp/dali-query-interface-sample -j8
DALI_WINDOW_WIDTH=640 DALI_WINDOW_HEIGHT=480 samples/query-interface/bin/query-interface.example
```

Use a working DALi window backend, such as X11, for both the demo and the
self-test. The regular samples build discovers this directory automatically.
The default all-samples build skips this example when the generator, its Clang
tools or an SDK manifest is unavailable. Selecting it explicitly reports the missing
prerequisite. Reconfigure after installing the tools to include the example.

## Try it

| Control | Expected result |
| --- | --- |
| Tap the counter | The number increases by one. |
| Tap the color card | The color cycles through Blue, Coral, Teal and Violet. |
| **Reset all** or **R** | The cards return to 0 and Blue. The label stays unchanged. The footer reads “Reset 2 of 3 views”. |
| **Escape** or **Back** | The application exits. |

## Verify the example

After the standalone build, run the test with the same display and SDK environment.

```sh
ctest --test-dir /tmp/dali-query-interface-sample --output-on-failure
```

The test runs the executable with `--self-test`. It checks empty and unsupported
handles, clicks both cards programmatically, releases their original handles,
resets each card through a retained interface and checks the final release.

The standalone build writes metadata under
`/tmp/dali-query-interface-sample/query-interfaces/query-interface.example/`.
Expect one declaration in `interfaces.json` and two implementations with the
same ID in `providers.json`. Both implementations are in
[cards-impl.h](cards-impl.h), so [query-interface-headers.list](query-interface-headers.list)
contains one entry.
