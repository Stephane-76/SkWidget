//=============================================================================
// SkShadow (CSS box-shadow)
//=============================================================================
#ifndef SkShadow_hpp
#define SkShadow_hpp

#include "SkFormatShare.hpp"
#include "SkColor.hpp"
#include "SkUnitMetrics.hpp"

using namespace SkRoot;

namespace SkFormat {

	// One CSS box-shadow: offset-x offset-y blur spread color inset.
	// A rule holds a single shadow. Comma-separated lists are not parsed.
	class  alignas(SkAlign) tShadowCss : public tFormatShare {
	private:
		tUnitCss	m_OffsetX;
		tUnitCss	m_OffsetY;
		tUnitCss	m_Blur;
		tUnitCss	m_Spread;
		tBool		m_Inset;
		tColorCss	m_Color;
	public:
		/// @brief		Constructor
		tShadowCss();

		/// @brief		Copy constructor
		/// @param[in]	sShadow tShadowCss&
		tShadowCss(const tShadowCss& sShadow);

		/// @brief		Clear lengths, inset and color
		void Clear();

		/// @brief      Get key of element
		virtual tString Key();

		/// @brief      CSS declaration without the trailing semicolon
		/// @return		tString
		tString Str();

		/// @brief		Assign the length list. Index 0 is offset-x, 1 offset-y,
		///				2 blur (optional), 3 spread (optional).
		/// @param[in]	sVector tVectorUnitCss*
		void ApplyUnits(tVectorUnitCss* sVector);

		/// @brief		Set offset X
		/// @param[in]	sOffset tUnitCss
		void OffsetX(tUnitCss sOffset);

		/// @brief		Get offset X
		/// @return		tUnitCss&
		tUnitCss& OffsetX();

		/// @brief		Set offset Y
		/// @param[in]	sOffset tUnitCss
		void OffsetY(tUnitCss sOffset);

		/// @brief		Get offset Y
		/// @return		tUnitCss&
		tUnitCss& OffsetY();

		/// @brief		Set blur radius
		/// @param[in]	sBlur tUnitCss
		void Blur(tUnitCss sBlur);

		/// @brief		Get blur radius
		/// @return		tUnitCss&
		tUnitCss& Blur();

		/// @brief		Set spread radius
		/// @param[in]	sSpread tUnitCss
		void Spread(tUnitCss sSpread);

		/// @brief		Get spread radius
		/// @return		tUnitCss&
		tUnitCss& Spread();

		/// @brief		Set inset
		/// @param[in]	sInset tBool
		void Inset(tBool sInset);

		/// @brief		Get inset
		/// @return		tBool
		tBool Inset();

		/// @brief		Set color
		/// @param[in]	sColor tColorCss
		void Color(tColorCss sColor);

		/// @brief      Get color
		/// @return		tColorCss&
		tColorCss& Color();

		// Json ===============================================================
		/// @brief		Writer Json.
		/// @param[in]	sWriter Writer<StringBuffer>*
		void Json(Writer<StringBuffer>* sWriter);

		/// @brief		Reader Json.
		/// @param[in]	sValue Value&
		void Json(const rapidjson::Value& sValue);

		/// @brief      True when no length, inset or color is set
		/// @return     tBool
		tBool Empty();

		/// @brief		operator ==
		/// @param[in]	sShadow tShadowCss&
		/// @return		tBool
		tBool operator == (tShadowCss& sShadow);
	};

}

#endif
