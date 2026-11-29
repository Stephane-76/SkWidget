//=============================================================================
// SkRadio.hpp
// One choice inside a group. Radios that share a name under the same parent
// are exclusive: checking one clears the others. A checked radio stays checked.
//=============================================================================
#ifndef SkRadio_hpp
#define SkRadio_hpp

#include "SkLabel.hpp"
#include "SkSignal.hpp"

using namespace SkRoot;

namespace SkUI {

	class tRadio : public tLabel {
	protected:
		virtual tString InternalClass() override;
	private:
		tString m_Name;
		tBool   m_Check;
		// The tree is complete the first time the format is applied. Until then
		// a checked radio cannot see its siblings, so the group is settled there.
		tBool   m_Grouped;

		void ClearOthers();
		tRadio* Neighbor(tInt sDirection);
	public:
		// Emitted when the checked state changes, from the mouse, the keyboard, or Check().
		tSignal<tRadio*, tBool> Changed;

		tRadio();
		tRadio(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidth, tUnitCss sUnitHeight, bool sFocusable);
		virtual ~tRadio();

		// Group key. Empty means this radio is alone.
		void Name(tString sName);
		tString Name();

		void Properties(vector<tPropertyDesc>& sList) override;
		tBool PropertyText(const tChar* sName, tString& sValue) override;
		tBool SetPropertyText(const tChar* sName, const tString& sValue) override;

		tBool Check();
		void Check(tBool sCheck);

		void ReadXML(tXmlNode* sNode) override;
		void ApplyFormat() override;

		virtual SkRect TextRect() override;

		virtual tBool onChar(SkUnichar sChar, skui::ModifierKey sModifierKey) override;
		virtual tBool onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey) override;

		virtual tBool onMouseDown(SkScalar sX, SkScalar sY, skui::ModifierKey sModifierKey) override;
		virtual tBool onMouseUp(SkScalar sX, SkScalar sY, skui::ModifierKey sModifierKey) override;

		virtual void onPaint(SkCanvas* sCanvas) override;
	};

}

#endif
