
#include "../include/SkDelegateCss.hpp"
#include "../include/SkWidget.hpp"

#include <vector>

#define _DebugDelegateCss
#define DebugMargin
#define DebugPadding

namespace SkUI {

	tInt tDelegateCss::s_Generation = 0;

	void tDelegateCss::StylesChanged() {
		s_Generation++;
	}

	void tDelegateCss::CheckGeneration() {
		if (m_Generation == s_Generation) {
			return;
		}
		// The rules this delegate points to are gone. m_Key stays: it only names
		// the pseudo the widget showed, and InitFormat finds its rule again.
		m_MapFormat.clear();
		m_Cascade.clear();
		m_Format = nullptr;
		m_Rule = nullptr;
		m_ParentFormat = nullptr;
		m_Generation = s_Generation;
	}

	tDelegateCss::tDelegateCss() : tClass(),
		m_Widget(nullptr),
		m_FormatRoot(nullptr),
		m_Cascade(),
		m_Format(nullptr),
		m_Rule(nullptr),
		m_Key("root"),
		m_Generation(s_Generation),
		m_ParentFormat(nullptr),
		m_Computed(),
		m_Rect{ 0, 0, 0, 0 },
		m_Margin{ 0, 0, 0, 0 },
		m_Padding{ 0, 0, 0, 0 },
		m_Border{ 0, 0, 0, 0 },
		m_MarginBorderPadding{ 0, 0, 0, 0 },
		m_Radius{ 0, 0, 0, 0 },
		m_RadiusShadow{ 0,0,0,0 },
		m_BorderLeft(),
		m_BorderTop(),
		m_BorderRight(),
		m_BorderBottom(),
		m_Zoom(1),
		m_OnePass(true),
		m_HasTint(false),
		m_Tint(0) {};
		

	tDelegateCss::~tDelegateCss() {};



	// "pane inspector" is two classes. A single token, including "menu.item", stays whole.
	static void ClassTokens(const tString& sClass, std::vector<tString>& sTokens) {
		tString wToken;
		for (tChar wChar : sClass) {
			if ((wChar == ' ') || (wChar == '\t') || (wChar == '\n') || (wChar == '\r')) {
				if (!wToken.empty()) {
					sTokens.push_back(wToken);
					wToken.clear();
				}
			} else {
				wToken.push_back(wChar);
			}
		}
		if (!wToken.empty()) {
			sTokens.push_back(wToken);
		}
	}

	// Later classes overlay only the properties they set. The key is cached by MergeInPlace.
	static tString MergeClassKeys(tFormatRoot* sFormatRoot, const std::vector<tString>& sKeys) {
		tString wPivot;
		for (const tString& wKey : sKeys) {
			if (sFormatRoot->Format(wKey) == nullptr) {
				continue;
			}
			if (wPivot.empty()) {
				wPivot = wKey;
			} else if (sFormatRoot->MergeInPlace(wPivot, wKey) != nullptr) {
				wPivot = "@" + wPivot + "@" + wKey;
			}
		}
		return(wPivot);
	}

	void tDelegateCss::InitFormat(tFormatRoot* sFormatRoot, tString sClass, tString sId, tString sItem, tString sScreen) {
		CheckGeneration();
		m_FormatRoot = sFormatRoot;
		// The map is filled once. A later class or id must build it again.
		tString wCascade = sClass + "\n" + sId + "\n" + sItem + "\n" + sScreen;
		if (wCascade != m_Cascade) {
			m_MapFormat.clear();
			m_Cascade = wCascade;
		}
		// The cascade: every class of the attribute left to right, then the #id
		// rule on top. Each one overlays only the properties it sets.
		std::vector<tString> wKeys;
		if (sClass != "") {
			std::vector<tString> wTokens;
			ClassTokens(sClass, wTokens);
			for (const tString& wToken : wTokens) {
				tString wName = wToken;
				if (sItem != "") {
					wName += "." + sItem;
				}
				wKeys.push_back("." + wName);
				if (sScreen != "") {
					wKeys.push_back("." + sScreen + wName);
				}
			}
		}
		if (sId != "") {
			wKeys.push_back("#" + sId);
			if (sScreen != "") {
				wKeys.push_back("#" + sScreen + sId);
			}
		}
		tString wRootKey = MergeClassKeys(sFormatRoot, wKeys);
		if ((wRootKey != "") && (m_MapFormat["root"] == nullptr)) {
			m_MapFormat["root"] = sFormatRoot->Format(wRootKey);
			const tChar* wPseudos[] = { "active", "hover", "focus", "disabled", "enabled" };
			for (const tChar* wPseudo : wPseudos) {
				std::vector<tString> wPseudoKeys;
				wPseudoKeys.push_back(wRootKey);
				for (const tString& wKey : wKeys) {
					wPseudoKeys.push_back(wKey + ":" + wPseudo);
				}
				tString wMerged = MergeClassKeys(sFormatRoot, wPseudoKeys);
				if ((wMerged != "") && (wMerged != wRootKey)) {
					m_MapFormat[wPseudo] = sFormatRoot->Format(wMerged);
				}
			}
		}
		m_Format = m_MapFormat["root"];
		m_Rule = m_Format;
		ApplyInherit();
	}

