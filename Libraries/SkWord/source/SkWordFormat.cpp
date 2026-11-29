#include "../include/SkWordFormat.hpp"
#include <SkAllocator.hpp>
#include <SkWindow.hpp>

#if defined(__APPLE__)
#include "include/ports/SkFontMgr_mac_ct.h"
#elif defined(_WIN32)
#ifndef SK_BUILD_FOR_WIN
#define SK_BUILD_FOR_WIN
#endif
#include "include/ports/SkTypeface_win.h"
#endif

namespace SkWord {

	tWordFormat::tWordFormat() : tFormatShare(),
		m_FontName(),
		m_FontSize(8, tUnitMetrics::points),
		m_FontColor(t_Color::Black),
		m_FontStyle(tFontStyle::normal),
		m_Weight(400),
		m_Underline(false),
		m_Strike(false),
		m_FontStyleSkia(SkFontStyle::Normal()) {
	}

	tWordFormat::tWordFormat(tString sName, tUnitCss sSize, SkColor sColor, tFontStyle sFontStyle, tInt sWeight, tBool sUnderline, tBool sStrike) : tFormatShare(),
		m_FontName(sName),
		m_FontSize(sSize),
		m_FontColor(sColor),
		m_FontStyle(sFontStyle),
		m_Weight(sWeight),
		m_Underline(sUnderline),
		m_Strike(sStrike),
		m_FontStyleSkia(SkFontStyle::Normal()) {
	}

	tWordFormat::~tWordFormat() {}

	/// @brief      Method increments identical elem
	void tWordFormat::Inc() {
		tFormatShare::Inc();
	}

	tString tWordFormat::FontName() { return(m_FontName); }
	tUnitCss tWordFormat::FontSize() { return(m_FontSize); }
	SkColor	tWordFormat::FontColor() { return(m_FontColor); }
	tFontStyle tWordFormat::FontStyle() { return(m_FontStyle); }

	tInt tWordFormat::Weight() { return(m_Weight); }
	tBool tWordFormat::Underline() { return(m_Underline); }
	tBool tWordFormat::Strike() { return(m_Strike); }

	// Instance of Skia Font
	SkFontStyle 	tWordFormat::FontStyleSkia() { return(m_FontStyleSkia); }

	sk_sp<SkFontMgr> tWordFormat::FontMgr() { return(tWordFormats::Instance()->FontMgr()); }
	sk_sp<SkTypeface> tWordFormat::TypeFace() { return(m_TypeFace); }

	static tString FormatKey(tString sName, tUnitCss sSize, SkColor sColor, tFontStyle sFontStyle, tInt sWeight, tBool sUnderline, tBool sStrike) {
		tStringStream wStream;
		wStream << sName << ":";
		wStream << sSize.Str() << ":";
		wStream << sColor << ":";
		wStream << sWeight << ":";
		wStream << tInt(sFontStyle) << ":";
		wStream << (sUnderline ? 1 : 0) << ":";
		wStream << (sStrike ? 1 : 0);
		return(wStream.str());
	}

	tString tWordFormat::Key() {
		return(FormatKey(m_FontName, m_FontSize, m_FontColor, m_FontStyle, m_Weight, m_Underline, m_Strike));
	};

	void tWordFormat::SetFormat() {
		// SkFontStyle takes the CSS weight as a number. 350 stays 350.
		SkFontStyle::Slant wSlant = SkFontStyle::kUpright_Slant;
		switch (m_FontStyle) {
		case tFontStyle::italic:  wSlant = SkFontStyle::kItalic_Slant; break;
		case tFontStyle::oblique: wSlant = SkFontStyle::kOblique_Slant; break;
		default: break;
		}
		tInt wWeight = m_Weight;
		if (wWeight < 1) wWeight = 1;
		if (wWeight > 1000) wWeight = 1000;
		m_FontStyleSkia = SkFontStyle(wWeight, SkFontStyle::kNormal_Width, wSlant);

		// Same manager as the widgets, so a family they can draw is one the editor can draw.
		sk_sp<SkFontMgr> wFontMgr;
		SkUI::tWindow* wWindow = SkUI::tWindow::Instance();
		if (wWindow != nullptr && wWindow->FontMgr() != nullptr) {
			wFontMgr = wWindow->FontMgr();
		} else {
			wFontMgr = tWordFormats::Instance()->FontMgr();
		}
		m_TypeFace = sk_sp<SkTypeface>(wFontMgr->matchFamilyStyle(m_FontName.c_str(), m_FontStyleSkia));
		if (m_TypeFace == nullptr) {
			m_TypeFace = sk_sp<SkTypeface>(wFontMgr->matchFamilyStyle("Arial", m_FontStyleSkia));
		}
	}

	//! For managment of Word Format ==========================================
	

	static tWordFormats* StaticSharWordFormatContainer = nullptr;

	tWordFormats::tWordFormats() : tClass() {}
	tWordFormats::~tWordFormats() {
		// Drop every face still cached. A forgotten Get must not outlive shutdown.
		tMapWordFormat::iterator wIterator;
		for (wIterator = m_MapWordFormat.begin(); wIterator != m_MapWordFormat.end(); wIterator++) {
			delete((*wIterator).second);
		}
		m_MapWordFormat.clear();
	};

	sk_sp<SkFontMgr> tWordFormats::FontMgr() {
		if (m_FontMgr == nullptr) {
#if defined(__APPLE__)
			m_FontMgr = SkFontMgr_New_CoreText(nullptr);
#elif defined(_WIN32)
			m_FontMgr = SkFontMgr_New_DirectWrite();
#else
			m_FontMgr = SkFontMgr::RefEmpty();
#endif
		}
		return(m_FontMgr);
	}

		// Format Css Word ================================================
	tWordFormat* tWordFormats::Get(tString sName, tUnitCss sSize, SkColor sColor, tFontStyle sFontStyle, tInt sWeight, tBool sUnderline, tBool sStrike) {
		tWordFormat* wResult;
		tMapWordFormat::iterator wIterator;
		tString wKey = FormatKey(sName, sSize, sColor, sFontStyle, sWeight, sUnderline, sStrike);
		wIterator = m_MapWordFormat.find(wKey);
		if (wIterator != m_MapWordFormat.end()) {
			wResult = (*wIterator).second;
		}
		else {
			wResult = new tWordFormat(sName, sSize, sColor, sFontStyle, sWeight, sUnderline, sStrike);
			wResult->SetFormat();
			m_MapWordFormat[wKey] = wResult;
		}
		// One reference for the caller. Delete releases it.
        wResult->Inc();
        
		return(wResult);
	};

	void tWordFormats::Delete(tWordFormat* sWordFormat) {
		if (sWordFormat != nullptr) {
			sWordFormat->Dec();
            if (sWordFormat->IsNotUse()) {
				tMapWordFormat::iterator wIterator;
				tString wKey = sWordFormat->Key();
				wIterator = m_MapWordFormat.find(wKey);
				if (wIterator != m_MapWordFormat.end()) {
					delete(sWordFormat);
					m_MapWordFormat.erase(wIterator);
				}
			}
		}
	}

	tWordFormats* tWordFormats::Instance() {
		if (StaticSharWordFormatContainer == nullptr) {
			StaticSharWordFormatContainer = new tWordFormats();
		}
		return(StaticSharWordFormatContainer);
	}


	void DoneWordFormat() {
		if (StaticSharWordFormatContainer != nullptr) { delete(StaticSharWordFormatContainer); }
	};

}; // enf of name space
