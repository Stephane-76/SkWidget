//=============================================================================
// SkDesignUndo.hpp
// Undo stack for the design page. Drag and drop records a place. Enter in a
// property field records the text that was written.
//=============================================================================
#ifndef SkDesignUndo_hpp
#define SkDesignUndo_hpp

#include <SkUndoRedo.hpp>

using SkRoot::tInt;
using SkRoot::tBool;

namespace SkUI {

	class tWidget;
	class tWindow;

	// One drop on the design page: a new widget, or a widget moved to another slot.
	class tUndoDesignDrop : public SkRoot::tUndo {
		tWidget* m_Widget;
		tWidget* m_Parent;
		tInt     m_Index;
		tWidget* m_OldParent;
		tInt     m_OldIndex;
		// True when the drop created the widget. Undo takes it off the page.
		tBool    m_Created;
		// True only after this record's undo took a created widget off the page.
		// A later delete owns that widget instead: Parent() == nullptr is not enough,
		// because the history destroys the older drop first.
		tBool    m_Owns;
		tBool Place(tWidget* sParent, tInt sIndex);
	public:
		tUndoDesignDrop(tWidget* sWidget, tWidget* sParent, tInt sIndex, tWidget* sOldParent, tInt sOldIndex, tBool sCreated);
		~tUndoDesignDrop() override;

		tBool Do() override;
		tBool Undo() override;
	};

	// One widget taken off the design page. While it is off the page, this record
	// owns it. Undo puts it back at the same slot.
	class tUndoDesignDelete : public SkRoot::tUndo {
		tWidget* m_Widget;
		tWidget* m_Parent;
		tInt     m_Index;
		// True while this record is the one that took the widget off the page.
		// Undo clears it. An older record must not delete the widget on close.
		tBool    m_Owns;
	public:
		tUndoDesignDelete(tWidget* sWidget, tWidget* sParent, tInt sIndex);
		~tUndoDesignDelete() override;

		tBool Do() override;
		tBool Undo() override;
	};

	// The page history. The window still owns widgets that stay on the page.
	SkRoot::tUndoRedoContainer* DesignHistory();

	// Drops the history while the window still owns the page. Called on close.
	void ReleaseDesignHistory();

	// Makes sNew the history of the shown page and returns the one it replaces. Null is
	// a history that does not exist yet: DesignHistory() creates it when it is needed.
	// Switching pages swaps the histories, so each page has its own undo and redo.
	SkRoot::tUndoRedoContainer* ExchangeDesignHistory(SkRoot::tUndoRedoContainer* sNew);

	// The drop already happened. Push it, and drop the redo stack.
	void DesignCommit(SkRoot::tUndo* sUndo);

	// The property text was already written. Push the old and the new value.
	void DesignCommitProperty(tWidget* sWidget, const SkRoot::tChar* sName, const SkRoot::tString& sOld, const SkRoot::tString& sNew);

	// Apply already compiled sNew. Undo puts sOld back in the Styles panel and applies it again.
	void DesignCommitStyle(const SkRoot::tString& sOld, const SkRoot::tString& sNew);

	// Apply already compiled sNew as the CSS of the shown page. Undo and redo compile again.
	void DesignCommitPageStyle(const SkRoot::tString& sOld, const SkRoot::tString& sNew);

	tBool DesignUndo();
	tBool DesignRedo();

	// Selects the widget on the design page, or clears the selection.
	void DesignSelect(tWindow* sWindow, tWidget* sWidget);

}

#endif
