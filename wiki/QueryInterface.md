[→ 한국어 문서](https://github.sec.samsung.net/NUI/dali-ui/wiki/QueryInterface-(kr))

# Using QueryInterface with DALi objects

`Dali::QueryInterface<I>(handle)` checks whether an existing DALi object supports interface `I`. For example, if an animation and a video view both support the same playback interface, your app can pause either one without knowing its concrete type.

> [!NOTE]
> **Availability**
>
> The first release of QueryInterface provides the common APIs for querying interfaces and managing object lifetimes. It does not include any feature-specific interfaces defined by DALi. DALi plans to provide these interfaces starting with the next release.

## Using interfaces provided by DALi

Include the public header for the interface and link your app against the DALi library that provides it. The SDK supplies the interface declaration and the metadata needed for lookup. **An app that only uses existing interfaces needs no code generation or registration.**

The examples below use two **hypothetical interfaces**, `Dali::IPlayback` and `Dali::IPlaybackInfo`. The header paths, methods, and objects that support them are illustrative. Check the API documentation for your SDK version to see which interfaces are available.

### 1. Query a handle and call a method

Suppose your app needs to pause playback when it moves to the background. In this example, `IPlayback` provides `Play()`, `Pause()`, and `Stop()`.

```cpp
#include <dali/public-api/object/query-interface.h>
#include <dali/public-api/interfaces/playback.h> // Hypothetical SDK header

void PauseIfSupported(const Dali::BaseHandle& object)
{
  auto playback = Dali::QueryInterface<Dali::IPlayback>(object);
  if(playback)
  {
    playback->Pause();
  }
}
```

The type of `playback` is `Dali::InterfacePtr<Dali::IPlayback>`. The query runs on the object that the handle already refers to. You do not need to create another object or register a type with `TypeRegistry`.

| Handle passed to `PauseIfSupported()` | Behavior in this example |
| --- | --- |
| `Dali::Animation` | Pauses the animation. |
| `Dali::Ui::VideoView` | Pauses the video. |
| `Dali::Ui::Label` or an empty handle | The query returns an empty `InterfacePtr`, so the function skips `Pause()`. |

You can call the same function with different handles, as in `PauseIfSupported(animation)` and `PauseIfSupported(videoView)`. Use `QueryInterface` to check **what an object can do**. To check **whether an object is an instance of a particular class** and use that class's API, call its `DownCast()` method, such as `Dali::Animation::DownCast(object)`.

### 2. Query another interface on the same object

Now suppose you want to pause only content that is currently playing. Call `As<T>()` on the `InterfacePtr` you already have to query the same object for another interface. You do not need the original handle. Here, `IPlaybackInfo::IsPlaying() const` reports the playback state.

```cpp
#include <dali/public-api/object/query-interface.h>
#include <dali/public-api/interfaces/playback.h>      // Hypothetical SDK header
#include <dali/public-api/interfaces/playback-info.h> // Hypothetical SDK header

void PauseIfPlaying(const Dali::InterfacePtr<Dali::IPlayback>& playback)
{
  auto info = playback.As<const Dali::IPlaybackInfo>();
  if(info && info->IsPlaying())
  {
    playback->Pause();
  }
}
```

An object can support either interface independently. This function calls `Pause()` only if the object supports the status query and reports that it is playing. If you only need the playback state, you can query the original handle directly with `Dali::QueryInterface<const Dali::IPlaybackInfo>(object)`. A `const` interface gives you access only to its `const` methods.

### 3. Manage the lifetime of the query result

A successful query returns an `InterfacePtr` that holds one reference to the object. You can keep using the interface after the original handle goes out of scope or you call `Reset()` on that handle. DALi manages the reference count for you.

| Operation | Effect |
| --- | --- |
| `if(ptr)` | Checks whether the query succeeded. Using `->` or `*` on an empty result triggers a DALi assertion. |
| `ptr->Pause()` | Calls the object's implementation of `Pause()`. |
| `ptr.As<T>()` | Queries the same object for `T`. A successful result holds its own reference to the object. |
| `ptr.GetOwner()` | Returns a copy of the `BaseHandle` that refers to the same object. |
| `ptr.Get()` | Returns a raw pointer without adding a reference, or `nullptr` if the result is empty. |
| Copy or move | Copying adds one reference. Moving transfers the existing reference to the destination. |
| `ptr.Reset()` or destruction | Releases this reference. The object is destroyed when the last owning reference is released. |

The raw pointer returned by `Get()` does not keep the object alive. Keep the `InterfacePtr` if you need to call the interface later. Never delete the raw pointer. Storing an `InterfacePtr` as a member of the object it keeps alive creates a reference cycle. The object's threading rules also apply to calls through its interfaces.

## Try the sample with the first release

The [QueryInterface sample](https://github.sec.samsung.net/NUI/dali-ui/tree/devel/samples/query-interface) demonstrates the same lookup and call pattern using an interface defined by the app. Both cards implement `IResettable`. A plain `Label` shows what happens when an object does not support the requested interface.

![QueryInterface sample with the counter at 3 and the color card set to Teal](assets/query-interface/cards.png)

*Sample running on Ubuntu X11, December 16, 2026.*

1. Select the left card to increment the counter. Select the right card to change its color.
2. Select **Reset all** or press **R**.
3. Both cards return to their initial state. The plain `Label` keeps its text. The status line reads `Reset 2 of 3 views`.

`ResetAll()` takes a list of three `BaseHandle` objects, calls `ResetContent()` on each object that supports it, and returns the number of objects it reset.

```cpp
#include <cstddef>
#include <vector>
#include <dali/public-api/object/query-interface.h>
#include "interfaces/resettable.h"

std::size_t ResetAll(const std::vector<Dali::BaseHandle>& components)
{
  std::size_t count = 0;
  for(const auto& component : components)
  {
    if(auto resettable = Dali::QueryInterface<QueryInterfaceSample::IResettable>(component))
    {
      resettable->ResetContent();
      ++count;
    }
  }
  return count;
}
```

`resettable->ResetContent()` resets the state of the card. `resettable.Reset()` releases the reference held by the interface pointer. In this loop, the local variable `resettable` goes out of scope at the end of each iteration and releases its reference automatically.

## Defining and implementing an interface in your app

You can define an interface when several components in your app share a capability. The declarations and build settings in this section apply to **modules that define or implement interfaces**.

### 1. Declare the interface

The sample declares `IResettable` in `interfaces/resettable.h`. The build tools use `DALI_QUERY_INTERFACE` to identify interfaces that applications can query.

```cpp
#pragma once

#include <dali/public-api/object/query-interface-types.h>

namespace QueryInterfaceSample
{
class DALI_QUERY_INTERFACE IResettable
{
public:
  virtual void ResetContent() = 0;

protected:
  ~IResettable() = default;
};
} // namespace QueryInterfaceSample

#ifndef DALI_QUERY_INTERFACE_GENERATOR
#include "interfaces/resettable.generated.h"
#endif
```

- Declare the methods as `public` pure virtual functions. Keep data members in the implementation class.
- Give the interface a `protected`, non-virtual destructor. DALi handles manage the lifetime of the implementing object.
- Include the generated header after closing the namespace. The conditional guard lets the generator read the declaration before the generated file exists.

### 2. Implement the interface in the component's implementation class

Follow the handle and implementation pattern in [Create New Component](https://github.sec.samsung.net/NUI/dali-ui/wiki/Create-New-Component). In this sample, both card implementation classes derive from `ViewImpl` and implement `IResettable`.

```cpp
// Excerpt from cards-impl.h showing the counter
class CounterCardImpl : public Dali::Ui::ViewImpl, public IResettable
{
public:
  void ResetContent() override;

protected:
  void OnInitialize() override;

private:
  Dali::Ui::Label mValue;
  unsigned int    mCount{0};
};

// cards.cpp
void CounterCardImpl::ResetContent()
{
  mCount = 0;
  mValue.SetText("0");
}
```

`ColorCardImpl::ResetContent()` selects the first color in the palette and updates the display. Both implementations call `ViewImpl::OnInitialize()`, create their child views, and call `ResetContent()` to set their initial state.

### 3. Add the generator to the build target

Use a DALi Core SDK that includes the QueryInterface runtime and generator. Building the sample requires a C++17 compiler with RTTI enabled, Python 3.9 or later, and libclang 10 or later with matching Clang Python bindings.

After defining the executable and its DALi dependencies, load the Core SDK's CMake module. This Ubuntu example uses `pkg-config` to get the manifests for Core, Adaptor and UI Foundation. For a cross build, select the target SDK's package files so the manifests match the headers used by the compiler.

```cmake
find_package(PkgConfig REQUIRED)
pkg_get_variable(QUERY_INTERFACE_CMAKE dali3-core query_interface_cmake)
pkg_get_variable(CORE_MANIFEST dali3-core query_interface_manifest)
pkg_get_variable(ADAPTOR_MANIFEST dali3-adaptor query_interface_manifest)
pkg_get_variable(UI_MANIFEST dali3-ui-foundation query_interface_manifest)
include("${QUERY_INTERFACE_CMAKE}")

dali_generate_query_interfaces(
  TARGET query-interface.example
  SOURCE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}"
  INTERFACE_DIRS interfaces
  HEADER_LIST query-interface-headers.list
  DEPENDENCY_MANIFESTS "${CORE_MANIFEST}" "${ADAPTOR_MANIFEST}" "${UI_MANIFEST}"
)
```

The generator discovers interface declarations under `interfaces/` automatically. In `query-interface-headers.list`, list each header that defines an implementation class once, using a path relative to `SOURCE_ROOT`. One entry per header is enough even if a class implements several interfaces or a header defines several classes. Both card implementations in the sample are in the same header.

```text
cards-impl.h
```

The generator writes the mappings between interfaces and implementations to `providers.cpp`. CMake compiles it into the executable. You do not need to maintain UUIDs or a mapping table.

### 4. Share an interface across modules

Declare each interface in one module. Both cards in the sample implement the same `QueryInterfaceSample::IResettable` declaration.

- **Implement an existing interface.** Include the declaring library's public header, derive your implementation from the interface and add your implementation header to `query-interface-headers.list`. Pass the library's `query-interfaces.json` in `DEPENDENCY_MANIFESTS`.
- **Define an independent interface.** Use your own namespace, such as `MyApp::IResettable`. The generator rejects a second declaration of a fully qualified name, even if the methods match. It can check only the headers it scans and the manifests you supply. Add the manifests of any other libraries that define interfaces your app uses.

The generator derives the UUID from the fully qualified name alone. It treats the leading `Tizen::Dali::` prefix as `Dali::`. The manifest records base interfaces and ordered virtual method signatures separately.

Before release, you can edit an interface without changing its UUID. Rebuild implementations and consumers together after an ABI change. **Keep published declarations unchanged.** Runtime lookup uses the UUID alone, so a matching ID cannot establish ABI compatibility. Give new functionality a separate interface with a new name.

### Troubleshooting generation and lookup

| Symptom | What to check |
| --- | --- |
| The compiler cannot find the public interface header. | Check whether your SDK version provides the interface. |
| The compiler cannot find the generated header. | Check the SDK generator installation, `INTERFACE_DIRS`, the relative path to the generated header, and the Python and libclang configuration. |
| The compiler reports missing interface metadata. | Check that the declaration uses `DALI_QUERY_INTERFACE` and that the corresponding `.generated.h` file is included after the declaration. |
| `Duplicate interface declaration` | Check the modules named in the diagnostic. Share the original header or choose a distinct name for an independent interface. |
| `Missing installed dependency manifest` | Pass the declaring module's manifest from the same SDK as its headers in `DEPENDENCY_MANIFESTS`. |
| A valid handle returns an empty result. | Check whether the object supports the interface, the implementation header is listed, the mapping appears in the generated `providers.json`, and the module containing the implementation is loaded. The query also returns an empty result if it finds multiple distinct implementations of the same interface on the object. |

[← Back to Development Guides](https://github.sec.samsung.net/NUI/dali-ui/wiki#development-guides)
