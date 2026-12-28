# QueryInterface로 DALi 객체의 기능 사용하기

[→ English](https://github.sec.samsung.net/NUI/dali-ui/wiki/QueryInterface)

`Dali::QueryInterface<I>(handle)`은 기존 DALi 객체에서 인터페이스 `I`를 조회합니다. 예를 들어 애니메이션과 동영상 뷰가 같은 재생 제어 인터페이스를 지원한다면, 앱은 두 객체의 구체적인 타입을 몰라도 같은 코드로 재생을 일시 정지할 수 있습니다.

> [!NOTE]
> **최초 배포 범위 및 향후 제공 계획**
>
> QueryInterface의 최초 배포 버전에서는 인터페이스 조회와 객체 수명 관리를 위한 공통 API를 제공합니다. DALi에서 정의하는 기능별 인터페이스는 최초 배포 버전에 포함되지 않으며, 다음 버전부터 제공할 예정입니다.

## DALi에서 제공하는 인터페이스 사용하기

사용할 기능의 공개 헤더를 포함하고 해당 기능을 제공하는 DALi 라이브러리를 앱에 링크합니다. SDK가 인터페이스 선언과 조회에 필요한 정보를 함께 제공하므로, **기존 인터페이스를 호출하는 앱은 별도의 코드 생성이나 등록 작업이 필요하지 않습니다.**

아래의 `Dali::IPlayback`과 `Dali::IPlaybackInfo`는 사용 방법을 설명하기 위한 **가상의 인터페이스**입니다. 헤더 경로와 메서드, 각 객체의 지원 여부도 예시입니다. 실제 제공 항목은 사용 중인 SDK 버전의 API 문서에서 확인하시기 바랍니다.

### 1. 핸들에서 인터페이스를 조회하고 호출합니다

앱이 백그라운드로 전환될 때 재생 중인 콘텐츠를 일시 정지하는 경우를 생각해 보겠습니다. `IPlayback`이 `Play()`, `Pause()`, `Stop()`을 제공한다고 가정합니다.

```cpp
#include <dali/public-api/object/query-interface.h>
#include <dali/public-api/interfaces/playback.h> // 가상 SDK 헤더

void PauseIfSupported(const Dali::BaseHandle& object)
{
  auto playback = Dali::QueryInterface<Dali::IPlayback>(object);
  if(playback)
  {
    playback->Pause();
  }
}
```

`playback`의 타입은 `Dali::InterfacePtr<Dali::IPlayback>`입니다. `QueryInterface`는 전달받은 핸들이 가리키는 객체를 조회합니다. 객체를 새로 생성하거나 `TypeRegistry`에 등록할 필요가 없습니다.

| `PauseIfSupported()`에 전달한 핸들 | 예제에서 가정한 동작 |
| --- | --- |
| `Dali::Animation` | 해당 애니메이션의 재생을 일시 정지합니다. |
| `Dali::Ui::VideoView` | 해당 동영상의 재생을 일시 정지합니다. |
| `Dali::Ui::Label` 또는 빈 핸들 | 빈 `InterfacePtr`가 반환되어 `Pause()` 호출을 건너뜁니다. |

`PauseIfSupported(animation)`과 `PauseIfSupported(videoView)`처럼 서로 다른 종류의 핸들을 같은 함수에 전달할 수 있습니다. 이때 확인하는 것은 객체가 **어떤 기능을 지원하는지**입니다. 객체가 **특정 클래스의 인스턴스인지** 확인하고 그 클래스의 API를 사용하려면 `Dali::Animation::DownCast(object)`처럼 해당 클래스의 `DownCast()`를 사용합니다.

### 2. 같은 객체에서 다른 기능을 조회합니다

이번에는 재생 중인 콘텐츠만 일시 정지하려고 합니다. 이미 얻은 `InterfacePtr`에서 `As<T>()`를 호출하면 원본 핸들을 다시 전달하지 않고도 같은 객체의 다른 인터페이스를 조회할 수 있습니다. 여기서는 `IPlaybackInfo`의 `IsPlaying() const`로 재생 상태를 확인합니다.

```cpp
#include <dali/public-api/object/query-interface.h>
#include <dali/public-api/interfaces/playback.h>      // 가상 SDK 헤더
#include <dali/public-api/interfaces/playback-info.h> // 가상 SDK 헤더

void PauseIfPlaying(const Dali::InterfacePtr<Dali::IPlayback>& playback)
{
  auto info = playback.As<const Dali::IPlaybackInfo>();
  if(info && info->IsPlaying())
  {
    playback->Pause();
  }
}
```

각 인터페이스의 지원 여부는 독립적입니다. 위 예제에서는 재생 상태를 조회할 수 있고 실제로 재생 중일 때만 `Pause()`를 호출합니다. 상태 조회만 필요하다면 원본 핸들에서 `Dali::QueryInterface<const Dali::IPlaybackInfo>(object)`를 직접 호출할 수도 있습니다. `const` 인터페이스를 통해서는 `const` 메서드만 호출할 수 있습니다.

### 3. 조회 결과의 수명을 관리합니다

조회에 성공하면 `InterfacePtr`가 인터페이스를 구현한 객체에 대한 참조를 하나 유지합니다. 원본 핸들이 범위를 벗어나거나 원본 핸들에 `Reset()`을 호출한 뒤에도 인터페이스를 사용할 수 있습니다. 앱에서 참조 횟수를 직접 관리할 필요는 없습니다.

| 사용법 | 동작 |
| --- | --- |
| `if(ptr)` | 유효한 인터페이스인지 확인합니다. 빈 결과에서 `->`나 `*`를 사용하면 DALi 어설션이 발생합니다. |
| `ptr->Pause()` | 소유 객체가 구현한 메서드를 호출합니다. |
| `ptr.As<T>()` | 같은 객체에서 `T`를 조회합니다. 성공한 결과는 별도의 소유 참조를 유지합니다. |
| `ptr.GetOwner()` | 같은 객체를 가리키는 `BaseHandle` 복사본을 반환합니다. |
| `ptr.Get()` | 소유 참조를 추가하지 않고 원시 포인터를 반환합니다. 빈 결과이면 `nullptr`입니다. |
| 복사와 이동 | 복사하면 소유 참조가 하나 늘어납니다. 이동하면 기존 참조가 새 변수로 넘어갑니다. |
| `ptr.Reset()` 또는 소멸 | 해당 참조를 해제합니다. 마지막 소유 참조가 해제되면 객체가 소멸합니다. |

`Get()`으로 얻은 포인터는 객체의 수명을 연장하지 않습니다. 나중에 다시 호출할 때는 `InterfacePtr`를 보관하고, 원시 포인터를 직접 삭제하지 마세요. 구현 객체가 자기 자신을 가리키는 `InterfacePtr`를 멤버로 보관하면 순환 참조가 생깁니다. 인터페이스를 통해 메서드를 호출할 때도 해당 객체의 스레드 규칙을 따릅니다.

## 현재 실행할 수 있는 샘플

[QueryInterface 샘플](https://github.sec.samsung.net/NUI/dali-ui/tree/devel/samples/query-interface)은 앱에서 정의한 `IResettable`로 위의 조회와 호출 방법을 실습합니다. 샘플에 포함된 두 카드가 이 인터페이스를 구현합니다. 일반 `Label`은 지원하지 않는 기능을 조회했을 때의 동작을 보여줍니다.

![카운터가 3이고 색상 카드가 Teal인 상태의 QueryInterface 샘플](assets/query-interface/cards.png)

*Ubuntu X11에서 실행한 샘플 화면, 2026-12-16.*

1. 왼쪽 카드를 누를 때마다 숫자가 1씩 증가합니다. 오른쪽 카드를 누르면 색상이 바뀝니다.
2. **Reset all**을 누르거나 **R** 키를 누릅니다.
3. 두 카드는 초기 상태로 돌아가고 일반 `Label`의 문구는 유지됩니다. 하단에는 `Reset 2 of 3 views`가 표시됩니다.

`ResetAll()`은 세 객체를 `BaseHandle` 목록으로 받아 초기화를 지원하는 객체에만 `ResetContent()`를 호출하고, 초기화한 객체의 수를 반환합니다.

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

`resettable->ResetContent()`는 카드의 상태를 초기화합니다. `resettable.Reset()`은 해당 인터페이스가 보유한 참조를 해제합니다. 위 코드에서는 반복문을 한 번 돌 때마다 지역 변수 `resettable`이 소멸하므로 참조가 자동으로 해제됩니다.

## 앱에서 직접 인터페이스를 정의하고 구현하기

앱의 여러 컴포넌트에 공통 기능을 추가하려면 샘플처럼 인터페이스를 직접 정의할 수 있습니다. 이 절의 선언과 빌드 설정은 **인터페이스를 정의하거나 구현하는 모듈**에 적용합니다.

### 1. 인터페이스를 선언합니다

샘플의 `interfaces/resettable.h`입니다. `DALI_QUERY_INTERFACE`는 빌드 도구가 조회 대상 인터페이스를 식별할 때 사용합니다.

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

- 메서드는 `public` 순수 가상 함수로 선언하고, 데이터 멤버는 구현 클래스에 둡니다.
- 소멸자는 `protected`이고 비가상이어야 합니다. 구현 객체의 수명은 DALi 핸들이 관리합니다.
- 생성 헤더는 네임스페이스를 닫은 뒤 포함합니다. 생성기가 최초로 선언을 읽는 동안에는 아직 이 파일이 없으므로 위와 같이 조건을 둡니다.

### 2. 앱의 구현 클래스에서 상속합니다

[커스텀 컴포넌트 만들기](https://github.sec.samsung.net/NUI/dali-ui/wiki/Create-New-Component-(kr))에서 사용하는 핸들과 구현 클래스 구조를 그대로 활용합니다. 샘플에서는 `ViewImpl`을 상속한 두 클래스가 각각 `IResettable`을 구현합니다.

```cpp
// cards-impl.h에서 카운터에 필요한 부분만 발췌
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

`ColorCardImpl::ResetContent()`는 팔레트의 첫 색상을 선택하고 화면을 갱신합니다. 두 구현 모두 `ViewImpl::OnInitialize()`를 호출한 뒤 필요한 자식 뷰를 만들고, 초기 상태도 `ResetContent()`로 설정합니다.

### 3. 빌드 대상에 생성기를 연결합니다

QueryInterface 런타임과 생성기를 포함한 core SDK가 필요합니다. 빌드 환경에는 RTTI를 활성화한 C++17 컴파일러, Python 3.9 이상, 버전이 서로 맞는 Clang Python 바인딩과 libclang 10 이상을 준비합니다.

실행 파일과 DALi 의존성을 설정한 뒤 Core SDK가 제공하는 CMake 모듈을 불러옵니다. 아래는 Ubuntu에서 `pkg-config`로 Core, Adaptor, UI Foundation의 manifest 경로를 얻는 예입니다. 크로스 컴파일할 때는 컴파일러가 사용하는 헤더와 manifest가 일치하도록 타깃 SDK의 패키지 정보를 사용하세요.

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

`interfaces/` 아래의 선언 헤더는 자동으로 탐색합니다. `query-interface-headers.list`에는 구현 클래스가 정의된 헤더의 경로를 `SOURCE_ROOT` 기준으로 한 번씩 적습니다. 한 구현 클래스가 여러 인터페이스를 지원하거나 한 헤더에 여러 구현 클래스가 있더라도 헤더당 한 줄이면 충분합니다. 샘플의 두 카드 구현은 모두 `cards-impl.h`에 있습니다.

```text
cards-impl.h
```

생성기는 각 구현 클래스와 인터페이스를 연결하는 코드를 `providers.cpp`에 작성하고, CMake가 이를 실행 파일에 포함합니다. 앱에서 UUID를 입력하거나 매핑 테이블을 작성할 필요가 없습니다.

### 4. 여러 모듈에서 인터페이스를 공유합니다

인터페이스는 한 모듈에서만 선언합니다. 샘플의 두 카드도 하나의 `QueryInterfaceSample::IResettable` 선언을 공유합니다.

- **기존 인터페이스를 구현할 때**는 선언한 라이브러리의 공개 헤더를 포함하고 그 인터페이스를 상속합니다. 구현 클래스의 헤더를 `query-interface-headers.list`에 등록하고, 해당 라이브러리의 `query-interfaces.json` 경로를 `DEPENDENCY_MANIFESTS`에 전달합니다.
- **별도의 인터페이스를 정의할 때**는 `MyApp::IResettable`처럼 고유한 네임스페이스를 사용하세요. 전체 이름이 같은 인터페이스를 다시 선언하면 함수 구성이 같아도 생성 단계에서 오류가 발생합니다. 검사 범위는 스캔한 헤더와 전달한 manifest에 한정됩니다. 앱에서 다른 라이브러리가 정의한 인터페이스도 사용한다면 해당 라이브러리의 manifest를 추가하세요.

생성기는 네임스페이스를 포함한 인터페이스의 전체 이름만으로 UUID를 계산합니다. 맨 앞의 `Tizen::Dali::`는 `Dali::`와 동일하게 처리합니다. 기반 인터페이스와 가상 함수의 순서 및 시그니처는 manifest에 별도로 기록합니다.

정식 배포 전에는 인터페이스를 수정해도 UUID가 유지됩니다. ABI가 바뀌면 구현 모듈과 사용하는 앱을 함께 다시 빌드하세요. **정식 배포한 인터페이스의 선언은 그대로 유지합니다.** 런타임에는 UUID만으로 조회하므로 같은 UUID가 ABI 호환성을 보장하지 않습니다. 기능을 확장할 때는 새로운 이름으로 별도 인터페이스를 정의하세요.

### 생성과 조회 문제 해결

| 증상 | 확인할 내용 |
| --- | --- |
| 공개 인터페이스 헤더를 찾을 수 없음 | 사용 중인 SDK 버전에서 해당 인터페이스를 제공하는지 확인합니다. |
| 생성 헤더를 찾을 수 없음 | SDK의 생성기 설치 여부, `INTERFACE_DIRS`와 생성 헤더의 상대 경로, Python과 libclang 설정을 확인합니다. |
| 인터페이스 메타데이터 관련 컴파일 오류 | 선언의 `DALI_QUERY_INTERFACE`와 선언 뒤의 `.generated.h` 포함 여부를 확인합니다. |
| `Duplicate interface declaration` | 오류에 표시된 모듈을 확인합니다. 같은 기능이면 원래 헤더를 공유하고, 별도 인터페이스라면 전체 이름을 다르게 지정합니다. |
| `Missing installed dependency manifest` | 인터페이스를 선언한 모듈의 manifest를 헤더와 같은 SDK에서 찾아 `DEPENDENCY_MANIFESTS`에 전달합니다. |
| 유효한 핸들인데 조회 결과가 비어 있음 | 구현 헤더 등록, 생성된 `providers.json`의 매핑, 해당 코드가 들어 있는 모듈의 로드 여부를 확인합니다. 같은 인터페이스에 서로 다른 구현이 중복으로 매칭되는 경우에도 빈 결과가 반환됩니다. |

[← 개발 가이드 목록](https://github.sec.samsung.net/NUI/dali-ui/wiki/Home-(kr)#development-guides)