	tFormatCss* tDelegateCss::SetFormat(tFormatRoot* sFormatRoot, tString sKey) {
		CheckGeneration();
		tMapFormatCssIterator wIterator;
		wIterator = m_MapFormat.find(sKey);
		if (wIterator == m_MapFormat.end() || (*wIterator).second == nullptr) {
			return(nullptr);
		}
		m_Key = sKey;
		m_Rule = (*wIterator).second;
		ApplyInherit();
		return(m_Format);
	}

	void tDelegateCss::Inherit(tFormatCss* sParent) {
		CheckGeneration();
		m_ParentFormat = sParent;
		ApplyInherit();
	}

	void tDelegateCss::ApplyInherit() {
		// The pooled rule is shared by every widget of that class. Inheritance
		// is written on the per-widget copy only.
		if (m_ParentFormat == nullptr || m_FormatRoot == nullptr) {
			m_Format = m_Rule;
			ApplyTint();
			return;
		}

		if (m_Rule != nullptr) {
			m_Computed = *m_Rule;
		}
		else {
			m_Computed = tFormatCss();
		}

		tBool wInherited = false;
		if (m_Computed.Color().NotUse() && !m_ParentFormat->Color().NotUse()) {
			tColorCss& wDst = m_Computed.Color();
			tColorCss& wSrc = m_ParentFormat->Color();
			wDst.Color(wSrc.Color());
			wDst.Opacity(wSrc.Opacity());
			wInherited = true;
		}

		tFontCss* wParentFont = m_ParentFormat->Font(m_FormatRoot);
		tFontCss* wOwnFont = (m_Rule != nullptr) ? m_Rule->Font(m_FormatRoot) : nullptr;
		if (wParentFont != nullptr) {
			if (wOwnFont == nullptr) {
				m_Computed.Font(m_ParentFormat->Font());
			}
			else {
				// Parent first, then the child's specified longhands.
				tFontCss wFont(*wParentFont);
				wFont.Merge(wOwnFont);
				m_Computed.Font(m_FormatRoot->StoreFont(wFont));
			}
			wInherited = true;
		}

		tTextCss* wParentText = m_ParentFormat->Text(m_FormatRoot);
		tTextCss* wOwnText = (m_Rule != nullptr) ? m_Rule->Text(m_FormatRoot) : nullptr;
		tBool wInheritAlign = (wOwnText == nullptr || wOwnText->TextAlign() == tTextAlign::notuse)
			&& wParentText != nullptr && wParentText->TextAlign() != tTextAlign::notuse;
		tBool wInheritWrap = (wOwnText == nullptr || wOwnText->TextWrap() == tTextWrap::notuse)
			&& wParentText != nullptr && wParentText->TextWrap() != tTextWrap::notuse;
		if (wInheritAlign || wInheritWrap) {
			tTextCss wText;
			if (wOwnText != nullptr) {
				wText.Merge(wOwnText);
			}
			if (wInheritAlign) wText.TextAlign(wParentText->TextAlign());
			if (wInheritWrap) wText.TextWrap(wParentText->TextWrap());
			m_Computed.Text(m_FormatRoot->StoreText(wText));
			wInherited = true;
		}

		if (m_Rule == nullptr && !wInherited) {
			m_Format = nullptr;
			return;
		}
		m_Format = &m_Computed;
		ApplyTint();
	}

	void tDelegateCss::TintBackground(tColor sColor) {
		m_HasTint = true;
		m_Tint = sColor;
		ApplyTint();
	}

	void tDelegateCss::ApplyTint() {
		if (!m_HasTint || (m_Format == nullptr)) {
			return;
		}
		// Copy off a pooled rule before writing. The copy belongs to this widget.
		if (m_Format != &m_Computed) {
			m_Computed = *m_Format;
			m_Format = &m_Computed;
		}
		tColorCss& wBackground = m_Computed.BackgroundColor();
		wBackground.Color(m_Tint);
		wBackground.Opacity(1);
		wBackground.NotUse(false);
	}

	tFormatCss* tDelegateCss::Format() {
		CheckGeneration();
		return(m_Format);
	}

	tFormatCss* tDelegateCss::RootFormat() {
		CheckGeneration();
		tMapFormatCssIterator wIterator = m_MapFormat.find("root");
		if (wIterator == m_MapFormat.end()) return(nullptr);
		return((*wIterator).second);
	}
	tString tDelegateCss::Key() { return(m_Key); }

	tBool tDelegateCss::HasSpeudoClass(tString sKey) {
		CheckGeneration();
		tMapFormatCssIterator wIterator;
		wIterator = m_MapFormat.find(sKey);
		return(wIterator != m_MapFormat.end());
	}

	void tDelegateCss::Rect(SkRect sRect) {
		m_Rect = sRect;
	};

	SkRect tDelegateCss::Rect() { return(m_Rect); };

