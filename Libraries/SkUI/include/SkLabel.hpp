
//=============================================================================
// SKWidget Label
/**
 * @page SkLabel
 * @par
 * @par SkLabel for modify Text
 */
 //! Class ancestor of all classes
//=============================================================================
#ifndef SkLabel_hpp
#define SkLabel_hpp

#include "SkWidget.hpp"
#include "SkDelegateText.hpp"
#include "SkFormatCss.hpp"

using namespace SkRoot;

namespace SkUI {

	class tLabel : public tWidget {
	protected:
		virtual tString InternalClass() override;
		// Subclasses swap the face before onPaint. ApplyFormat refills it from CSS.
		tDelegateText m_DelegateText;
	private:
		tString m_Text;
	public:
		tLabel();
		tLabel(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable);
		virtual ~tLabel();

		void Text(tString sText);
		tString Text();

		void ReadXML(tXmlNode* sNode) override;
		void Properties(vector<tPropertyDesc>& sList) override;
		tBool PropertyText(const tChar* sName, tString& sValue) override;
		tBool SetPropertyText(const tChar* sName, const tString& sValue) override;

		void IntrinsicText(SkScalar& sWidth, SkScalar& sHeight) override;

		virtual SkRect TextRect();

		virtual void ApplyFormat() override;
		// Pseudo switches (:disabled, :hover, :focus) go through this overload.
		// The text color has to follow the format the widget just selected.
		virtual void ApplyFormat(tString sKey, tBool sInvalidate = true) override;


		void onPaint(SkCanvas* sCanvas) override;
	};



} // end of namespace SkUI

#endif


