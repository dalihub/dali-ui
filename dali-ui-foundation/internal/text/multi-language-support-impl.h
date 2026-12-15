#ifndef DALI_UI_TEXT_MULTI_LANGUAGE_SUPPORT_IMPL_H
#define DALI_UI_TEXT_MULTI_LANGUAGE_SUPPORT_IMPL_H

/*
 * Copyright (c) 2025 Samsung Electronics Co., Ltd.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 */

// EXTERNAL INCLUDES
#include <dali/devel-api/adaptor-framework/style-monitor.h>
#include <dali/devel-api/text-abstraction/font-client.h>
#include <dali/devel-api/text-abstraction/icu.h>
#include <dali/public-api/object/base-object.h>
#include <dali/public-api/signals/connection-tracker.h>
#include <cstddef>
#include <vector>

// INTERNAL INCLUDES
#include <dali-ui-foundation/internal/text/multi-language-support.h>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Text
{
namespace Internal
{
/**
 * @brief Stores valid font ids per script.
 */
struct ValidateFontsPerScript
{
  /**
   * Default constructor.
   */
  ValidateFontsPerScript()
  : mValidFonts()
  {
  }

  /**
   * Default destructor.
   */
  ~ValidateFontsPerScript()
  {
  }

  /**
   * @brief Whether the given @p fontId is in the vector of valid fonts.
   *
   * @param[in] fontId The font id.
   *
   * @return @e true if the font is in the vector of valid fonts.
   */
  bool IsValidFont(FontId fontId) const;

  /**
   * @brief Cache the given @p fontId in the vector of valid fonts.
   *
   * @param[in] fontId The font id.
   */
  void Cache(FontId fontId);

  Vector<FontId> mValidFonts;
};

/**
 * @brief Stores default font ids per script. It can be different sizes for a default font family.
 */
struct DefaultFonts
{
  struct CacheItem
  {
    TextAbstraction::FontDescription description;
    FontId                           fontId;
    PointSize26Dot6                  effectivePointSize{0u}; ///< FontId size after any atlas limitation.
    std::string                      language;               ///< Canonical request language; empty means system defaults.
  };

  /**
   * Default constructor.
   */
  DefaultFonts()
  : mFonts()
  {
  }

  /**
   * Default destructor.
   */
  ~DefaultFonts()
  {
  }

  /**
   * @brief Finds a default font for the given @p size.
   *
   * @param[in] fontClient The font client.
   * @param[in] description The font's description.
   * @param[in] size The given size.
   * @param[in] character Character that the cached font must support.
   * @param[in] language Canonical request language; empty uses system defaults.
   *
   * @return The font id of a default font for the given @p size. If there isn't any font cached it returns 0.
   */
  FontId FindFont(TextAbstraction::FontClient&            fontClient,
                  const TextAbstraction::FontDescription& description,
                  PointSize26Dot6                         size,
                  Character                               character,
                  const std::string&                      language = {}) const;

  /**
   * @brief Caches a default font for its description and request language.
   *
   * @param[in] fontClient The client that owns the font id.
   * @param[in] description The font's description.
   * @param[in] fontId The font id.
   * @param[in] language Canonical request language; empty uses system defaults.
   */
  void Cache(TextAbstraction::FontClient&            fontClient,
             const TextAbstraction::FontDescription& description,
             FontId                                  fontId,
             const std::string&                      language = {});

  std::vector<CacheItem> mFonts;

private:
  FontId mHighestFontId{0u}; ///< Upper bound remains valid when locale changes erase entries.
};

/**
 * @brief Stores one font lookup result within a single language request.
 */
struct FontIdLookupResult
{
  TextAbstraction::FontDescription fontDescription;
  TextAbstraction::PointSize26Dot6 pointSize{0};
  TextAbstraction::FaceIndex       faceIndex{0};
  std::size_t                      variationsMapHash{0u};
  FontId                           fontId{0u};
};

/**
 * @brief Persistent lookup results also own their language key.
 */
struct FontIdLookupCacheItem : FontIdLookupResult
{
  std::string language;
};

/**
 * @brief Multi-language support implementation. @see Text::MultilanguageSupport.
 */
class MultilanguageSupport : public BaseObject, public ConnectionTracker
{
public:
  /**
   * @brief Creates an unreferenced implementation only for BaseHandle construction.
   * @warning Pass the result directly to a BaseHandle-derived handle constructor.
   * The constructor must acquire its first reference (the returned reference count is zero).
   * Use New() when an IntrusivePtr owner is required.
   */
  static DALI_INTERNAL MultilanguageSupport* NewForBaseHandle(bool connectLocaleChangedSignal = true)
  {
    return new MultilanguageSupport(connectLocaleChangedSignal);
  }

  /**
   * Constructor
   */

  static IntrusivePtr<MultilanguageSupport> New(bool connectLocaleChangedSignal = true)
  {
    return IntrusivePtr<MultilanguageSupport>(new MultilanguageSupport(connectLocaleChangedSignal));
  }

  /**
   * @copydoc Dali::Ui::Text::MultilanguageSupport::Get()
   */
  static Text::MultilanguageSupport Get();

  /**
   * @copydoc Dali::Ui::Text::MultilanguageSupport::SetScripts()
   */
  void SetScripts(const Vector<Character>& text, CharacterIndex startIndex, Length numberOfCharacters,
                  Vector<ScriptRun>& scripts);

  /**
   * @copydoc Dali::Ui::Text::MultilanguageSupport::ValidateFonts()
   */
  void ValidateFonts(TextAbstraction::FontClient&            fontClient,
                     const Vector<Character>&                text,
                     const Vector<ScriptRun>&                scripts,
                     const Vector<FontDescriptionRun>&       fontDescriptions,
                     const TextAbstraction::FontDescription& defaultFontDescription,
                     TextAbstraction::PointSize26Dot6        defaultFontPointSize,
                     float                                   fontSizeScale,
                     CharacterIndex                          startIndex,
                     Length                                  numberOfCharacters,
                     Vector<FontRun>&                        fonts,
                     Property::Map*                          variationsMapPtr,
                     const std::string&                      language);

  /**
   * @brief Callback function for when the locale is changed.
   * @param[in] locale The new system locale.
   */
  void OnLocaleChanged(std::string locale);

  /**
   * @brief Invalidates selections in every language after a custom font registration.
   * @param[in] path The registered directory.
   */
  void OnCustomFontAdded(const std::string& path);

  /**
   * @brief Invalidates selections after a system font configuration change.
   * @param[in] monitor The style monitor emitting the notification.
   * @param[in] change The changed style property.
   */
  void OnStyleChanged(Dali::StyleMonitor monitor, Dali::StyleChange::Type change);

  /**
   * @copydoc Dali::Ui::Text::MultilanguageSupport::GetLocale()
   */
  const std::string& GetLocale();

  /**
   * @copydoc Dali::Ui::Text::MultilanguageSupport::SetLocale()
   */
  void SetLocale(const std::string& locale);

  /**
   * @copydoc Dali::Ui::Text::MultilanguageSupport::ClearCache()
   */
  void ClearCache();

  /**
   * @copydoc Dali::Ui::Text::MultilanguageSupport::IsICULineBreakNeeded()
   */
  bool IsICULineBreakNeeded(const std::string& language);

  /**
   * @copydoc Dali::Ui::Text::MultilanguageSupport::UpdateICULineBreak()
   */
  void UpdateICULineBreak(const std::string&              text,
                          TextAbstraction::Length         numberOfCharacters,
                          TextAbstraction::LineBreakInfo* breakInfo,
                          const std::string&              language);

protected:
  MultilanguageSupport(bool connectLocaleChangedSignal = true);

  /**
   * @brief Destructor.
   */

  ~MultilanguageSupport() override;

private:
  TextAbstraction::FontClient mFontClient; ///< Sync singleton instance; empty for worker-owned support.
  TextAbstraction::ICU        mICU;
  ///< Handle to the dali ICU.
  Vector<DefaultFonts*> mDefaultFontPerScriptCache;
  ///< Caches default fonts for a script.
  Vector<ValidateFontsPerScript*> mValidFontsPerScriptCache;
  ///< Caches valid fonts for a script.
  std::vector<FontIdLookupCacheItem> mFontIdLookupCache;
  ///< Caches font ids during this support object's lifetime.

  std::string mLocale;
  bool        mIsICUEnabled : 1;
  bool        mIsICULineBreakNeededForLocale : 1;

  // Methods

  /**
   * @brief Finds a cached font id returned from FontClient::GetFontId().
   * @param[in] fontDescription The requested font description.
   * @param[in] pointSize The requested size in 26.6 points.
   * @param[in] faceIndex The requested face index.
   * @param[in] variationsMapHash Hash of the requested font variations.
   * @param[in] language Canonical request language; empty uses system defaults.
   * @return The cached FontId, or zero on a miss.
   */
  FontId FindCachedFontId(const TextAbstraction::FontDescription& fontDescription,
                          TextAbstraction::PointSize26Dot6        pointSize,
                          TextAbstraction::FaceIndex              faceIndex,
                          std::size_t                             variationsMapHash,
                          const std::string&                      language = {});

  /**
   * @brief Caches a font id returned from FontClient::GetFontId().
   * @param[in] fontDescription The requested font description.
   * @param[in] pointSize The requested size in 26.6 points.
   * @param[in] faceIndex The requested face index.
   * @param[in] variationsMapHash Hash of the requested font variations.
   * @param[in] fontId The selected font id.
   * @param[in] language Canonical request language; empty uses system defaults.
   */
  void CacheFontId(const TextAbstraction::FontDescription& fontDescription,
                   TextAbstraction::PointSize26Dot6        pointSize,
                   TextAbstraction::FaceIndex              faceIndex,
                   std::size_t                             variationsMapHash,
                   FontId                                  fontId,
                   const std::string&                      language = {});

  /**
   * @brief Add the current script to scripts and create new script.
   *
   * @param[in] requestedScript The script of the new script run.
   * @param[in] isRightToLeft The direction of the new script run.
   * @param[in] addScriptCharactersToNewScript Whether to add the pending characters to the new script run or to the
   * current script run.
   * @param[inout] currentScriptRun The current character script run and it will be updated it to the new script run.
   * @param[inout] numberOfAllScriptCharacters The pending characters.
   * @param[inout] scripts The list of scripts.
   * @param[inout] scriptIndex The current index of scripts.
   *
   */
  void AddCurrentScriptAndCreatNewScript(const Script requestedScript, const bool isRightToLeft,
                                         const bool addScriptCharactersToNewScript, ScriptRun& currentScriptRun,
                                         Length& numberOfAllScriptCharacters, Vector<ScriptRun>& scripts,
                                         ScriptRunIndex& scriptIndex);

  /**
   * @brief Checks if an ICU-based line break update is required for the current locale.
   * @note Use only when there is a change in locale to avoid useless calculations.
   * @return If true, icu-based line breaks are required or possible.
   */
  bool IsICULineBreakNeededForLocale();
};

} // namespace Internal

inline static Internal::MultilanguageSupport& GetImplementation(MultilanguageSupport& multilanguageSupport)
{
  DALI_ASSERT_ALWAYS(multilanguageSupport && "multi-language handle is empty");
  BaseObject& handle = multilanguageSupport.GetBaseObject();
  return static_cast<Internal::MultilanguageSupport&>(handle);
}

inline static const Internal::MultilanguageSupport& GetImplementation(const MultilanguageSupport& multilanguageSupport)
{
  DALI_ASSERT_ALWAYS(multilanguageSupport && "multi-language handle is empty");
  const BaseObject& handle = multilanguageSupport.GetBaseObject();
  return static_cast<const Internal::MultilanguageSupport&>(handle);
}

} // namespace Text

} // namespace Ui

} //namespace DALI_NAMESPACE

#endif // DALI_UI_TEXT_MULTI_LANGUAGE_SUPPORT_IMPL_H
