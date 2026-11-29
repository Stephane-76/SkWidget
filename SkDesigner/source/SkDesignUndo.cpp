//=============================================================================
// SkDesignUndo.cpp
//=============================================================================
#include "../include/SkDesignUndo.hpp"
#include "../include/SkDesignMain.hpp"
#include "../include/SkDesignPages.hpp"
#include "../include/SkDesignStyle.hpp"
#include "../include/SkDesignXml.hpp"

#include <SkWidget.hpp>
#include <SkWindow.hpp>

namespace SkUI {

	namespace {

		void Relayout(tWidget* sParent, tWidget* sWidget) {
			if (sParent != nullptr) {
				sParent->ApplyFormatUp();
			}
			if (sWidget != nullptr) {
				sWidget->ApplyFormat();
			}
			tWindow* wWindow = tWindow::Instance();
			if (wWindow != nullptr) {
				wWindow->Invalidate();
			}
		}

	}

	namespace {

		SkRoot::tUndoRedoContainer*& HistorySlot() {
			static SkRoot::tUndoRedoContainer* sHistory = nullptr;
			return sHistory;
		}

	}

	SkRoot::tUndoRedoContainer* DesignHistory() {
		SkRoot::tUndoRedoContainer*& wHistory = HistorySlot();
		if (wHistory == nullptr) {
			wHistory = new SkRoot::tUndoRedoContainer();
		}
		return wHistory;
	}

	void ReleaseDesignHistory() {
		SkRoot::tUndoRedoContainer*& wHistory = HistorySlot();
		if (wHistory == nullptr) {
			return;
		}
		// Widgets still on the page belong to the window. A create that was undone
		// has no parent, and that record deletes the widget.
		delete wHistory;
		wHistory = nullptr;
	}

	SkRoot::tUndoRedoContainer* ExchangeDesignHistory(SkRoot::tUndoRedoContainer* sNew) {
		SkRoot::tUndoRedoContainer*& wHistory = HistorySlot();
		SkRoot::tUndoRedoContainer* wOld = wHistory;
		wHistory = sNew;
		return wOld;
	}

	void DesignCommit(SkRoot::tUndo* sUndo) {
		if (sUndo == nullptr) {
			return;
		}
		DesignHistory()->CommitDo(sUndo);
		tWindow* wWindow = tWindow::Instance();
		if (wWindow != nullptr) {
			RefreshDesignXml(wWindow);
		}
	}

	namespace {

	// One property text written from an editor. The record holds a plain pointer.
	// It stays valid because the widget is never freed while a record that is
	// older than its removal can still run: a removed widget is owned by the
	// newer Drop or Delete record, and undoing that record comes first.
	class tUndoDesignProperty : public SkRoot::tUndo {
		tWidget* m_Widget;
		tString m_Name;
		tString m_Old;
		tString m_New;
		tBool Apply(const tString& sValue);
	public:
		tUndoDesignProperty(tWidget* sWidget, const tChar* sName, const tString& sOld, const tString& sNew);
		tBool Do() override;
		tBool Undo() override;
	};

	tUndoDesignProperty::tUndoDesignProperty(tWidget* sWidget, const tChar* sName, const tString& sOld, const tString& sNew)
		: tUndo(), m_Widget(sWidget), m_Name((sName != nullptr) ? sName : ""), m_Old(sOld), m_New(sNew) {
		OperationName(m_Name);
	}

	tBool tUndoDesignProperty::Apply(const tString& sValue) {
		if ((m_Widget == nullptr) || (m_Widget->Parent() == nullptr) || (m_Name == "")) {
			return false;
		}
		if (!m_Widget->SetPropertyText(m_Name.c_str(), sValue)) {
			return false;
		}
		if (m_Widget->Parent() != nullptr) {
			m_Widget->Parent()->ApplyFormatUp();
		}
		tWindow* wWindow = tWindow::Instance();
		if (wWindow != nullptr) {
			wWindow->Invalidate();
			DesignSelect(wWindow, m_Widget);
		}
		return true;
	}

	tBool tUndoDesignProperty::Do() {
		return Apply(m_New);
	}

	tBool tUndoDesignProperty::Undo() {
		return Apply(m_Old);
	}

	} // namespace

