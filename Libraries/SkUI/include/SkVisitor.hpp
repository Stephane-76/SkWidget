//=============================================================================
// SkWidgetVisitor_hpp  
/**
 * @page SkWidgetVisitor_hpp
 * @par
 * @par Element used to respond to events, outside the library.
 */
 //! Class ancestor of all classes
//=============================================================================
#ifndef SkWidgetVisitor_hpp
#define SkWidgetVisitor_hpp

#include "SkiaInclude.hpp"

#include <SkTypes.hpp>
#include <SkClass.hpp>

using namespace SkRoot;

namespace SkUI {

	class tWidget;

	class tVisitor : public tClass {
	protected:
		tWidget* m_Owner;
	public:
		tVisitor();
		tVisitor(const tVisitor& sVisitor);

		virtual ~tVisitor();

		void Owner(tWidget* sOwner);
		tWidget* Owner();

		// Hooks dispatched by the widgets ==========================================
		// Only the hooks below are called by the library. Event notification for
		// application code goes through tSignal members on each widget.

		// Called by tColorPicker when the pointer goes down inside the padding rect.
		virtual void onMouseDown(tWidget* sSender, SkScalar sX, SkScalar  sY, skui::ModifierKey sKey);
		// Called by tWidget after the border is drawn.
		virtual void onPaint(tWidget* sSender, SkCanvas* sCanvas);
	};
}

#endif
