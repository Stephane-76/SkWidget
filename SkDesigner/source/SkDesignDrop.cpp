//=============================================================================
// SkDesignDrop.cpp
// The palette is a drag source. The page accepts the drop and builds the widget
// inside Design. A placed widget can be dragged to another slot.
//=============================================================================
#include "../include/SkDesignDrop.hpp"
#include "../include/SkDesignMain.hpp"
#include "../include/SkDesignPick.hpp"
#include "../include/SkDesignRules.hpp"
#include "../include/SkDesignState.hpp"
#include "../include/SkDesignUndo.hpp"

#include <SkLabel.hpp>
#include <SkListBox.hpp>
#include <SkResourcePool.hpp>
#include <SkWidgetFactory.hpp>
#include <SkWindow.hpp>

#include <sstream>

using namespace SkRoot;
using namespace SkFormat;

namespace SkUI {

    // Selecting a palette row names the widget type. The surface stays empty.
    void ConnectPalette(tWindow* sWindow) {
        tListBox* wPalette = sWindow->FindWidget<tListBox>("PaletteList");
        if (wPalette == nullptr) {
            return;
        }
        wPalette->ItemChanged.Connect([sWindow](tListBox*, tListBoxItem* sItem) {
            ShowStatus(sWindow, "Widget: " + sItem->Label());
        });
    }

namespace {

    // A container keeps accepting drops. A leaf is only placed.
    tBool IsContainerTag(const tString& sTag) {
        return (sTag == "widget") || (sTag == "scrollview") || (sTag == "tabcontrol")
            || (sTag == "tab") || (sTag == "group") || (sTag == "popup") || (sTag == "modal");
    }

    // A placed widget can be dragged. The payload is the widget under the pointer,
    // or the current selection when the press stays inside it.
    void EnablePlacedDrag(tWidget* sWidget) {
        sWidget->DragSource(true);
        sWidget->DragPrepare.Connect([](tWidget* sSource, tDrag* sDrag) {
            if (DesignState().m_Running) {
                sDrag->Accepted(false);
                return;
            }
            tWidget* wMoved = sSource;
            tWindow* wWindow = (sSource == nullptr) ? nullptr : sSource->Window();
            tDesignPick* wPick = (wWindow == nullptr) ? nullptr : wWindow->FindWidget<tDesignPick>("DesignPick");
            if (wPick != nullptr) {
                tWidget* wSelected = wPick->Selected();
                for (tWidget* wWidget = sSource; (wSelected != nullptr) && (wWidget != nullptr); wWidget = wWidget->Parent()) {
                    if (wWidget == wSelected) {
                        wMoved = wSelected;
                        break;
                    }
                }
            }
            sDrag->Kind("move");
            sDrag->Widget(wMoved);
            sDrag->Text((wMoved == nullptr) ? tString() : wMoved->Id());
            sDrag->Accepted(wMoved != nullptr);
        });
    }

} // namespace

    // True when sInner is sOuter or a widget inside it.
    tBool WidgetInside(tWidget* sOuter, tWidget* sInner) {
        for (tWidget* wWidget = sInner; wWidget != nullptr; wWidget = wWidget->Parent()) {
            if (wWidget == sOuter) {
                return true;
            }
        }
        return false;
    }

namespace {

    // Drop point of sHit, expressed in sTarget. They differ when the drop is
    // forwarded from the page frame into the page.
    void DropPoint(tWidget* sHit, tWidget* sTarget, tDrag* sDrag, SkScalar& sX, SkScalar& sY) {
        sX = sDrag->DropX();
        sY = sDrag->DropY();
        if ((sHit == nullptr) || (sTarget == nullptr) || (sHit == sTarget)) {
            return;
        }
        SkPoint wGlobal;
        sHit->PointChildToGlobal(sX, sY, wGlobal);
        SkPoint wLocal;
        sTarget->PointGlobalToChild(wGlobal.fX, wGlobal.fY, wLocal);
        sX = wLocal.fX;
        sY = wLocal.fY;
    }