	void SetUnitRectCss(tUnitRectCss* sUnitRectCss,SkRect& sRect,SkRect& sSizeRect,tUnitCss& sLeft, tUnitCss& sTop, tUnitCss& sRight, tUnitCss& sBottom,SkScalar sZoom) {
		sSizeRect=sSizeRect.MakeLTRB(0, 0, 0, 0);
		if (!sUnitRectCss->All().Empty()) {
			sLeft = sUnitRectCss->All();
			sTop = sUnitRectCss->All();
			sRight = sUnitRectCss->All();
			sBottom = sUnitRectCss->All();
		}
		if (!sUnitRectCss->Left().Empty()) sLeft = sUnitRectCss->Left();
		if (!sUnitRectCss->Top().Empty()) sTop = sUnitRectCss->Top();
		if (!sUnitRectCss->Right().Empty()) sRight = sUnitRectCss->Right();
		if (!sUnitRectCss->Bottom().Empty()) sBottom = sUnitRectCss->Bottom();

		// Calculate Rect Size
		if (!sLeft.Empty()) sSizeRect.fLeft = sLeft.SizePixels(sRect.width()) * sZoom;
		if (!sTop.Empty()) sSizeRect.fTop = sTop.SizePixels(sRect.height()) * sZoom;
		if (!sRight.Empty()) sSizeRect.fRight = sRight.SizePixels(sRect.width()) * sZoom;
		if (!sBottom.Empty()) sSizeRect.fBottom = sBottom.SizePixels(sRect.height()) * sZoom;

		// Adapt sRect
		sRect.fLeft += sSizeRect.fLeft;
		sRect.fTop += sSizeRect.fTop;
		sRect.fRight -= sSizeRect.fRight;
		sRect.fBottom -= sSizeRect.fBottom;
	}

