//=============================================================================
// SkSplitter.hpp
/**
 * @page SkSplitter
 * @par
 * @par Draggable bar between two docked panes. It resizes the pane it is
 * attached to; the dock layout of the parent gives the rest to the client.
 *
 * Declared in the dock flow right after the pane it resizes:
 * <widget id="Side" display="left" w="220px" min-width="120px" max-width="480px"/>
 * <splitter class="splitter" display="left" w="6px"/>
 * <widget id="Main" display="client"/>
 *
 * The orientation comes from the target's display: left / right move in X,
 * top / bottom move in Y. The target is the previous in-flow sibling, or the
 * widget named by target="id". The target's min / max (attributes or CSS) bound the drag.
 */
//=============================================================================
#ifndef SkSplitter_hpp
#define SkSplitter_hpp

#include "SkWidget.hpp"
#include "SkSignal.hpp"

using namespace SkRoot;

namespace SkUI {

	class tSplitter : public tWidget {
	protected:
		virtual tString InternalClass() override;
	private:
		tString  m_TargetId;
		tWidget* m_Target;      // Pane being dragged, null between drags
		SkPoint  m_PressGlobal; // Mouse at press, root coordinates
		SkScalar m_PressSize;   // Target size along the drag axis at press

		// Previous in-flow sibling, or the widget named by target.
		tWidget* FindTarget();
		// True when the target is docked left or right (drag along X).
		static tBool IsHorizontalDrag(tWidget* sTarget);
		// New target size for the mouse at sGlobal, clamped to the target's limits and the parent.
		SkScalar SizeFor(SkPoint sGlobal);
	public:
		// Emitted while dragging, with the new target size in unzoomed pixels.
		tSignal<tSplitter*, SkScalar> Moved;

		tSplitter();
		tSplitter(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidth, tUnitCss sUnitHeight, bool sFocusable);
		virtual ~tSplitter();

		virtual void ReadXML(tXmlNode* sNode) override;
		void Properties(vector<tPropertyDesc>& sList) override;
		tBool PropertyText(const tChar* sName, tString& sValue) override;
		tBool SetPropertyText(const tChar* sName, const tString& sValue) override;

		void    TargetId(tString sId);
		tString TargetId();
		// Pane the splitter resizes. Looked up every time, the tree may change.
		tWidget* Target();

		// Double arrow along the drag axis, unless a cursor was set explicitly.
		virtual tMouseCursor CursorAt(SkScalar sX, SkScalar sY) override;
		virtual tBool onMouseDown(SkScalar sX, SkScalar sY, skui::ModifierKey sModifierKey) override;
		virtual tBool onMouseMove(SkScalar sX, SkScalar sY, skui::ModifierKey sModifierKey) override;
		virtual tBool onMouseUp(SkScalar sX, SkScalar sY, skui::ModifierKey sModifierKey) override;
	};

} // end of namespace SkUI

#endif
