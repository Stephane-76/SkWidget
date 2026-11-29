
//=============================================================================
// SKWidget Font
/**
 * @page SkFontWidget
 * @par
 * @par SkFontWidget for modify Text
 */
 //! Class ancestor of all classes
//=============================================================================
#ifndef SkFontWidget_hpp
#define SkFontWidget_hpp


#include "SkWidget.hpp"
#include "SkDelegateText.hpp"

using namespace SkRoot;

namespace SkUI {
	class tFontWidget : public tWidget {
	protected:
		virtual tString InternalClass() override;
	private:
		
		tString m_Label;
		tDelegateText m_DelegateText;


	public:
		tFontWidget();
		tFontWidget(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable);
		virtual ~tFontWidget();

		virtual void ApplyFormat() override;

		virtual void onPaint(SkCanvas* sCanvas) override;
	};



} // end of namespace SkUI
#endif
