//=============================================================================
// SKClock Element Clock
/**
 * @page SkClock
 * @par
 * @par SkClock defines Example timer
 */
 //! Class ancestor of all classes
//=============================================================================
#ifndef SkClock_hpp
#define SkClock_hpp

#include "SkWidget.hpp"

#include <SkTypes.hpp>
#include <SkClass.hpp>

using namespace SkRoot;

namespace SkUI {

	class tClock : public tWidget {
	protected:
		virtual tString InternalClass() override;
	public:
		tClock();
		tClock(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable);

		virtual ~tClock();

		// Starts the one-second timer once the widget belongs to a window.
		void ApplyFormat() override;

		void onPaint(SkCanvas* sCanvas) override;

		void onTimer() override;
	};



} // end of namespace SkUI

#endif
