//=============================================================================
// SKWidget Root
/**
 * @page SkRoot
 * @par
 * @par SkRoot for modify Text
 */
 //! Class ancestor of all classes
//=============================================================================
#ifndef SkRoot_hpp
#define SkRoot_hpp

#include "SkWidget.hpp"
#include "SkDelegateText.hpp"

using namespace SkRoot;

namespace SkUI {

	class tRoot : public tWidget {
	protected:
		virtual tString InternalClass() override;
	private:
		tString m_Text;
		tDelegateText m_DelegateText;
		tBool		   m_SwapColor;
	public:
		tRoot();
		tRoot(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable);
		virtual ~tRoot();

		void Text(tString sText);
		tString Text();

		virtual void ApplyFormat() override;


		virtual void onPaint(SkCanvas* sCanvas) override;
	};



} // end of namespace SkUI

#endif


