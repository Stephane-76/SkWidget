//=============================================================================
// SkTab.hpp
// One page of a tab control. The title is the text attribute. The page fills
// the area under the strip. Only the selected page is visible.
//=============================================================================
#ifndef SkTab_hpp
#define SkTab_hpp

#include "SkWidget.hpp"
#include "SkSignal.hpp"

#include <vector>

using namespace SkRoot;

namespace SkUI {

	class tTabButton;

	class tTab : public tWidget {
	protected:
		virtual tString InternalClass() override;
	private:
		tString m_Text;
		// XML selected flag. The control updates it when the page is shown.
		tBool   m_Selected;
	public:
		tTab();
		tTab(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidth, tUnitCss sUnitHeight, bool sFocusable);
		virtual ~tTab();

		void Text(tString sText);
		tString Text();

		void Selected(tBool sSelected);
		tBool Selected();

		void ReadXML(tXmlNode* sNode) override;
		void Properties(vector<tPropertyDesc>& sList) override;
		tBool PropertyText(const tChar* sName, tString& sValue) override;
		tBool SetPropertyText(const tChar* sName, const tString& sValue) override;
	};

	class tTabControl : public tWidget {
		friend class tTabButton;
	protected:
		virtual tString InternalClass() override;
	private:
		// Strip of header buttons. Created with the control, laid out on top.
		tWidget* m_Bar;
		tInt     m_Index;
		std::vector<tTabButton*> m_Buttons;

		void MakeBar();
		void Collect(std::vector<tTab*>& sTabs);
		void BuildBar();
		tTabButton* Button(tInt sIndex);
	public:
		// Emitted when the selected page changes. The index is into Tab().
		tSignal<tTabControl*, tInt> Changed;

		tTabControl();
		tTabControl(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidth, tUnitCss sUnitHeight, bool sFocusable);
		virtual ~tTabControl();

		// Pages in document order. The strip is not a page.
		tInt Count();
		tTab* Tab(tInt sIndex);
		tInt Index();

		// Shows that page and presses its header. The same index does nothing.
		void Select(tInt sIndex);

		void ReadXML(tXmlNode* sNode) override;
	};

}

#endif