    // Slot in document order. The pointer before a child's center inserts before it.
    // A row of children (wider than it is tall) uses X. A stack uses Y.
    tInt DropIndex(tWidget* sParent, tWidget* sMoved, SkScalar sX, SkScalar sY) {
        if (sParent == nullptr) {
            return 0;
        }
        tWidget::tVectorWidget wChildren;
        sParent->RenumOrder(wChildren);
        tBool wAny = false;
        SkScalar wMinX = 0;
        SkScalar wMaxX = 0;
        SkScalar wMinY = 0;
        SkScalar wMaxY = 0;
        for (tWidget* wWidget : wChildren) {
            if ((wWidget == nullptr) || (wWidget == sMoved) || !wWidget->Visible() || !wWidget->DragSource()) {
                continue;
            }
            SkScalar wX = wWidget->X() + wWidget->Width() / 2;
            SkScalar wY = wWidget->Y() + wWidget->Height() / 2;
            if (!wAny) {
                wMinX = wMaxX = wX;
                wMinY = wMaxY = wY;
                wAny = true;
            } else {
                if (wX < wMinX) wMinX = wX;
                if (wX > wMaxX) wMaxX = wX;
                if (wY < wMinY) wMinY = wY;
                if (wY > wMaxY) wMaxY = wY;
            }
        }
        tBool wRow = wAny && ((wMaxX - wMinX) > (wMaxY - wMinY));
        tInt wIndex = static_cast<tInt>(wChildren.size());
        for (tInt wChild = 0; wChild < static_cast<tInt>(wChildren.size()); wChild++) {
            tWidget* wWidget = wChildren[static_cast<tSize>(wChild)];
            if ((wWidget == nullptr) || (wWidget == sMoved) || !wWidget->Visible() || !wWidget->DragSource()) {
                continue;
            }
            SkScalar wMid = wRow ? (wWidget->X() + wWidget->Width() / 2) : (wWidget->Y() + wWidget->Height() / 2);
            if ((wRow ? sX : sY) < wMid) {
                wIndex = wChild;
                break;
            }
        }
        if ((sMoved != nullptr) && (sMoved->Parent() == sParent)) {
            for (tInt wChild = 0; wChild < wIndex; wChild++) {
                if (wChildren[static_cast<tSize>(wChild)] == sMoved) {
                    wIndex -= 1;
                    break;
                }
            }
        }
        return wIndex;
    }

} // namespace

    // Index of the child in document order. PlaceChild puts the widget back at that index.
    tInt ChildSlot(tWidget* sParent, tWidget* sChild) {
        if ((sParent == nullptr) || (sChild == nullptr)) {
            return -1;
        }
        tWidget::tVectorWidget wChildren;
        sParent->RenumOrder(wChildren);
        for (tInt wIndex = 0; wIndex < static_cast<tInt>(wChildren.size()); wIndex++) {
            if (wChildren[static_cast<tSize>(wIndex)] == sChild) {
                return wIndex;
            }
        }
        return -1;
    }

namespace {

    void MovePlaced(tWidget* sTarget, tDrag* sDrag) {
        tWidget* wMoved = sDrag->Widget();
        if ((wMoved == nullptr) || (sTarget == nullptr)) {
            return;
        }
        // DropX and DropY belong to the widget that received the drop.
        tWidget* wHit = sTarget;
        // A drop on the moved widget, or on one of its children, lands on its parent.
        while ((sTarget != nullptr) && WidgetInside(wMoved, sTarget)) {
            sTarget = sTarget->Parent();
        }
        if ((sTarget != nullptr) && (sTarget->Id() == "Surface")) {
            tWidget* wDesign = sTarget->Find("Design");
            if (wDesign != nullptr) {
                sTarget = wDesign;
            }
        }
        tBool wOnPage = false;
        for (tWidget* wWidget = sTarget; wWidget != nullptr; wWidget = wWidget->Parent()) {
            if (wWidget->Id() == "Design") {
                wOnPage = true;
                break;
            }
        }
        if (!wOnPage) {
            return;
        }
        SkScalar wX = 0;
        SkScalar wY = 0;
        DropPoint(wHit, sTarget, sDrag, wX, wY);
        tWidget* wOld = wMoved->Parent();
        tInt wOldIndex = ChildSlot(wOld, wMoved);
        tInt wIndex = DropIndex(sTarget, wMoved, wX, wY);
        // A drop on the same slot is not an edit.
        if ((wOld == sTarget) && (wOldIndex == wIndex)) {
            return;
        }
        if ((wOld == nullptr) || !sTarget->PlaceChild(wMoved, wIndex)) {
            return;
        }
        if ((wOld != nullptr) && (wOld != sTarget)) {
            wOld->ApplyFormatUp();
        }
        // A container with an auto height grows or shrinks with its content.
        sTarget->ApplyFormatUp();
        wMoved->ApplyFormat();
        tWindow* wWindow = sTarget->Window();
        if (wWindow != nullptr) {
            wWindow->Invalidate();
            tDesignPick* wPick = wWindow->FindWidget<tDesignPick>("DesignPick");
            if (wPick != nullptr) {
                wPick->Select(wMoved);
            }
        }
        DesignCommit(new tUndoDesignDrop(wMoved, sTarget, wIndex, wOld, wOldIndex, false));
    }

    void DropWidget(tWidget* sTarget, tDrag* sDrag);