	void tDelegateCss::SetMarginBorderAndPadding(SkRect sRect, SkScalar sZoom) {
		CheckGeneration();
		m_Rect = sRect;
		m_Zoom = sZoom;
		m_Margin = m_Rect;
		m_Padding = { 0,0,0,0 };
		m_Border = { 0,0,0,0 };
	
		m_MarginBorderPadding = { 0, 0, 0, 0 };
		m_Radius = { 0, 0, 0, 0 };
		m_RadiusShadow = { 0,0,0,0 };
		m_BorderLeft.Clear();
		m_BorderTop.Clear();
		m_BorderRight.Clear();
		m_BorderBottom.Clear();

		tUnitCss wMarginLeft;
		tUnitCss wMarginTop;
		tUnitCss wMarginRight;
		tUnitCss wMarginBottom;

		SkRect wSizeRect;
		if (m_Format != nullptr) {
			tUnitRectCss* wMarginCss = m_Format->Margin(m_FormatRoot);
			if (wMarginCss != nullptr) {
				SetUnitRectCss(wMarginCss, m_Margin, wSizeRect, wMarginLeft, wMarginTop, wMarginRight, wMarginBottom, m_Zoom);
				m_MarginBorderPadding.fLeft += wSizeRect.fLeft;
				m_MarginBorderPadding.fTop += wSizeRect.fTop;
				m_MarginBorderPadding.fRight += wSizeRect.fRight;
				m_MarginBorderPadding.fBottom += wSizeRect.fBottom;
			}
		}
		tUnitCss wPaddingLeft;
		tUnitCss wPaddingTop;
		tUnitCss wPaddingRight;
		tUnitCss wPaddingBottom;
		if (m_Format != nullptr) {
			tUnitRectCss* wPaddingCss = m_Format->Padding(m_FormatRoot);
			if (wPaddingCss != nullptr) {
				SetUnitRectCss(wPaddingCss, m_Padding, wSizeRect, wPaddingLeft, wPaddingTop, wPaddingRight, wPaddingBottom, m_Zoom);
				m_MarginBorderPadding.fLeft += wSizeRect.fLeft;
				m_MarginBorderPadding.fTop += wSizeRect.fTop;
				m_MarginBorderPadding.fRight += wSizeRect.fRight;
				m_MarginBorderPadding.fBottom += wSizeRect.fBottom;
			}
		}
		
		// Set Padding
		m_Padding.fLeft += m_Margin.fLeft;
		m_Padding.fTop += m_Margin.fTop;
		m_Padding.fRight += m_Margin.fRight;
		m_Padding.fBottom += m_Margin.fBottom;

		if (m_Format != nullptr) {
			tBorderRectCss* wBorderRectCss = m_Format->BorderRect(m_FormatRoot);
			if (wBorderRectCss) {
				if (!wBorderRectCss->All().Empty()) {
					m_BorderLeft = wBorderRectCss->All();
					m_BorderTop = wBorderRectCss->All();
					m_BorderRight = wBorderRectCss->All();
					m_BorderBottom = wBorderRectCss->All();
				}
				if (!wBorderRectCss->Left().Empty())	m_BorderLeft.Merge(wBorderRectCss->Left());
				if (!wBorderRectCss->Top().Empty())		m_BorderTop.Merge(wBorderRectCss->Top());
				if (!wBorderRectCss->Right().Empty())	m_BorderRight.Merge(wBorderRectCss->Right());
				if (!wBorderRectCss->Bottom().Empty())	m_BorderBottom.Merge(wBorderRectCss->Bottom());

				// SizePixel use m_Rect for % (percent on units)
				if (!m_BorderLeft.Empty())	m_Border.fLeft = m_BorderLeft.Width().SizePixels(m_Rect.width()) * m_Zoom;
				if (!m_BorderTop.Empty())	m_Border.fTop = m_BorderTop.Width().SizePixels(m_Rect.height()) * m_Zoom;
				if (!m_BorderRight.Empty())	m_Border.fRight = m_BorderRight.Width().SizePixels(m_Rect.width()) * m_Zoom;
				if (!m_BorderBottom.Empty())m_Border.fBottom = m_BorderBottom.Width().SizePixels(m_Rect.height()) * m_Zoom;

				m_MarginBorderPadding.fLeft += m_Border.fLeft;
				m_MarginBorderPadding.fTop += m_Border.fTop;
				m_MarginBorderPadding.fRight += m_Border.fRight;
				m_MarginBorderPadding.fBottom += m_Border.fBottom;

				// For Radius Percent
				SkScalar wSizeRadius;
				if (m_Rect.width() < m_Rect.height()) {
					wSizeRadius = m_Rect.width();
				}
				else {
					wSizeRadius = m_Rect.height();
				}

				if (!wBorderRectCss->Radius().Empty()) {
					SkScalar wSize = wBorderRectCss->Radius().SizePixels(wSizeRadius);
					m_Radius.fLeft = wSize;
					m_Radius.fTop = wSize;
					m_Radius.fRight = wSize;
					m_Radius.fBottom = wSize;
				}

				if (!wBorderRectCss->TopLeftRadius().Empty()) m_Radius.fLeft = wBorderRectCss->TopLeftRadius().SizePixels(wSizeRadius) * m_Zoom;
				if (!wBorderRectCss->TopRightRadius().Empty()) m_Radius.fTop = wBorderRectCss->TopRightRadius().SizePixels(wSizeRadius) * m_Zoom;
				if (!wBorderRectCss->BottomLeftRadius().Empty()) m_Radius.fRight = wBorderRectCss->BottomLeftRadius().SizePixels(wSizeRadius) * m_Zoom;
				if (!wBorderRectCss->BottomRightRadius().Empty()) m_Radius.fBottom = wBorderRectCss->BottomRightRadius().SizePixels(wSizeRadius) * m_Zoom;
			}
			// Set Padding
			m_Padding.fLeft += m_Border.fLeft;
			m_Padding.fTop += m_Border.fTop;
			m_Padding.fRight -= m_Border.fRight;
			m_Padding.fBottom -= m_Border.fBottom;

			m_OnePass = ((m_BorderLeft == m_BorderTop) && (m_BorderTop == m_BorderRight) && (m_BorderRight == m_BorderBottom));
		}

	}

	
	void  tDelegateCss::SetMarginBorderAndPadding(tWidget* sWidget) {
		CheckGeneration();
		m_Widget = sWidget;
		m_Margin = SkRect::MakeEmpty();
		m_Border = SkRect::MakeEmpty();
		m_Padding = SkRect::MakeEmpty();
		m_MarginBorderPadding = SkRect::MakeEmpty();
		m_Radius = SkRect::MakeEmpty();
		m_Zoom = sWidget->Zoom();
		if (m_Format != nullptr) {
			if (sWidget->m_Parent != nullptr) {
				// A px length is CSS pixels and joins the widget zoom. A percent is already a share of the parent.
				auto wCssLength = [](tUnitCss sUnit, SkScalar sRef, SkScalar sZoom) {
					if (sUnit.Unit() == tUnitMetrics::percent) return sUnit.SizePixels(sRef);
					return sUnit.SizePixels(sRef) * sZoom;
				};
				// The width and the height written on the widget (XML attribute or property) win over
				// the rule, like left, top and the layout. The rule only sizes an axis the widget leaves auto.
				if (!m_Format->Width().Empty() && sWidget->m_UnitWidth.Empty()) {
					SkRect wPadding=sWidget->m_Parent->m_DelegateCss.PaddingRect();
					SkScalar wRight = wCssLength(m_Format->Width(), wPadding.width(), sWidget->Zoom());
					sWidget->m_Size.fX = wRight;
					m_Rect.fLeft = 0;
					m_Rect.fRight = wRight;
				}
				if (!m_Format->Height().Empty() && sWidget->m_UnitHeight.Empty()) {
					SkRect wPadding=sWidget->m_Parent->m_DelegateCss.PaddingRect();
					SkScalar wHeight = wCssLength(m_Format->Height(), wPadding.height(), sWidget->Zoom());
					sWidget->m_Size.fY = wHeight;
					m_Rect.fTop = 0;
					m_Rect.fBottom = wHeight;
				}

				SkRect wPadding = sWidget->m_Parent->m_DelegateCss.PaddingRect();
				SkScalar wWidth = sWidget->ClampAxis(sWidget->m_Size.fX, wPadding.width(), true);
				SkScalar wHeight = sWidget->ClampAxis(sWidget->m_Size.fY, wPadding.height(), false);
				if (wWidth != sWidget->m_Size.fX) {
					sWidget->m_Size.fX = wWidth;
					m_Rect.fRight = m_Rect.fLeft + wWidth;
				}
				if (wHeight != sWidget->m_Size.fY) {
					sWidget->m_Size.fY = wHeight;
					m_Rect.fBottom = m_Rect.fTop + wHeight;
				}

			}
		}
		SetMarginBorderAndPadding(m_Rect, m_Zoom);


		assert((sWidget->m_Size.fX >= 0) && (sWidget->m_Size.fY >= 0));
	};



