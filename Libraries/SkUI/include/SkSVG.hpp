//=============================================================================
// SKWidget Element SVG
/**
 * @page SkSVG
 * @par
 * @par SkWidget defines the basic element of the user interface
 */
 //! Class ancestor of all classes
//=============================================================================
#ifndef SkSVG_hpp
#define SkSVG_hpp

#include "SkWidget.hpp"
#include "SkWindow.hpp"

#include <SkTypes.hpp>
#include <SkClass.hpp>

using namespace SkRoot;

namespace SkUI {

	class tSVG : public tWidget {
	protected:
		virtual tString InternalClass() override;
		// svg="key" names the resource drawn in the padding box.
		void ReadSvg(tXmlNode* sNode) override;
	private:
		tString			m_Name;
		sk_sp<SkSVGDOM> m_Dom;
	public:
		tSVG();
		tSVG(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable);

		virtual ~tSVG();

		void Name(tString sName);
		tString Name();

		void onInit();

		virtual void onPaint(SkCanvas* sCanvas) override;

		virtual void onTimer() override;
	};



} // end of namespace SkUI

#endif
