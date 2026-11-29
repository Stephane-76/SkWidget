//=============================================================================
// SkToggleButton.hpp
// A button that stays pressed. The next click releases it.
//=============================================================================
#ifndef SkToggleButton_hpp
#define SkToggleButton_hpp

#include "SkLabel.hpp"
#include "SkSignal.hpp"

using namespace SkRoot;

namespace SkUI {

	class tToggleButton : public tLabel {
	protected:
		virtual tString InternalClass() override;
		// svg-icon="key" is the glyph drawn in the button.
		void ReadSvg(tXmlNode* sNode) override;
	private:
		tBool m_Check;
		tString m_SvgKey;

		void Toggle();
		// Checked keeps :active. Otherwise focus, hover, or the base rule.
		void SyncFormat();
		// Square inside the padding box. Empty when there is no icon.
		SkRect IconRect();
	public:
		void SvgKey(tString sSvgKey);
		tString SvgKey();
		// Emitted when the checked state changes, from the mouse, the keyboard, or Check().
		tSignal<tToggleButton*, tBool> Changed;

		tToggleButton();
		tToggleButton(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidth, tUnitCss sUnitHeight, bool sFocusable);
		virtual ~tToggleButton();

		tBool Check();
		void Check(tBool sCheck);

		void ReadXML(tXmlNode* sNode) override;
		void Properties(vector<tPropertyDesc>& sList) override;
		tBool PropertyText(const tChar* sName, tString& sValue) override;
		tBool SetPropertyText(const tChar* sName, const tString& sValue) override;

		tString RestingFormat() override;
		void DropHoverFormat() override;

		void onPaint(SkCanvas* sCanvas) override;

		tBool onMouseDown(SkScalar sX, SkScalar sY, skui::ModifierKey sModifierKey) override;
		tBool onMouseUp(SkScalar sX, SkScalar sY, skui::ModifierKey sModifierKey) override;
		tBool onChar(SkUnichar sChar, skui::ModifierKey sModifierKey) override;
		tBool onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey) override;
	};

} // end of namespace SkUI

#endif
