//=============================================================================
// SkDrag.hpp
// Payload carried from a drag source to a drop target.
//=============================================================================
#ifndef SkDrag_hpp
#define SkDrag_hpp

#include <SkClass.hpp>
#include "SkiaInclude.hpp"

namespace SkUI {

	class tWidget;

	// Filled by the source when the pointer has moved far enough to drag.
	// Kind names the operation ("widget" creates a tag named by Text).
	// Widget is an existing widget being moved, or null for a new one.
	class tDrag : public tClass {
	private:
		tWidget* m_Source;
		tString  m_Kind;
		tString  m_Text;
		tWidget* m_Widget;
		// The source or a target sets this. False cancels the start or refuses the hover.
		tBool    m_Accepted;
		// Pointer where the drag started, in window coordinates.
		SkScalar m_PressX;
		SkScalar m_PressY;
		// Pointer where the widget was dropped, in that target's local coordinates.
		SkScalar m_DropX;
		SkScalar m_DropY;
		// Pointer while the drag is over a target, in that target's local coordinates.
		SkScalar m_HoverX;
		SkScalar m_HoverY;
	public:
		tDrag() : tClass(), m_Source(nullptr), m_Kind(), m_Text(), m_Widget(nullptr), m_Accepted(false),
			m_PressX(0), m_PressY(0), m_DropX(0), m_DropY(0), m_HoverX(0), m_HoverY(0) {}

		void Source(tWidget* sSource) { m_Source = sSource; }
		tWidget* Source() { return m_Source; }

		void Kind(tString sKind) { m_Kind = sKind; }
		tString Kind() { return m_Kind; }

		void Text(tString sText) { m_Text = sText; }
		tString Text() { return m_Text; }

		void Widget(tWidget* sWidget) { m_Widget = sWidget; }
		tWidget* Widget() { return m_Widget; }

		void Accepted(tBool sAccepted) { m_Accepted = sAccepted; }
		tBool Accepted() { return m_Accepted; }

		void Press(SkScalar sX, SkScalar sY) { m_PressX = sX; m_PressY = sY; }
		SkScalar PressX() { return m_PressX; }
		SkScalar PressY() { return m_PressY; }

		void Drop(SkScalar sX, SkScalar sY) { m_DropX = sX; m_DropY = sY; }
		SkScalar DropX() { return m_DropX; }
		SkScalar DropY() { return m_DropY; }

		void Hover(SkScalar sX, SkScalar sY) { m_HoverX = sX; m_HoverY = sY; }
		SkScalar HoverX() { return m_HoverX; }
		SkScalar HoverY() { return m_HoverY; }
	};

}

#endif
