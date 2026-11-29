
//=============================================================================
// SKWidget Switch
/**
 * @page SkSwitch
 * @par
 * @par SkSwitch for modify Choose On Off
 */
 //! Class ancestor of all classes
//=============================================================================
#ifndef SkSwitch_hpp
#define SkSwitch_hpp

#include "SkLabel.hpp"
#include "SkWindow.hpp"
#include "SkDelegateText.hpp"
#include "SkSignal.hpp"

using namespace SkRoot;

namespace SkUI {

	class tSwitch : public tLabel {
	protected:
		virtual tString InternalClass() override;
		// svg-on and svg-off replace the default toggle glyphs.
		void ReadSvg(tXmlNode* sNode) override;
	private:
		tString			m_SvgKeyOn;
		tString			m_SvgKeyOff;
		tBool			m_Check;

		void Toggle();
	public:
		// Emitted when the checked state changes, from the mouse, the keyboard, or Check().
		tSignal<tSwitch*, tBool> Changed;

		tSwitch();
		tSwitch(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable);
		virtual ~tSwitch();

		void SvgKeyOn(tString sSvgKey);
		tString SvgKeyOn();

		void SvgKeyOff(tString sSvgKey);
		tString SvgKeyOff();

		tBool Check();
		void Check(tBool sCheck);

		void Properties(vector<tPropertyDesc>& sList) override;
		tBool PropertyText(const tChar* sName, tString& sValue) override;
		tBool SetPropertyText(const tChar* sName, const tString& sValue) override;

		void ReadXML(tXmlNode* sNode) override;

		virtual SkRect TextRect() override;

		void onInit();


		virtual tBool onChar(SkUnichar  sChar, skui::ModifierKey sModifierKey) override;

		virtual tBool onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) override;
		virtual tBool onMouseUp(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) override;

		virtual void onPaint(SkCanvas* sCanvas) override;
	};



} // end of namespace SkUI

#endif