	SkScalar tDelegateCss::SizeBorder() {
		SkScalar wResult = m_Border.fLeft;
		if (m_Border.fRight > wResult ) wResult = m_Border.fRight;
		if (m_Border.fTop >  wResult) wResult = m_Border.fTop;
		if (m_Border.fBottom > wResult) wResult = m_Border.fBottom;
		return(wResult);
	}


	// Skia's mask blur uses sigma. This is SkBlurMask::ConvertRadiusToSigma.
	static SkScalar SigmaFromCssBlur(SkScalar sRadius) {
		return sRadius > 0 ? 0.57735f * sRadius + 0.5f : 0;
	}

	SkScalar tDelegateCss::LengthPx(tUnitCss& sUnit, SkScalar sRef) {
		if (sUnit.Empty()) return 0;
		return sUnit.SizePixels(sRef) * m_Zoom;
	}

	SkRect tDelegateCss::ShadowOutset() {
		CheckGeneration();
		SkRect wPad = SkRect::MakeEmpty();
		if (m_Format == nullptr || m_FormatRoot == nullptr || m_Format->Shadow() == 0) return wPad;
		tShadowCss* wShadow = m_FormatRoot->Shadow(m_Format->Shadow());
		if (wShadow == nullptr || wShadow->Empty() || wShadow->Inset()) return wPad;

		SkScalar wDx = LengthPx(wShadow->OffsetX(), m_Rect.width());
		SkScalar wDy = LengthPx(wShadow->OffsetY(), m_Rect.height());
		SkScalar wBlur = LengthPx(wShadow->Blur(), m_Rect.width());
		SkScalar wSpread = LengthPx(wShadow->Spread(), m_Rect.width());
		// The blur kernel reaches about two CSS radii past the shape.
		SkScalar wExtent = wBlur * 2 + wSpread;
		if (wExtent < 0) wExtent = 0;

		SkScalar wLeft = -wDx + wExtent;
		SkScalar wRight = wDx + wExtent;
		SkScalar wTop = -wDy + wExtent;
		SkScalar wBottom = wDy + wExtent;
		if (wLeft < 0) wLeft = 0;
		if (wRight < 0) wRight = 0;
		if (wTop < 0) wTop = 0;
		if (wBottom < 0) wBottom = 0;
		wPad.setLTRB(wLeft, wTop, wRight, wBottom);
		return wPad;
	}