	void DesignCommitProperty(tWidget* sWidget, const tChar* sName, const tString& sOld, const tString& sNew) {
		if ((sWidget == nullptr) || (sName == nullptr) || (sOld == sNew)) {
			return;
		}
		DesignCommit(new tUndoDesignProperty(sWidget, sName, sOld, sNew));
	}

	// One Apply of the design CSS. The text was already compiled. Undo and redo
	// put their text in the panel and compile it again.
	class tUndoDesignStyle : public SkRoot::tUndo {
		tString m_Old;
		tString m_New;
		tBool Apply(const tString& sText);
	public:
		tUndoDesignStyle(const tString& sOld, const tString& sNew);
		tBool Do() override;
		tBool Undo() override;
	};

	tUndoDesignStyle::tUndoDesignStyle(const tString& sOld, const tString& sNew)
		: tUndo(), m_Old(sOld), m_New(sNew) {
		OperationName("Styles");
	}

	tBool tUndoDesignStyle::Apply(const tString& sText) {
		tWindow* wWindow = tWindow::Instance();
		if (wWindow == nullptr) {
			return false;
		}
		tString wError;
		return SetDesignCss(wWindow, sText, wError);
	}

	tBool tUndoDesignStyle::Do() {
		return Apply(m_New);
	}

	tBool tUndoDesignStyle::Undo() {
		return Apply(m_Old);
	}

	void DesignCommitStyle(const tString& sOld, const tString& sNew) {
		if (sOld == sNew) {
			return;
		}
		DesignCommit(new tUndoDesignStyle(sOld, sNew));
	}

	// One Apply of the CSS of the shown page. The record lives in that page's history,
	// so it runs only while the page is shown.
	class tUndoDesignPageStyle : public SkRoot::tUndo {
		tString m_Old;
		tString m_New;
		tBool Apply(const tString& sText);
	public:
		tUndoDesignPageStyle(const tString& sOld, const tString& sNew);
		tBool Do() override;
		tBool Undo() override;
	};

	tUndoDesignPageStyle::tUndoDesignPageStyle(const tString& sOld, const tString& sNew)
		: tUndo(), m_Old(sOld), m_New(sNew) {
		OperationName("Page styles");
	}

	tBool tUndoDesignPageStyle::Apply(const tString& sText) {
		tWindow* wWindow = tWindow::Instance();
		if ((wWindow == nullptr) || (DesignPageCount() == 0)) {
			return false;
		}
		tInt wIndex = DesignPageIndex();
		tString wPreviousCss = DesignPageCss(wIndex);
		tString wPreviousText = DesignPageText(wIndex);
		SetDesignPageCss(wIndex, sText);
		SetDesignPageText(wIndex, sText);
		tString wError;
		if (!ApplyStyles(wWindow, wError)) {
			// The history does not move: the page keeps what it had, compiled again.
			SetDesignPageCss(wIndex, wPreviousCss);
			SetDesignPageText(wIndex, wPreviousText);
			tString wAgain;
			ApplyStyles(wWindow, wAgain);
			ShowStatus(wWindow, "CSS error: " + wError.substr(0, wError.find("->")) + " (page unchanged)");
			return false;
		}
		// The editor shows this page. Do not copy the text it still holds over sText.
		ShowPageStyle(wWindow, false);
		return true;
	}

	tBool tUndoDesignPageStyle::Do() {
		return Apply(m_New);
	}

	tBool tUndoDesignPageStyle::Undo() {
		return Apply(m_Old);
	}

	void DesignCommitPageStyle(const tString& sOld, const tString& sNew) {
		if (sOld == sNew) {
			return;
		}
		DesignCommit(new tUndoDesignPageStyle(sOld, sNew));
	}

	tBool DesignUndo() {
		tBool wOk = DesignHistory()->Undo();
		tWindow* wWindow = tWindow::Instance();
		if (wOk && (wWindow != nullptr)) {
			RefreshDesignXml(wWindow);
		}
		return wOk;
	}

	tBool DesignRedo() {
		tBool wOk = DesignHistory()->Redo();
		tWindow* wWindow = tWindow::Instance();
		if (wOk && (wWindow != nullptr)) {
			RefreshDesignXml(wWindow);
		}
		return wOk;
	}

