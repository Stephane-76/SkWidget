//=============================================================================
// SKWord  format
/**
 * @page SkWord  Word Processor format
 * @par
 * @par  defines  format for word
 */
 //! Class ancestor of all classes
//=============================================================================
#ifndef tWordFormat_hpp
#define tWordFormat_hpp

#include <SkiaInclude.hpp>
#include <SkWidget.hpp>


using namespace SkRoot;
using namespace SkFormat;

namespace SkWord {

	class tWordFormat : public tFormatShare {
	private:
		// Font ===============================================================
		tString         m_FontName;
		tUnitCss		m_FontSize;
		SkColor			m_FontColor;
		tFontStyle		m_FontStyle;

		tInt			m_Weight;
		tBool			m_Underline;
		tBool			m_Strike;

		// Resolved Skia face. The font manager is shared by tWordFormats.
		SkFontStyle 	m_FontStyleSkia;
		sk_sp<SkTypeface> m_TypeFace;
	public:
		tWordFormat();

		tWordFormat(tString sName, tUnitCss sSize, SkColor sColor, tFontStyle sFontStyle, tInt sWeight, tBool sUnderline = false, tBool sStrike = false);

		virtual ~tWordFormat();

		void SetFormat();

		/// @brief      Method increments identical elem
		void Inc();

		/// @brief      Get key of element
		tString Key() override;

		tString FontName();
		tUnitCss FontSize();
		SkColor	FontColor();
		tFontStyle FontStyle();

		tInt Weight();
		tBool Underline();
		tBool Strike();

		// Instance of Skia Font
		SkFontStyle 	FontStyleSkia();

		sk_sp<SkFontMgr> FontMgr();
		sk_sp<SkTypeface> TypeFace();
	};

	typedef std::map<tString, tWordFormat*> tMapWordFormat;

	//! For managment of Word Format ==========================================
	class tWordFormats : public tClass {
		private:
			//! tWordFormat ===================================================
			tMapWordFormat  m_MapWordFormat;
			// One manager for every cached face. Created on first use.
			sk_sp<SkFontMgr> m_FontMgr;
		public:
			tWordFormats();
			~tWordFormats();

			sk_sp<SkFontMgr> FontMgr();

			// Format Css Word ================================================
			tWordFormat* Get(tString sName, tUnitCss sSize, SkColor sColor, tFontStyle sFontStyle, tInt sWeight, tBool sUnderline = false, tBool sStrike = false);

			void Delete(tWordFormat* sWordFormat);

			static tWordFormats* Instance();
	};

	void DoneWordFormat();

}; // end of name space

#endif