	void tDelegateCss::BorderIterate(SkCanvas* sCanvas, SkRRect& sOuter,SkRect& sRectInner, SkPoint sRadi[4]) {
		SkRRect wInner;
		wInner.setRectRadii(sRectInner, sRadi);

		SkPathBuilder wPathInner;
		wPathInner.addRRect(wInner);

		tBorderStyle wBorderStyle = tBorderStyle::solid;

		SkScalar  wCenterX = m_Rect.width() / 2;
		SkScalar  wCenterY = m_Rect.height() / 2;

		SkScalar wSizePen = 0;

		SkScalar  wSizeBorder = SizeBorder() * 4;
		SkScalar wPass = 1;
		if (!m_OnePass) {
			wPass = 4;
		}

		for (tInt wPos = 0; wPos != wPass; wPos++) {

			SkRRect wOuter1 = sOuter;
			SkRRect wOuter2 = sOuter;

			SkPathBuilder wPathBorder;
			SkPaint wPaint;
			tColor wColor = t_Color::Black;
			tFloat wOpacity = 1;
			// Choisit le style et la couleur suivant la BorderPos
			switch (wPos) {
			case 0: {	// Left
				wSizePen = m_Border.fLeft;
	
				if (m_BorderLeft.BorderStyle() != tBorderStyle::none)	wBorderStyle = m_BorderLeft.BorderStyle();
				if (!m_BorderLeft.Color().NotUse()) wColor = m_BorderLeft.Color().Color();
				wOpacity = m_BorderLeft.Color().Opacity();
				if (!m_OnePass) {
					wPathBorder.moveTo(0, 0);
					wPathBorder.lineTo(wCenterX, wCenterY);
					wPathBorder.lineTo(0, m_Rect.height());
					wPathBorder.lineTo(0, 0);
					wPathBorder.close();
				}
				break;
			}
			case 1: {	// Top
				wSizePen = m_Border.fTop;

				if (m_BorderTop.BorderStyle() != tBorderStyle::none)	wBorderStyle = m_BorderTop.BorderStyle();
				if (!m_BorderTop.Color().NotUse()) wColor = m_BorderTop.Color().Color();
				wOpacity = m_BorderTop.Color().Opacity();
				if (!m_OnePass) {
					wPathBorder.moveTo(0, 0);
					wPathBorder.lineTo(wCenterX, wCenterY);
					wPathBorder.lineTo(m_Rect.width(), 0);
					wPathBorder.lineTo(0, 0);
					wPathBorder.close();
				}
				break;
			}
			case 2: {	// Right
				wSizePen = m_Border.fRight;
	
				if (m_BorderRight.BorderStyle() != tBorderStyle::none)	wBorderStyle = m_BorderRight.BorderStyle();
				if (!m_BorderRight.Color().NotUse()) wColor = m_BorderRight.Color().Color();
				wOpacity = m_BorderRight.Color().Opacity();
				if (!m_OnePass) {
					wPathBorder.moveTo(m_Rect.width(), 0);
					wPathBorder.lineTo(wCenterX, wCenterY);
					wPathBorder.lineTo(m_Rect.width(), m_Rect.height());
					wPathBorder.lineTo(m_Rect.width(), 0);
					wPathBorder.close();
				}
				break;
			}
			case 3: { // Bottom
				wSizePen = m_Border.fBottom;
		
				if (m_BorderBottom.BorderStyle() != tBorderStyle::none)	wBorderStyle = m_BorderBottom.BorderStyle();
				if (!m_BorderBottom.Color().NotUse()) wColor = m_BorderBottom.Color().Color();
				wOpacity = m_BorderBottom.Color().Opacity();
				if (!m_OnePass) {
					wPathBorder.moveTo(0, m_Rect.height());
					wPathBorder.lineTo(wCenterX, wCenterY);
					wPathBorder.lineTo(m_Rect.width(), m_Rect.height());
					wPathBorder.lineTo(0, m_Rect.height());
					wPathBorder.close();
				}
				break;
			}
			}

			wPaint.reset();
			wPaint.setStyle(SkPaint::kStroke_Style);
			wPaint.setColor(wColor);
			wPaint.setAlpha(U8CPU(wOpacity * 255));
			wPaint.setStrokeWidth(wSizeBorder);

			wPaint.setDither(true);
			wPaint.setAntiAlias(true);


			// Get Border size max
			SkScalar wStyleIter = SizeBorder();
			sCanvas->save();

			switch (wBorderStyle) {
			case tBorderStyle::dotted:
			case tBorderStyle::dashed: {
				switch (wBorderStyle) {
				case tBorderStyle::dotted: {
					SkScalar wInter[] = { wStyleIter * m_Zoom,wStyleIter * m_Zoom };
					wPaint.setPathEffect(SkDashPathEffect::Make({wInter, 2}, 1));
					break;
				}
				case tBorderStyle::dashed: {
					SkScalar wInter[] = { wStyleIter * m_Zoom,wStyleIter * 1.5f * m_Zoom };
					wPaint.setPathEffect(SkDashPathEffect::Make({wInter, 2}, 1));
					break;
				}
                default: break;
				}
				sCanvas->clipPath(wPathInner.snapshot(), SkClipOp::kDifference, true);
				if (!m_OnePass) sCanvas->clipPath(wPathBorder.snapshot(), SkClipOp::kIntersect, true);
				SkPathBuilder wPathOuter;
				wPathOuter.addRRect(wOuter1);
				wPathOuter.addRRect(wOuter2);

				sCanvas->drawPath(wPathOuter.snapshot(), wPaint);
				break;
			}
			case tBorderStyle::solid: {
				// Fill the band between the outer and inner shapes. A stroke centered
				// on the outer edge leaves a second rim, which shows on a circle.
				SkPaint wFill;
				wFill.setAntiAlias(true);
				wFill.setDither(true);
				wFill.setStyle(SkPaint::kFill_Style);
				wFill.setColor(wColor);
				wFill.setAlpha(U8CPU(wOpacity * 255));
				SkPathBuilder wBand;
				wBand.setFillType(SkPathFillType::kEvenOdd);
				wBand.addRRect(sOuter);
				wBand.addRRect(wInner);
				if (!m_OnePass) {
					sCanvas->clipPath(wPathBorder.snapshot(), SkClipOp::kIntersect, true);
				}
				sCanvas->drawPath(wBand.detach(), wFill);
				break;
			}

			case tBorderStyle::_double: {
				wPaint.setStrokeWidth(SkScalar(wSizePen / 1.5));
				SkRect wRect1 = m_Margin;
				// Set Rect External
				wOuter1.setRectRadii(wRect1, sRadi);

				// Set Rect Internal
				SkRect wRect2 = wRect1;
				//wSizePen = wSizePen *(3 /2);
				// Set Rect internal
				wRect2.fLeft += wSizePen;
				wRect2.fTop += wSizePen;
				wRect2.fRight -=  wSizePen;
				wRect2.fBottom -= wSizePen;
				wOuter2.setRectRadii(wRect2, sRadi);

				sCanvas->clipPath(wPathInner.snapshot(), SkClipOp::kDifference, true);
				if (!m_OnePass) sCanvas->clipPath(wPathBorder.snapshot(), SkClipOp::kIntersect, true);
				SkPathBuilder wPathOuter;
				wPathOuter.addRRect(wOuter1);
				wPathOuter.addRRect(wOuter2);

				sCanvas->drawPath(wPathOuter.snapshot(), wPaint);


				break;
			}
			case tBorderStyle::groove:
			case tBorderStyle::ridge:
			case tBorderStyle::inset:
			case tBorderStyle::outset: {
				wPaint.setStrokeWidth(wSizePen);

				SkRect wRect1 = m_Margin;
				// Set Rect External
				wOuter1.setRectRadii(wRect1, sRadi);

				// Set Rect Internal
				SkRect wRect2 = wRect1;
				// Set Rect internal
				wRect2.fLeft += wSizePen;
				wRect2.fTop += wSizePen;
				wRect2.fRight -= wSizePen;
				wRect2.fBottom -= wSizePen;
				
				wOuter2.setRectRadii(wRect2, sRadi);

				sCanvas->clipPath(wPathInner.snapshot(), SkClipOp::kDifference, true);
				sCanvas->clipPath(wPathBorder.snapshot(), SkClipOp::kIntersect, true);

				SkPathBuilder wPathOuter1;
				wPathOuter1.addRRect(wOuter1);

				//wPaint.setColor(SK_ColorYELLOW); // wBrightenColor);

				sCanvas->drawPath(wPathOuter1.snapshot(), wPaint);
				SkColor wBrightenColor = BrightenColor(wColor,tFloat(0.2));
				wPaint.setColor(wBrightenColor);

				SkPathBuilder wPathOuter2;
				wPathOuter2.addRRect(wOuter2);
				sCanvas->drawPath(wPathOuter2.snapshot(), wPaint);
			}
			default: break;
			}

			sCanvas->restore();
		}
	}

