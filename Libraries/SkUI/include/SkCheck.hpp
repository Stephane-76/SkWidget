
//=============================================================================
// SKWidget Check
/**
 * @page SkCheck
 * @par
 * @par SkCheck for modify Choose On Off
 */
 //! Class ancestor of all classes
//=============================================================================
#ifndef SkCheck_hpp
#define SkCheck_hpp

#include "SkLabel.hpp"
#include "SkDelegateText.hpp"
#include "SkSignal.hpp"

using namespace SkRoot;

namespace SkUI {

	class tCheck : public tLabel {
	protected:
		virtual tString InternalClass() override;
		// svg-icon="key" replaces the default "check" glyph.
		void ReadSvg(tXmlNode* sNode) override;
	private:
		tString			m_SvgKey;
		tBool			m_Check;

		void Toggle();
	public:
		// Emitted when the checked state changes, from the mouse, the keyboard, or Check().
		tSignal<tCheck*, tBool> Changed;

		tCheck();
		tCheck(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable);
		virtual ~tCheck();

		void SvgKey(tString sSvgKey);
		tString SvgKey();

		tBool Check();
		void Check(tBool sCheck);

		void ReadXML(tXmlNode* sNode) override;
		void Properties(vector<tPropertyDesc>& sList) override;
		tBool PropertyText(const tChar* sName, tString& sValue) override;
		tBool SetPropertyText(const tChar* sName, const tString& sValue) override;

		virtual SkRect TextRect() override;

		void onInit();

		virtual tBool onChar(SkUnichar  sChar, skui::ModifierKey sModifierKey) override;

		virtual tBool onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) override;
		virtual tBool onMouseUp(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) override;

		virtual void onPaint(SkCanvas* sCanvas) override;
	};



} // end of namespace SkUI

#endif


