//=============================================================================
// SkVisitor_hpp  
/**
 * @page SkWidgetVisitor_hpp
 * @par
 * @par Element used to respond to events, outside the library.
 */
 //! Class ancestor of all classes
//=============================================================================
#include "../include/SkVisitor.hpp"


namespace SkUI {
	tVisitor::tVisitor() : tClass(),m_Owner(nullptr) {}
	tVisitor::tVisitor(const tVisitor& sVisitor) : tClass(sVisitor), m_Owner(sVisitor.m_Owner) {}

	tVisitor::~tVisitor() {};

	void tVisitor::Owner(tWidget* sOwner) { m_Owner = sOwner; }
	tWidget* tVisitor::Owner() { return(m_Owner); }

	void tVisitor::onMouseDown(tWidget* sSender, SkScalar sX, SkScalar  sY, skui::ModifierKey sKey) {}
	void tVisitor::onPaint(tWidget* sSender, SkCanvas* sCanvas) {}
}