	void tDelegateCss::Shadow(SkCanvas* sCanvas, SkRRect& sShape) {
		CheckGeneration();
		if (m_Format == nullptr || m_FormatRoot == nullptr || m_Format->Shadow() == 0) return;
		tShadowCss* wShadow = m_FormatRoot->Shadow(m_Format->Shadow());
		if (wShadow == nullptr || wShadow->Empty()) return;

		SkScalar wDx = LengthPx(wShadow->OffsetX(), m_Rect.width());
		SkScalar wDy = LengthPx(wShadow->OffsetY(), m_Rect.height());
		SkScalar wBlur = LengthPx(wShadow->Blur(), m_Rect.width());
		SkScalar wSpread = LengthPx(wShadow->Spread(), m_Rect.width());
		if (wBlur < 0) wBlur = 0;

		SkColor wColor = t_Color::Black;
		tFloat wOpacity = 1;
		if (!wShadow->Color().NotUse()) {
			wColor = wShadow->Color().Color();
			wOpacity = wShadow->Color().Opacity();
		}
		else if (!m_Format->Color().NotUse()) {
			// CSS currentColor when the shadow color is omitted.
			wColor = m_Format->Color().Color();
			wOpacity = m_Format->Color().Opacity();
		}

		SkPaint wPaint;
		wPaint.setAntiAlias(true);
		wPaint.setDither(true);
		wPaint.setStyle(SkPaint::kFill_Style);
		wPaint.setColor(wColor);
		wPaint.setAlpha(U8CPU(255 * wOpacity));
		SkScalar wSigma = SigmaFromCssBlur(wBlur);
		if (wSigma > 0) {
			wPaint.setMaskFilter(SkMaskFilter::MakeBlur(kNormal_SkBlurStyle, wSigma));
		}

		if (!wShadow->Inset()) {
			SkRRect wDrop = sShape;
			if (wSpread != 0) wDrop.outset(wSpread, wSpread);
			wDrop.offset(wDx, wDy);
			sCanvas->drawRRect(wDrop, wPaint);
			return;
		}

		// Inset: fill the box except a hole shifted by the offset and shrunk by the spread.
		SkRRect wHole = sShape;
		if (wSpread != 0) wHole.inset(wSpread, wSpread);
		wHole.offset(wDx, wDy);
		SkScalar wPad = wBlur * 3 + (wDx < 0 ? -wDx : wDx) + (wDy < 0 ? -wDy : wDy) + (wSpread < 0 ? -wSpread : wSpread) + 4;
		SkRect wBounds = sShape.getBounds();
		wBounds.outset(wPad, wPad);

		SkPath wPath = SkPathBuilder().addRect(wBounds).addRRect(wHole).detach();
		wPath.setFillType(SkPathFillType::kEvenOdd);
		sCanvas->drawPath(wPath, wPaint);
	};