    void DropWidget(tWidget* sTarget, tDrag* sDrag) {
        if (DesignState().m_Running || (sTarget == nullptr) || (sDrag == nullptr)) {
            return;
        }
        if (sDrag->Kind() == "move") {
            MovePlaced(sTarget, sDrag);
            return;
        }
        if (sDrag->Kind() != "widget") {
            return;
        }
        tWidgetFactory::RegisterWidgets();
        tWidget* wMade = tWidgetFactory::CreateWidget(sDrag->Text());
        if (wMade == nullptr) {
            ShowStatus(sTarget->Window(), "Unknown widget: " + sDrag->Text());
            return;
        }
        // A loaded page keeps its own ids, so skip the ones already on the page.
        static tInt wNext = 1;
        tWindow* wOwner = sTarget->Window();
        tWidget* wPage = (wOwner == nullptr) ? nullptr : wOwner->FindWidget<tWidget>("Design");
        tString wId;
        do {
            tStringStream wName;
            wName << sDrag->Text() << wNext++;
            wId = wName.str();
        } while ((wPage != nullptr) && (wPage->Find(wId) != nullptr));
        wMade->Id(wId);
        wMade->Display(tDisplay::Top);
        if (sDrag->Text() == "splitter") {
            wMade->UnitWidth(tUnitCss(100, tUnitMetrics::percent));
            wMade->UnitHeight(tUnitCss(6, tUnitMetrics::pixels));
        } else if (IsContainerTag(sDrag->Text())) {
            wMade->UnitWidth(tUnitCss(100, tUnitMetrics::percent));
            wMade->UnitHeight(tUnitCss(72, tUnitMetrics::pixels));
        } else {
            wMade->UnitWidth(tUnitCss(160, tUnitMetrics::pixels));
            wMade->UnitHeight(tUnitCss(32, tUnitMetrics::pixels));
        }
        tLabel* wLabel = dynamic_cast<tLabel*>(wMade);
        if (wLabel != nullptr) {
            wLabel->Text(sDrag->Text());
        }
        ArmPlacedWidget(wMade, sDrag->Text());
        // The first widget of a type brings the rule of its type into the table.
        SeedTypeRule(wOwner, wMade->Class());
        // The page frame accepts a drop, but the widget belongs in the page.
        tWidget* wHit = sTarget;
        if (sTarget->Id() == "Surface") {
            tWidget* wDesign = sTarget->Find("Design");
            if (wDesign != nullptr) {
                sTarget = wDesign;
            }
        }
        SkScalar wX = 0;
        SkScalar wY = 0;
        DropPoint(wHit, sTarget, sDrag, wX, wY);
        // Same slot as a move: before the child whose center is past the pointer.
        if (!sTarget->PlaceChild(wMade, DropIndex(sTarget, nullptr, wX, wY))) {
            delete wMade;
            return;
        }
        sTarget->ApplyFormatUp();
        wMade->ApplyFormat();
        DesignCommit(new tUndoDesignDrop(wMade, sTarget, ChildSlot(sTarget, wMade), nullptr, -1, true));
        tDesignPick* wPick = sTarget->Window()->FindWidget<tDesignPick>("DesignPick");
        if (wPick != nullptr) {
            wPick->Select(wMade);
        } else {
            ShowStatus(sTarget->Window(), "Added " + wMade->Id());
        }
    }