	tUndoDesignDrop::tUndoDesignDrop(tWidget* sWidget, tWidget* sParent, tInt sIndex, tWidget* sOldParent, tInt sOldIndex, tBool sCreated)
		: tUndo(), m_Widget(sWidget), m_Parent(sParent), m_Index(sIndex), m_OldParent(sOldParent), m_OldIndex(sOldIndex), m_Created(sCreated), m_Owns(false) {
		OperationName(sCreated ? tString("Drop") : tString("Move"));
	}

	tUndoDesignDrop::~tUndoDesignDrop() {
		// Only the undo of a create holds the widget. A delete that came after the drop
		// owns it, and this record is destroyed first.
		if (m_Owns && (m_Widget != nullptr)) {
			delete m_Widget;
			m_Widget = nullptr;
		}
	}

	tBool tUndoDesignDrop::Place(tWidget* sParent, tInt sIndex) {
		if ((m_Widget == nullptr) || (sParent == nullptr)) {
			return false;
		}
		tWidget* wOld = m_Widget->Parent();
		if (!sParent->PlaceChild(m_Widget, sIndex)) {
			return false;
		}
		m_Owns = false;
		if ((wOld != nullptr) && (wOld != sParent)) {
			wOld->ApplyFormatUp();
		}
		Relayout(sParent, m_Widget);
		tWindow* wWindow = tWindow::Instance();
		if (wWindow != nullptr) {
			DesignSelect(wWindow, m_Widget);
		}
		return true;
	}

	tBool tUndoDesignDrop::Do() {
		return Place(m_Parent, m_Index);
	}

	tBool tUndoDesignDrop::Undo() {
		if (m_Widget == nullptr) {
			return false;
		}
		if (m_Created) {
			tWidget* wParent = m_Widget->Parent();
			if (wParent != nullptr) {
				wParent->DeleteChildren(m_Widget);
				wParent->ApplyFormatUp();
			}
			// Off the page: this record deletes the widget if the redo is discarded.
			m_Owns = (m_Widget->Parent() == nullptr);
			tWindow* wWindow = tWindow::Instance();
			if (wWindow != nullptr) {
				wWindow->Invalidate();
				DesignSelect(wWindow, nullptr);
			}
			return true;
		}
		return Place(m_OldParent, m_OldIndex);
	}

	tUndoDesignDelete::tUndoDesignDelete(tWidget* sWidget, tWidget* sParent, tInt sIndex)
		: tUndo(), m_Widget(sWidget), m_Parent(sParent), m_Index(sIndex), m_Owns(false) {
		OperationName(tString("Delete"));
	}

	tUndoDesignDelete::~tUndoDesignDelete() {
		// Do() is what took the widget off the page. Parent() == nullptr is also true
		// when a newer delete already detached it, and that newer record owns it.
		if (m_Owns && (m_Widget != nullptr)) {
			delete m_Widget;
			m_Widget = nullptr;
		}
	}

	tBool tUndoDesignDelete::Do() {
		if ((m_Widget == nullptr) || (m_Widget->Parent() == nullptr)) {
			return false;
		}
		tWindow* wWindow = tWindow::Instance();
		if (wWindow != nullptr) {
			// Focus, hover, capture and timers must forget the widget before it leaves.
			wWindow->DetachWidget(m_Widget);
		}
		tWidget* wParent = m_Widget->Parent();
		if (!wParent->DeleteChildren(m_Widget)) {
			return false;
		}
		m_Owns = true;
		wParent->ApplyFormatUp();
		if (wWindow != nullptr) {
			wWindow->Invalidate();
			DesignSelect(wWindow, nullptr);
		}
		return true;
	}

	tBool tUndoDesignDelete::Undo() {
		if ((m_Widget == nullptr) || (m_Parent == nullptr) || (m_Widget->Parent() != nullptr)) {
			return false;
		}
		if (!m_Parent->PlaceChild(m_Widget, m_Index)) {
			return false;
		}
		m_Owns = false;
		Relayout(m_Parent, m_Widget);
		tWindow* wWindow = tWindow::Instance();
		if (wWindow != nullptr) {
			DesignSelect(wWindow, m_Widget);
		}
		return true;
	}

}