	void tDelegateCss::DrawBorder(SkCanvas* sCanvas) {
		CheckGeneration();
		m_OuterPath = SkPath();
		m_InnerPath = SkPath();

		SkPaint wPaint;
		wPaint.setAntiAlias(true);
		wPaint.setDither(true);

		// m_Radius stores one radius per corner, not a rectangle:
		// left = top-left, top = top-right, right = bottom-left, bottom = bottom-right.
		SkPoint wRadi[4];
		wRadi[SkRRect::kUpperLeft_Corner] = SkPoint{ m_Radius.fLeft, m_Radius.fLeft };
		wRadi[SkRRect::kUpperRight_Corner] = SkPoint{ m_Radius.fTop, m_Radius.fTop };
		wRadi[SkRRect::kLowerLeft_Corner] = SkPoint{ m_Radius.fRight, m_Radius.fRight };
		wRadi[SkRRect::kLowerRight_Corner] = SkPoint{ m_Radius.fBottom, m_Radius.fBottom };

		SkRect wRectInner = m_Margin;
		wRectInner.fLeft += m_Border.fLeft;
		wRectInner.fTop += m_Border.fTop;
		wRectInner.fRight -= m_Border.fRight;
		wRectInner.fBottom -= m_Border.fBottom;

		m_Inner = m_Outer;

		m_Outer.setRectRadii(m_Margin, wRadi);
		m_Inner.setRectRadii(wRectInner, wRadi);

		m_OuterPath = SkPathBuilder().addRRect(m_Outer).detach();
		m_InnerPath = SkPathBuilder().addRRect(m_Inner).detach();
		// Add Big Outer for Clip
		SkRRect wOuterClip;
		SkRect wRectClip = m_Margin;
		wRectClip.inset(-3, -3);
		wOuterClip.setRectRadii(wRectClip, wRadi);

		sCanvas->save();

		tBool wInsetShadow = false;
		if (m_Format != nullptr && m_FormatRoot != nullptr && m_Format->Shadow() != 0) {
			tShadowCss* wShadow = m_FormatRoot->Shadow(m_Format->Shadow());
			if (wShadow != nullptr && !wShadow->Empty()) {
				wInsetShadow = wShadow->Inset();
				if (!wInsetShadow) {
					sCanvas->save();
					Shadow(sCanvas, m_Outer);
					sCanvas->restore();
				}
			}
		}
			
		if ((m_Border != SkRect{ 0,0,0,0}) || (m_Radius != SkRect{0,0,0,0})) {
			sCanvas->save();
			sCanvas->clipRRect(wOuterClip);
			BorderIterate(sCanvas, m_Outer, wRectInner, wRadi);
			sCanvas->restore();
		}
		else {
			SkPoint wRadi[4] = { {0,0}, {0,0}, {0,0}, {0,0} };
			m_Outer.setRectRadii(m_Margin, wRadi);
			m_Inner.setRectRadii(wRectInner, wRadi);
		}


		sCanvas->clipRRect(m_Inner);

		wPaint.setStyle(SkPaint::kFill_Style);
		SkColor wColor = t_Color::Transparent;
		SkScalar wOpacity = 1;
		if (m_Format != nullptr) {
			if (!m_Format->BackgroundColor().NotUse()) wColor = m_Format->BackgroundColor().Color();
			wOpacity = m_Format->BackgroundColor().Opacity();
		} 
		if (wColor != t_Color::Transparent) {
			wPaint.setColor(wColor);
			wPaint.setAlpha(U8CPU(wOpacity * 255));
			sCanvas->drawRRect(m_Inner, wPaint);
		}
		// Inset shadow sits above the background and stays inside the padding box.
		if (wInsetShadow) {
			Shadow(sCanvas, m_Inner);
		}
		sCanvas->restore();

#ifdef DebugDelegateCss
		// Debug --> Draw Border 
		wPaint.setColor(SK_ColorBLACK);
		wPaint.setStyle(SkPaint::kStroke_Style);
		wPaint.setStrokeWidth(2);
		SkRect wRect = m_Rect;
		wRect.inset(1, 1);
		sCanvas->drawRect(wRect, wPaint);


		wPaint.setStrokeWidth(1);

#ifdef DebugMargin
		wPaint.setColor(SK_ColorRED);
		sCanvas->drawRect(m_Margin, wPaint);
#endif
#ifdef DebugPadding
		wPaint.setColor(SK_ColorBLUE);
		sCanvas->drawRect(m_Padding, wPaint);
#endif;
#endif		
		sCanvas->clipRect(m_Padding);
	};
	 
	SkRect tDelegateCss::MarginRect() { return(m_Margin); }
	SkRect tDelegateCss::BorderRect() { return(m_Border); }
	SkRect tDelegateCss::MarginBorderPaddingRect() { return(m_MarginBorderPadding); }
	
	
	SkScalar tDelegateCss::MarginBorderPaddingWidth() { return(m_MarginBorderPadding.fLeft + m_MarginBorderPadding.fRight); }
	SkScalar tDelegateCss::MarginBorderPaddingHeight() { return(m_MarginBorderPadding.fLeft + m_MarginBorderPadding.fRight); }

	SkRect tDelegateCss::PaddingRect() { return(m_Padding); }


	tBool tDelegateCss::PointInPadding(SkPoint sPoint) {
		return(m_InnerPath.contains(sPoint.fX, sPoint.fY));
	}
	tBool tDelegateCss::PointInMargin(SkPoint sPoint) {
		if (!m_OuterPath.isEmpty()) {
			return(m_OuterPath.contains(sPoint.fX, sPoint.fY));
		} else {
			return(m_Rect.contains(sPoint.fX, sPoint.fY));
		}
	}

	SkRRect* tDelegateCss::Outer() { return(&m_Outer); }
	SkRRect* tDelegateCss::Inner() { return(&m_Inner); };


}