    // The palette has no widget yet. The preview is the size the drop will create.
    void PaintPaletteDrag(tWidget* sSource, tDrag* sDrag, SkCanvas* sCanvas, SkScalar sX, SkScalar sY) {
        if ((sSource == nullptr) || (sDrag == nullptr) || (sCanvas == nullptr)) {
            return;
        }
        tWindow* wWindow = sSource->Window();
        SkScalar wZoom = (wWindow == nullptr) ? 1 : wWindow->Zoom();
        if (wZoom <= 0) {
            wZoom = 1;
        }
        tListBox* wList = dynamic_cast<tListBox*>(sSource);
        tListBoxItem* wItem = (wList == nullptr) ? nullptr : wList->ListBoxItem(wList->SelectIndex());
        tString wSvg = (wItem == nullptr) ? tString() : wItem->Svg();
        tString wTag = sDrag->Text();
        SkScalar wWidth = 160 * wZoom /2;
        SkScalar wHeight = 32 * wZoom /2;
        if (wTag == "splitter") {
            wWidth = 220 * wZoom;
            wHeight = 6 * wZoom;
        } else if (IsContainerTag(wTag)) {
            wWidth = 220 * wZoom;
            wHeight = 72 * wZoom;
        }
        // The pointer stays near the top-left, as if it had grabbed the widget.
        SkRect wRect = SkRect::MakeXYWH(sX - 12 * wZoom, sY - 12 * wZoom, wWidth, wHeight);
        SkPaint wFill;
        wFill.setAntiAlias(true);
        wFill.setColor(SkColorSetARGB(210, 232, 238, 246));
        sCanvas->drawRoundRect(wRect, 4 * wZoom, 4 * wZoom, wFill);
        SkPaint wStroke;
        wStroke.setStyle(SkPaint::kStroke_Style);
        wStroke.setStrokeWidth(wZoom);
        wStroke.setAntiAlias(true);
        wStroke.setColor(SkColorSetARGB(255, 26, 115, 232));
        sCanvas->drawRoundRect(wRect, 4 * wZoom, 4 * wZoom, wStroke);
        SkScalar wPad = 4 * wZoom;
        SkScalar wSide = 24 * wZoom;
        if (wSide > wHeight - 2 * wPad) {
            wSide = wHeight - 2 * wPad;
        }
        SkScalar wTextX = wRect.fLeft + wPad;
        if ((wSvg != "") && (wWindow != nullptr) && (wSide > 0)) {
            SkRect wIcon = SkRect::MakeXYWH(wRect.fLeft + wPad, wRect.centerY() - wSide / 2, wSide, wSide);
            wWindow->ResourceRoot()->PaintSvg(wSvg, sCanvas, wIcon);
            wTextX = wIcon.fRight + wPad;
        }
        if ((wTag != "") && (wHeight >= 16 * wZoom)) {
            SkFont wFont;
            wFont.setEdging(SkFont::Edging::kSubpixelAntiAlias);
            wFont.setSize(14 * wZoom);
            if ((wWindow != nullptr) && (wWindow->FontMgr() != nullptr)) {
                wFont.setTypeface(sk_sp<SkTypeface>(wWindow->FontMgr()->matchFamilyStyle("Arial", SkFontStyle())));
            }
            SkPaint wInk;
            wInk.setAntiAlias(true);
            wInk.setColor(SkColorSetARGB(255, 26, 26, 26));
            sCanvas->drawSimpleText(wTag.c_str(), wTag.size(), SkTextEncoding::kUTF8,
                wTextX, wRect.centerY() + wFont.getSize() * 0.35f, wFont, wInk);
        }
    }

} // namespace

    void ArmPlacedWidget(tWidget* sWidget, const tString& sTag) {
        if (sWidget == nullptr) {
            return;
        }
        // No class: the widget reads the rule of its type (".button", ".label"), like in the
        // final page. A class written by the user is kept.
        if (IsContainerTag(sTag)) {
            sWidget->DropTarget(true);
            sWidget->Dropped.Connect(DropWidget);
        }
        EnablePlacedDrag(sWidget);
    }

    void ConnectDrag(tWindow* sWindow) {
        tListBox* wPalette = sWindow->FindWidget<tListBox>("PaletteList");
        if (wPalette != nullptr) {
            wPalette->DragSource(true);
            wPalette->DragPrepare.Connect([](tWidget* sWidget, tDrag* sDrag) {
                if (DesignState().m_Running) {
                    sDrag->Accepted(false);
                    return;
                }
                tListBox* wList = dynamic_cast<tListBox*>(sWidget);
                tListBoxItem* wItem = (wList == nullptr) ? nullptr : wList->ListBoxItem(wList->SelectIndex());
                if (wItem == nullptr) {
                    sDrag->Accepted(false);
                    return;
                }
                sDrag->Kind("widget");
                sDrag->Text(wItem->Label());
                sDrag->Accepted(true);
            });
            wPalette->DragPaint.Connect(PaintPaletteDrag);
        }
        tWidget* wDesign = sWindow->FindWidget<tWidget>("Design");
        if (wDesign != nullptr) {
            wDesign->DropTarget(true);
            wDesign->Dropped.Connect(DropWidget);
        }
        // The hint and the margin around the page are not Design. The page frame
        // accepts those drops and DropWidget forwards them into Design.
        tWidget* wSurface = sWindow->FindWidget<tWidget>("Surface");
        if (wSurface != nullptr) {
            wSurface->DropTarget(true);
            wSurface->Dropped.Connect(DropWidget);
        }
    }

    // ItemPaint draws the row image. The list keeps the label to the right of that square.
    void ConnectItemPaint(tWindow* sWindow) {
        tListBox* wPalette = sWindow->FindWidget<tListBox>("PaletteList");
        if (wPalette == nullptr) {
            return;
        }
        wPalette->ItemPaint.Connect([](tListBox* sList, tListBoxItem* sItem, SkCanvas* sCanvas, SkRect sRect) {
            if ((sItem == nullptr) || (sItem->Svg() == "") || (sCanvas == nullptr)) {
                return;
            }
            SkScalar wSide = sRect.height();
            if (wSide > sRect.width()) {
                wSide = sRect.width();
            }
            SkRect wIcon = SkRect::MakeXYWH(sRect.fLeft, sRect.fTop, wSide, wSide);
            tWindow* wWindow = sList->Window();
            if (wWindow != nullptr) {
                wWindow->ResourceRoot()->PaintSvg(sItem->Svg(), sCanvas, wIcon);
            }
        });
    }

}
