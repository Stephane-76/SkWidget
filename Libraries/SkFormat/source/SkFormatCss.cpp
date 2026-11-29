//=============================================================================
// SkFormat (Sub system of Css )
//=============================================================================

#include "../include/SkFormatCss.hpp"
#include "../include/SkFormatRoot.hpp"
#include <SkVariant.hpp>

namespace SkFormat {


    // Cursor names ===========================================================
    namespace {
        struct tCursorCssName { tCursorCss m_Cursor; const tChar* m_Name; };
        // The first name of a cursor is the one CursorCssName gives back.
        const tCursorCssName k_CursorCssNames[] = {
            { tCursorCss::Default,    "default" },
            { tCursorCss::Default,    "auto" },
            { tCursorCss::Default,    "inherit" },
            { tCursorCss::Arrow,      "arrow" },
            { tCursorCss::Hand,       "pointer" },
            { tCursorCss::Hand,       "hand" },
            { tCursorCss::Text,       "text" },
            { tCursorCss::Wait,       "wait" },
            { tCursorCss::Wait,       "progress" },
            { tCursorCss::Crosshair,  "crosshair" },
            { tCursorCss::Move,       "move" },
            { tCursorCss::Move,       "grab" },
            { tCursorCss::Move,       "all-scroll" },
            { tCursorCss::ResizeEW,   "ew-resize" },
            { tCursorCss::ResizeEW,   "col-resize" },
            { tCursorCss::ResizeEW,   "e-resize" },
            { tCursorCss::ResizeEW,   "w-resize" },
            { tCursorCss::ResizeNS,   "ns-resize" },
            { tCursorCss::ResizeNS,   "row-resize" },
            { tCursorCss::ResizeNS,   "n-resize" },
            { tCursorCss::ResizeNS,   "s-resize" },
            { tCursorCss::ResizeNESW, "nesw-resize" },
            { tCursorCss::ResizeNESW, "ne-resize" },
            { tCursorCss::ResizeNESW, "sw-resize" },
            { tCursorCss::ResizeNWSE, "nwse-resize" },
            { tCursorCss::ResizeNWSE, "nw-resize" },
            { tCursorCss::ResizeNWSE, "se-resize" },
            { tCursorCss::NotAllowed, "not-allowed" },
            { tCursorCss::NotAllowed, "no-drop" },
            { tCursorCss::None,       "none" },
        };
    }

    tString CursorCssName(tCursorCss sCursor) {
        for (const tCursorCssName& wName : k_CursorCssNames) {
            if (wName.m_Cursor == sCursor) {
                return(wName.m_Name);
            }
        }
        return("");
    }

    tCursorCss CursorCssFromName(const tString& sName) {
        for (const tCursorCssName& wName : k_CursorCssNames) {
            if (sName == wName.m_Name) {
                return(wName.m_Cursor);
            }
        }
        return(tCursorCss::NotSet);
    }

    // Layout names ===========================================================
    namespace {
        // Byte value of an enum and its CSS names. The first name is the canonical one.
        struct tByteName { tByte m_Value; const tChar* m_Name; };

        const tByteName k_DisplayNames[] = {
            { tByte(tDisplayCss::Block),       "block" },
            { tByte(tDisplayCss::Inline),      "inline" },
            { tByte(tDisplayCss::InlineBlock), "inline-block" },
            { tByte(tDisplayCss::Flex),        "flex" },
            { tByte(tDisplayCss::Grid),        "grid" },
            { tByte(tDisplayCss::None),        "none" },
        };
        const tByteName k_PositionNames[] = {
            { tByte(tPositionCss::Relative), "relative" },
            { tByte(tPositionCss::Absolute), "absolute" },
            { tByte(tPositionCss::Fixed),    "fixed" },
        };
        const tByteName k_FlexDirectionNames[] = {
            { tByte(tFlexDirectionCss::Row),    "row" },
            { tByte(tFlexDirectionCss::Column), "column" },
        };
        const tByteName k_FlexWrapNames[] = {
            { tByte(tFlexWrapCss::NoWrap), "nowrap" },
            { tByte(tFlexWrapCss::Wrap),   "wrap" },
        };
        const tByteName k_JustifyNames[] = {
            { tByte(tJustifyCss::Start),        "flex-start" },
            { tByte(tJustifyCss::Start),        "start" },
            { tByte(tJustifyCss::Start),        "normal" },
            { tByte(tJustifyCss::End),          "flex-end" },
            { tByte(tJustifyCss::End),          "end" },
            { tByte(tJustifyCss::Center),       "center" },
            { tByte(tJustifyCss::SpaceBetween), "space-between" },
            { tByte(tJustifyCss::SpaceAround),  "space-around" },
            { tByte(tJustifyCss::SpaceEvenly),  "space-evenly" },
        };
        const tByteName k_AlignNames[] = {
            { tByte(tAlignCss::Stretch), "stretch" },
            { tByte(tAlignCss::Stretch), "normal" },
            { tByte(tAlignCss::Start),   "flex-start" },
            { tByte(tAlignCss::Start),   "start" },
            { tByte(tAlignCss::End),     "flex-end" },
            { tByte(tAlignCss::End),     "end" },
            { tByte(tAlignCss::Center),  "center" },
        };

        template <tSize N>
        tString NameOf(const tByteName (&sTable)[N], tByte sValue) {
            for (const tByteName& wName : sTable) {
                if (wName.m_Value == sValue) return(wName.m_Name);
            }
            return("");
        }
        // 0 is NotSet in every layout enum.
        template <tSize N>
        tByte ValueOf(const tByteName (&sTable)[N], const tString& sName) {
            for (const tByteName& wName : sTable) {
                if (sName == wName.m_Name) return(wName.m_Value);
            }
            return(0);
        }
    }

    tString DisplayCssName(tDisplayCss sValue) { return(NameOf(k_DisplayNames, tByte(sValue))); }
    tDisplayCss DisplayCssFromName(const tString& sName) { return(tDisplayCss(ValueOf(k_DisplayNames, sName))); }
    tString PositionCssName(tPositionCss sValue) { return(NameOf(k_PositionNames, tByte(sValue))); }
    tPositionCss PositionCssFromName(const tString& sName) { return(tPositionCss(ValueOf(k_PositionNames, sName))); }
    tString FlexDirectionCssName(tFlexDirectionCss sValue) { return(NameOf(k_FlexDirectionNames, tByte(sValue))); }
    tFlexDirectionCss FlexDirectionCssFromName(const tString& sName) { return(tFlexDirectionCss(ValueOf(k_FlexDirectionNames, sName))); }
    tString FlexWrapCssName(tFlexWrapCss sValue) { return(NameOf(k_FlexWrapNames, tByte(sValue))); }
    tFlexWrapCss FlexWrapCssFromName(const tString& sName) { return(tFlexWrapCss(ValueOf(k_FlexWrapNames, sName))); }
    tString JustifyCssName(tJustifyCss sValue) { return(NameOf(k_JustifyNames, tByte(sValue))); }
    tJustifyCss JustifyCssFromName(const tString& sName) { return(tJustifyCss(ValueOf(k_JustifyNames, sName))); }
    tString AlignCssName(tAlignCss sValue) { return(NameOf(k_AlignNames, tByte(sValue))); }
    tAlignCss AlignCssFromName(const tString& sName) { return(tAlignCss(ValueOf(k_AlignNames, sName))); }

    // tLayoutCss =============================================================
    namespace {
        // tUnitCss accessors are not const: compare through copies.
        tBool UnitEqual(const tUnitCss& sA, const tUnitCss& sB) {
            tUnitCss wA(sA);
            tUnitCss wB(sB);
            return((wA.Unit() == wB.Unit()) && (wA.Value() == wB.Value()));
        }
        // A flex factor as CSS text: 1, 0.5.
        tString FloatText(tFloat sValue) {
            tStringStream wStream;
            wStream << sValue;
            return(wStream.str());
        }
    }

    tLayoutCss::tLayoutCss() :
        m_Display(tDisplayCss::NotSet),
        m_Position(tPositionCss::NotSet),
        m_Left(),
        m_Top(),
        m_Right(),
        m_Bottom(),
        m_FlexDirection(tFlexDirectionCss::NotSet),
        m_FlexWrap(tFlexWrapCss::NotSet),
        m_FlexGrow(-1),
        m_FlexShrink(-1),
        m_FlexBasis(),
        m_JustifyContent(tJustifyCss::NotSet),
        m_AlignItems(tAlignCss::NotSet),
        m_JustifyItems(tAlignCss::NotSet),
        m_AlignContent(tAlignCss::NotSet),
        m_RowGap(),
        m_ColumnGap(),
        m_GridTemplateColumns(),
        m_GridTemplateRows(),
        m_GridColumn(),
        m_GridRow() {}

    void tLayoutCss::Clear() {
        *this = tLayoutCss();
    }

    tBool tLayoutCss::IsEmpty() const {
        return((m_Display == tDisplayCss::NotSet) &&
            (m_Position == tPositionCss::NotSet) &&
            tUnitCss(m_Left).IsNone() &&
            tUnitCss(m_Top).IsNone() &&
            tUnitCss(m_Right).IsNone() &&
            tUnitCss(m_Bottom).IsNone() &&
            (m_FlexDirection == tFlexDirectionCss::NotSet) &&
            (m_FlexWrap == tFlexWrapCss::NotSet) &&
            (m_FlexGrow < 0) &&
            (m_FlexShrink < 0) &&
            tUnitCss(m_FlexBasis).IsNone() &&
            (m_JustifyContent == tJustifyCss::NotSet) &&
            (m_AlignItems == tAlignCss::NotSet) &&
            (m_JustifyItems == tAlignCss::NotSet) &&
            (m_AlignContent == tAlignCss::NotSet) &&
            tUnitCss(m_RowGap).Empty() &&
            tUnitCss(m_ColumnGap).Empty() &&
            m_GridTemplateColumns.empty() &&
            m_GridTemplateRows.empty() &&
            m_GridColumn.empty() &&
            m_GridRow.empty());
    }

    tBool tLayoutCss::operator==(const tLayoutCss& sOther) const {
        return((m_Display == sOther.m_Display) &&
            (m_Position == sOther.m_Position) &&
            UnitEqual(m_Left, sOther.m_Left) &&
            UnitEqual(m_Top, sOther.m_Top) &&
            UnitEqual(m_Right, sOther.m_Right) &&
            UnitEqual(m_Bottom, sOther.m_Bottom) &&
            (m_FlexDirection == sOther.m_FlexDirection) &&
            (m_FlexWrap == sOther.m_FlexWrap) &&
            (m_FlexGrow == sOther.m_FlexGrow) &&
            (m_FlexShrink == sOther.m_FlexShrink) &&
            UnitEqual(m_FlexBasis, sOther.m_FlexBasis) &&
            (m_JustifyContent == sOther.m_JustifyContent) &&
            (m_AlignItems == sOther.m_AlignItems) &&
            (m_JustifyItems == sOther.m_JustifyItems) &&
            (m_AlignContent == sOther.m_AlignContent) &&
            UnitEqual(m_RowGap, sOther.m_RowGap) &&
            UnitEqual(m_ColumnGap, sOther.m_ColumnGap) &&
            (m_GridTemplateColumns == sOther.m_GridTemplateColumns) &&
            (m_GridTemplateRows == sOther.m_GridTemplateRows) &&
            (m_GridColumn == sOther.m_GridColumn) &&
            (m_GridRow == sOther.m_GridRow));
    }

    void tLayoutCss::Merge(const tLayoutCss& sOther) {
        if (sOther.m_Display != tDisplayCss::NotSet) m_Display = sOther.m_Display;
        if (sOther.m_Position != tPositionCss::NotSet) m_Position = sOther.m_Position;
        // An auto inset is a real value: it overrides an earlier left, top, right or bottom.
        if (!tUnitCss(sOther.m_Left).IsNone()) m_Left = sOther.m_Left;
        if (!tUnitCss(sOther.m_Top).IsNone()) m_Top = sOther.m_Top;
        if (!tUnitCss(sOther.m_Right).IsNone()) m_Right = sOther.m_Right;
        if (!tUnitCss(sOther.m_Bottom).IsNone()) m_Bottom = sOther.m_Bottom;
        if (sOther.m_FlexDirection != tFlexDirectionCss::NotSet) m_FlexDirection = sOther.m_FlexDirection;
        if (sOther.m_FlexWrap != tFlexWrapCss::NotSet) m_FlexWrap = sOther.m_FlexWrap;
        if (sOther.m_FlexGrow >= 0) m_FlexGrow = sOther.m_FlexGrow;
        if (sOther.m_FlexShrink >= 0) m_FlexShrink = sOther.m_FlexShrink;
        // An auto basis is a real value: it overrides an earlier length.
        if (!tUnitCss(sOther.m_FlexBasis).IsNone()) m_FlexBasis = sOther.m_FlexBasis;
        if (sOther.m_JustifyContent != tJustifyCss::NotSet) m_JustifyContent = sOther.m_JustifyContent;
        if (sOther.m_AlignItems != tAlignCss::NotSet) m_AlignItems = sOther.m_AlignItems;
        if (sOther.m_JustifyItems != tAlignCss::NotSet) m_JustifyItems = sOther.m_JustifyItems;
        if (sOther.m_AlignContent != tAlignCss::NotSet) m_AlignContent = sOther.m_AlignContent;
        if (!tUnitCss(sOther.m_RowGap).Empty()) m_RowGap = sOther.m_RowGap;
        if (!tUnitCss(sOther.m_ColumnGap).Empty()) m_ColumnGap = sOther.m_ColumnGap;
        if (!sOther.m_GridTemplateColumns.empty()) m_GridTemplateColumns = sOther.m_GridTemplateColumns;
        if (!sOther.m_GridTemplateRows.empty()) m_GridTemplateRows = sOther.m_GridTemplateRows;
        if (!sOther.m_GridColumn.empty()) m_GridColumn = sOther.m_GridColumn;
        if (!sOther.m_GridRow.empty()) m_GridRow = sOther.m_GridRow;
    }

    void tLayoutCss::Key(tStringStream& sStream) const {
        if (m_Display != tDisplayCss::NotSet) sStream << "ld" << tInt(m_Display);
        if (m_Position != tPositionCss::NotSet) sStream << "lp" << tInt(m_Position);
        if (!tUnitCss(m_Left).IsNone()) sStream << "ll" << m_Left;
        if (!tUnitCss(m_Top).IsNone()) sStream << "lt" << m_Top;
        if (!tUnitCss(m_Right).IsNone()) sStream << "lr" << m_Right;
        if (!tUnitCss(m_Bottom).IsNone()) sStream << "lb" << m_Bottom;
        if (m_FlexDirection != tFlexDirectionCss::NotSet) sStream << "lfd" << tInt(m_FlexDirection);
        if (m_FlexWrap != tFlexWrapCss::NotSet) sStream << "lfw" << tInt(m_FlexWrap);
        if (m_FlexGrow >= 0) sStream << "lfg" << m_FlexGrow;
        if (m_FlexShrink >= 0) sStream << "lfs" << m_FlexShrink;
        if (!tUnitCss(m_FlexBasis).IsNone()) sStream << "lfb" << m_FlexBasis;
        if (m_JustifyContent != tJustifyCss::NotSet) sStream << "ljc" << tInt(m_JustifyContent);
        if (m_AlignItems != tAlignCss::NotSet) sStream << "lai" << tInt(m_AlignItems);
        if (m_JustifyItems != tAlignCss::NotSet) sStream << "lji" << tInt(m_JustifyItems);
        if (m_AlignContent != tAlignCss::NotSet) sStream << "lac" << tInt(m_AlignContent);
        if (!tUnitCss(m_RowGap).Empty()) sStream << "lrg" << m_RowGap;
        if (!tUnitCss(m_ColumnGap).Empty()) sStream << "lcg" << m_ColumnGap;
        if (!m_GridTemplateColumns.empty()) sStream << "lgc[" << m_GridTemplateColumns << "]";
        if (!m_GridTemplateRows.empty()) sStream << "lgr[" << m_GridTemplateRows << "]";
        if (!m_GridColumn.empty()) sStream << "lpc[" << m_GridColumn << "]";
        if (!m_GridRow.empty()) sStream << "lpr[" << m_GridRow << "]";
    }

    void tLayoutCss::StrCss(tStringStream& sStream, tBool& sOk, const tString& sSeparator) const {
        auto wEmit = [&](const tChar* sName, const tString& sValue) {
            if (sOk) sStream << sSeparator;
            sOk = true;
            sStream << sName << ":" << sValue;
        };
        if (m_Display != tDisplayCss::NotSet) wEmit("display", DisplayCssName(m_Display));
        if (m_Position != tPositionCss::NotSet) wEmit("position", PositionCssName(m_Position));
        if (!tUnitCss(m_Left).IsNone()) wEmit("left", tUnitCss(m_Left).Str());
        if (!tUnitCss(m_Top).IsNone()) wEmit("top", tUnitCss(m_Top).Str());
        if (!tUnitCss(m_Right).IsNone()) wEmit("right", tUnitCss(m_Right).Str());
        if (!tUnitCss(m_Bottom).IsNone()) wEmit("bottom", tUnitCss(m_Bottom).Str());
        if (m_FlexDirection != tFlexDirectionCss::NotSet) wEmit("flex-direction", FlexDirectionCssName(m_FlexDirection));
        if (m_FlexWrap != tFlexWrapCss::NotSet) wEmit("flex-wrap", FlexWrapCssName(m_FlexWrap));
        if (m_FlexGrow >= 0) wEmit("flex-grow", FloatText(m_FlexGrow));
        if (m_FlexShrink >= 0) wEmit("flex-shrink", FloatText(m_FlexShrink));
        if (!tUnitCss(m_FlexBasis).IsNone()) wEmit("flex-basis", tUnitCss(m_FlexBasis).Str());
        if (m_JustifyContent != tJustifyCss::NotSet) wEmit("justify-content", JustifyCssName(m_JustifyContent));
        if (m_AlignItems != tAlignCss::NotSet) wEmit("align-items", AlignCssName(m_AlignItems));
        if (m_JustifyItems != tAlignCss::NotSet) wEmit("justify-items", AlignCssName(m_JustifyItems));
        if (m_AlignContent != tAlignCss::NotSet) wEmit("align-content", AlignCssName(m_AlignContent));
        tBool wRowGap = !tUnitCss(m_RowGap).Empty();
        tBool wColumnGap = !tUnitCss(m_ColumnGap).Empty();
        if (wRowGap && wColumnGap && UnitEqual(m_RowGap, m_ColumnGap)) {
            wEmit("gap", tUnitCss(m_RowGap).Str());
        } else {
            if (wRowGap) wEmit("row-gap", tUnitCss(m_RowGap).Str());
            if (wColumnGap) wEmit("column-gap", tUnitCss(m_ColumnGap).Str());
        }
        if (!m_GridTemplateColumns.empty()) wEmit("grid-template-columns", m_GridTemplateColumns);
        if (!m_GridTemplateRows.empty()) wEmit("grid-template-rows", m_GridTemplateRows);
        if (!m_GridColumn.empty()) wEmit("grid-column", m_GridColumn);
        if (!m_GridRow.empty()) wEmit("grid-row", m_GridRow);
    }

    void tLayoutCss::Str(tStringStream& sStream) const {
        tBool wOk = false;
        tStringStream wCss;
        StrCss(wCss, wOk, " ");
        if (wOk) sStream << wCss.str() << " ";
    }

    void tLayoutCss::Json(Writer<StringBuffer>* sWriter) const {
        sWriter->StartObject();
        if (m_Display != tDisplayCss::NotSet) { sWriter->Key("d"); sWriter->Int(tInt(m_Display)); }
        if (m_Position != tPositionCss::NotSet) { sWriter->Key("po"); sWriter->Int(tInt(m_Position)); }
        if (!tUnitCss(m_Left).IsNone()) { sWriter->Key("l"); tUnitCss(m_Left).Json(sWriter); }
        if (!tUnitCss(m_Top).IsNone()) { sWriter->Key("t"); tUnitCss(m_Top).Json(sWriter); }
        if (!tUnitCss(m_Right).IsNone()) { sWriter->Key("r"); tUnitCss(m_Right).Json(sWriter); }
        if (!tUnitCss(m_Bottom).IsNone()) { sWriter->Key("b"); tUnitCss(m_Bottom).Json(sWriter); }
        if (m_FlexDirection != tFlexDirectionCss::NotSet) { sWriter->Key("fd"); sWriter->Int(tInt(m_FlexDirection)); }
        if (m_FlexWrap != tFlexWrapCss::NotSet) { sWriter->Key("fw"); sWriter->Int(tInt(m_FlexWrap)); }
        if (m_FlexGrow >= 0) { sWriter->Key("fg"); sWriter->Double(m_FlexGrow); }
        if (m_FlexShrink >= 0) { sWriter->Key("fs"); sWriter->Double(m_FlexShrink); }
        if (!tUnitCss(m_FlexBasis).IsNone()) { sWriter->Key("fb"); tUnitCss(m_FlexBasis).Json(sWriter); }
        if (m_JustifyContent != tJustifyCss::NotSet) { sWriter->Key("jc"); sWriter->Int(tInt(m_JustifyContent)); }
        if (m_AlignItems != tAlignCss::NotSet) { sWriter->Key("ai"); sWriter->Int(tInt(m_AlignItems)); }
        if (m_JustifyItems != tAlignCss::NotSet) { sWriter->Key("ji"); sWriter->Int(tInt(m_JustifyItems)); }
        if (m_AlignContent != tAlignCss::NotSet) { sWriter->Key("ac"); sWriter->Int(tInt(m_AlignContent)); }
        if (!tUnitCss(m_RowGap).Empty()) { sWriter->Key("rg"); tUnitCss(m_RowGap).Json(sWriter); }
        if (!tUnitCss(m_ColumnGap).Empty()) { sWriter->Key("cg"); tUnitCss(m_ColumnGap).Json(sWriter); }
        if (!m_GridTemplateColumns.empty()) { sWriter->Key("gtc"); sWriter->String(m_GridTemplateColumns.c_str()); }
        if (!m_GridTemplateRows.empty()) { sWriter->Key("gtr"); sWriter->String(m_GridTemplateRows.c_str()); }
        if (!m_GridColumn.empty()) { sWriter->Key("gc"); sWriter->String(m_GridColumn.c_str()); }
        if (!m_GridRow.empty()) { sWriter->Key("gr"); sWriter->String(m_GridRow.c_str()); }
        sWriter->EndObject();
    }

    void tLayoutCss::Json(const Value& sValue) {
        if (sValue.HasMember("d") && sValue["d"].IsInt()) m_Display = tDisplayCss(sValue["d"].GetInt());
        if (sValue.HasMember("po") && sValue["po"].IsInt()) m_Position = tPositionCss(sValue["po"].GetInt());
        if (sValue.HasMember("l")) m_Left.Json(sValue["l"]);
        if (sValue.HasMember("t")) m_Top.Json(sValue["t"]);
        if (sValue.HasMember("r")) m_Right.Json(sValue["r"]);
        if (sValue.HasMember("b")) m_Bottom.Json(sValue["b"]);
        if (sValue.HasMember("fd") && sValue["fd"].IsInt()) m_FlexDirection = tFlexDirectionCss(sValue["fd"].GetInt());
        if (sValue.HasMember("fw") && sValue["fw"].IsInt()) m_FlexWrap = tFlexWrapCss(sValue["fw"].GetInt());
        if (sValue.HasMember("fg") && sValue["fg"].IsNumber()) m_FlexGrow = tFloat(sValue["fg"].GetDouble());
        if (sValue.HasMember("fs") && sValue["fs"].IsNumber()) m_FlexShrink = tFloat(sValue["fs"].GetDouble());
        if (sValue.HasMember("fb")) m_FlexBasis.Json(sValue["fb"]);
        if (sValue.HasMember("jc") && sValue["jc"].IsInt()) m_JustifyContent = tJustifyCss(sValue["jc"].GetInt());
        if (sValue.HasMember("ai") && sValue["ai"].IsInt()) m_AlignItems = tAlignCss(sValue["ai"].GetInt());
        if (sValue.HasMember("ji") && sValue["ji"].IsInt()) m_JustifyItems = tAlignCss(sValue["ji"].GetInt());
        if (sValue.HasMember("ac") && sValue["ac"].IsInt()) m_AlignContent = tAlignCss(sValue["ac"].GetInt());
        // "g" is the single gap of the first files.
        if (sValue.HasMember("g")) { m_RowGap.Json(sValue["g"]); m_ColumnGap = m_RowGap; }
        if (sValue.HasMember("rg")) { m_RowGap.Json(sValue["rg"]); }
        if (sValue.HasMember("cg")) { m_ColumnGap.Json(sValue["cg"]); }
        if (sValue.HasMember("gtc") && sValue["gtc"].IsString()) m_GridTemplateColumns = sValue["gtc"].GetString();
        if (sValue.HasMember("gtr") && sValue["gtr"].IsString()) m_GridTemplateRows = sValue["gtr"].GetString();
        if (sValue.HasMember("gc") && sValue["gc"].IsString()) m_GridColumn = sValue["gc"].GetString();
        if (sValue.HasMember("gr") && sValue["gr"].IsString()) m_GridRow = sValue["gr"].GetString();
    }

    // SkAllocatorFormatCssExtention ==========================================
    tFormatCssExtension::tFormatCssExtension() : tClass(),
        m_Layout(),
        m_MinWidth(tUnitCss(0, tUnitMetrics::none)),
        m_MaxWidth(tUnitCss(0, tUnitMetrics::none)),
        m_MinHeight(tUnitCss(0, tUnitMetrics::none)),
        m_MaxHeight(tUnitCss(0, tUnitMetrics::none)),
        m_Shadow(0),
        m_AccentColor(),
        m_AccentOff(),
        m_Cursor(tCursorCss::NotSet),
        m_HasZIndex(false),
        m_ZIndexAuto(false),
        m_ZIndex(0) {
    }

    tFormatCssExtension::tFormatCssExtension(tFormatCssExtension& sFormatCssExtension) : tClass(),
        m_Layout(sFormatCssExtension.m_Layout),
        m_MinWidth(sFormatCssExtension.m_MinWidth),
        m_MaxWidth(sFormatCssExtension.m_MaxWidth),
        m_MinHeight(sFormatCssExtension.m_MinHeight),
        m_MaxHeight(sFormatCssExtension.m_MaxHeight),
        m_Shadow(sFormatCssExtension.m_Shadow),
        m_AccentColor(sFormatCssExtension.m_AccentColor),
        m_AccentOff(sFormatCssExtension.m_AccentOff),
        m_Cursor(sFormatCssExtension.m_Cursor),
        m_HasZIndex(sFormatCssExtension.m_HasZIndex),
        m_ZIndexAuto(sFormatCssExtension.m_ZIndexAuto),
        m_ZIndex(sFormatCssExtension.m_ZIndex) {
    }

    void tFormatCssExtension::Clear() {
        m_Layout.Clear();
        m_MinWidth = tUnitCss(0, tUnitMetrics::none);
        m_MaxWidth = tUnitCss(0, tUnitMetrics::none);
        m_MinHeight = tUnitCss(0, tUnitMetrics::none);
        m_MaxHeight = tUnitCss(0, tUnitMetrics::none);
        m_Shadow = 0;
        m_AccentColor.NotUse(true);
        m_AccentOff.NotUse(true);
        m_Cursor = tCursorCss::NotSet;
        m_HasZIndex = false;
        m_ZIndexAuto = false;
        m_ZIndex = 0;
    }

    tBool tFormatCssExtension::IsEmpty() const {
        // tUnitCss::Empty() is not const: test through copies.
        return(m_Layout.IsEmpty() &&
            tUnitCss(m_MinWidth).IsNone() &&
            tUnitCss(m_MaxWidth).IsNone() &&
            tUnitCss(m_MinHeight).IsNone() &&
            tUnitCss(m_MaxHeight).IsNone() &&
            (m_Shadow == 0) &&
            tColorCss(m_AccentColor).NotUse() &&
            tColorCss(m_AccentOff).NotUse() &&
            (m_Cursor == tCursorCss::NotSet) &&
            (!m_HasZIndex || m_ZIndexAuto));
    }

    tString tFormatCssExtension::RootKey(tFormatRoot* sFormatRoot) {
        tStringStream wStream;

        // MinWith Max width
        if (!m_MinWidth.IsNone()) wStream << "mnw" << m_MinWidth;
        if (!m_MaxWidth.IsNone()) wStream << "mxw" << m_MaxWidth;
        if (!m_MinHeight.IsNone()) wStream << "mnh" << m_MinHeight;
        if (!m_MaxHeight.IsNone()) wStream << "mxh" << m_MaxHeight;
    
        
        if (m_Cursor != tCursorCss::NotSet) wStream << "cu" << tInt(m_Cursor);
        if (m_HasZIndex && !m_ZIndexAuto) wStream << "zi" << m_ZIndex;
        m_Layout.Key(wStream);
        if (!m_AccentColor.NotUse()) wStream << "ac" << m_AccentColor.Key();
        if (!m_AccentOff.NotUse()) wStream << "ao" << m_AccentOff.Key();
        
        // Shadow
        if (m_Shadow != 0) wStream << "bs" << m_Shadow;

        return(wStream.str());

    }

    tString tFormatCssExtension::Str(tFormatRoot* sFormatRoot,tBool sReturn) {
        tStringStream wStream;
        tStringStream wStreamReturn;
        wStreamReturn << ";";
        if (sReturn) wStreamReturn << endl;
        
        tBool wOk = false;
        if (!m_MinWidth.IsNone()) {
            if (wOk) wStream << wStreamReturn.str();
            wOk = true;
            wStream << "min-width:" << m_MinWidth;
        }
        if (!m_MaxWidth.IsNone()) {
            if (wOk) wStream << wStreamReturn.str();
            wOk = true;
            wStream << "max-width:" << m_MaxWidth;
        }
        if (!m_MinHeight.IsNone()) {
            if (wOk) wStream << wStreamReturn.str();
            wOk = true;
            wStream << "min-height:" << m_MinHeight;
        }
        if (!m_MaxHeight.IsNone()) {
            if (wOk) wStream << wStreamReturn.str();
            wOk = true;
            wStream << "max-height:" << m_MaxHeight;
        }
        if (m_Cursor != tCursorCss::NotSet) {
            if (wOk) wStream << wStreamReturn.str();
            wOk = true;
            wStream << "cursor:" << CursorCssName(m_Cursor);
        }
        if (m_HasZIndex) {
            if (wOk) wStream << wStreamReturn.str();
            wOk = true;
            wStream << "z-index:";
            if (m_ZIndexAuto) wStream << "auto";
            else wStream << m_ZIndex;
        }
        if (!m_AccentColor.NotUse()) {
            if (wOk) wStream << wStreamReturn.str();
            wOk = true;
            wStream << "accent-color:" << m_AccentColor.StrKey();
        }
        if (!m_AccentOff.NotUse()) {
            if (wOk) wStream << wStreamReturn.str();
            wOk = true;
            wStream << "accent-off:" << m_AccentOff.StrKey();
        }
        
        // Shadow
        tShadowCss* wShadow = sFormatRoot->Shadow(m_Shadow);
        if (wShadow != nullptr) {
            if (wOk) wStream << wStreamReturn.str();
            wOk = true;
            wStream << wShadow->Str();
        }
        
        m_Layout.StrCss(wStream, wOk, wStreamReturn.str());
        
        return(wStream.str());
    }

    void tFormatCssExtension::Json(Writer<StringBuffer>* sWriter, tFormatRoot* sFormatRoot) {
        if (!m_MinWidth.IsNone()) { sWriter->Key("mnw"); m_MinWidth.Json(sWriter); }
        if (!m_MaxWidth.IsNone()) { sWriter->Key("mxw"); m_MaxWidth.Json(sWriter); }
        if (!m_MinHeight.IsNone()) { sWriter->Key("mnh"); m_MinHeight.Json(sWriter); }
        if (!m_MaxHeight.IsNone()) { sWriter->Key("mxh"); m_MaxHeight.Json(sWriter); }
        if (m_Cursor != tCursorCss::NotSet) { sWriter->Key("cu"); sWriter->Int(tInt(m_Cursor)); }
        if (m_HasZIndex && !m_ZIndexAuto) { sWriter->Key("zi"); sWriter->Int(m_ZIndex); }
        if (m_HasZIndex && m_ZIndexAuto) { sWriter->Key("zi"); sWriter->String("auto"); }
        if (!m_Layout.IsEmpty()) { sWriter->Key("ly"); m_Layout.Json(sWriter); }
        if (!m_AccentColor.NotUse()) { sWriter->Key("ac"); m_AccentColor.Json(sWriter); }
        if (!m_AccentOff.NotUse()) { sWriter->Key("ao"); m_AccentOff.Json(sWriter); }
        if (m_Shadow != 0) { sWriter->Key("sha"); sFormatRoot->Shadow(m_Shadow)->Json(sWriter); }
    }

    void tFormatCssExtension::Json(const rapidjson::Value& sValue, tFormatRoot* sFormatRoot) {
        if (sValue.HasMember("mnw")) { m_MinWidth.Json(sValue["mnw"]); }
        if (sValue.HasMember("mxw")) { m_MaxWidth.Json(sValue["mxw"]); }
        if (sValue.HasMember("mnh")) { m_MinHeight.Json(sValue["mnh"]); }
        if (sValue.HasMember("mxh")) { m_MaxHeight.Json(sValue["mxh"]); }
        if (sValue.HasMember("cu") && sValue["cu"].IsInt()) { m_Cursor = tCursorCss(sValue["cu"].GetInt()); }
        if (sValue.HasMember("zi") && sValue["zi"].IsInt()) { m_HasZIndex = true; m_ZIndexAuto = false; m_ZIndex = sValue["zi"].GetInt(); }
        if (sValue.HasMember("zi") && sValue["zi"].IsString()) { m_HasZIndex = true; m_ZIndexAuto = true; m_ZIndex = 0; }
        if (sValue.HasMember("ly") && sValue["ly"].IsObject()) { m_Layout.Json(sValue["ly"]); }
        if (sValue.HasMember("ac")) { m_AccentColor.Json(sValue["ac"]); }
        if (sValue.HasMember("ao")) { m_AccentOff.Json(sValue["ao"]); }
        if (sValue.HasMember("sha")) {
            tShadowCss wShadow;
            wShadow.Json(sValue["sha"]);
            sFormatRoot->Shadow(wShadow);
        }
    }

    // SkAllocatorFormatCss ===================================================
    tFormatCss::tFormatCss() : tFormatShare(),
        m_Width(tUnitCss(0, tUnitMetrics::none)),
        m_Height(tUnitCss(0, tUnitMetrics::none)),
        m_Margin(0),
        m_Padding(0),
        m_Color(),
        m_BackgroundColor(),
        m_BorderRect(0),
        m_Font(0),
        m_Text(0),
        m_FormatExtension(0),
        m_CountCell(0)
    #ifdef checkfo
        ,m_CountCellCheck(0),
        m_FormatCell(false)
    #endif
    {}


    tFormatCss::tFormatCss(tFormatCss& sFormatCss) : tFormatShare(),
        m_Width(sFormatCss.m_Width),
        m_Height(sFormatCss.m_Height),
        m_Margin(sFormatCss.m_Margin),
        m_Padding(sFormatCss.m_Padding),
        m_Color(sFormatCss.m_Color),
        m_BackgroundColor(sFormatCss.m_BackgroundColor),
        m_BorderRect(sFormatCss.m_BorderRect),
        m_Font(sFormatCss.m_Font),
        m_Text(sFormatCss.m_Text),
        m_FormatExtension(0),
        m_CountCell(0)
    #ifdef checkfo
        ,m_CountCellCheck(0),
        m_FormatCell(false)
    #endif
    {
        CopyExtension(sFormatCss);
    }

    tFormatCss::~tFormatCss() {
        if (m_FormatExtension == 0) {
            return;
        }
        tFormatRoot* wRoot = tFormatRoot::m_StaticFormatRoot;
        // The extension pool is destroyed before the format pool. Once the root is closing, drop the ref only.
        if (wRoot == nullptr || !wRoot->Alive()) {
            m_FormatExtension = 0;
            return;
        }
        wRoot->DeleteFormatExtension(m_FormatExtension);
        m_FormatExtension = 0;
    }

    void tFormatCss::CopyExtension(const tFormatCss& sSource) {
        if (sSource.m_FormatExtension == 0) {
            return;
        }
        tFormatCssExtension* wSource = tFormatRoot::Instance()->FormatExtension(sSource.m_FormatExtension);
        if (wSource == nullptr) {
            return;
        }
        AllocExtension();
        tFormatCssExtension* wDest = FormatExtension();
        wDest->m_Layout = wSource->m_Layout;
        wDest->m_MinWidth = wSource->m_MinWidth;
        wDest->m_MaxWidth = wSource->m_MaxWidth;
        wDest->m_MinHeight = wSource->m_MinHeight;
        wDest->m_MaxHeight = wSource->m_MaxHeight;
        wDest->m_Shadow = wSource->m_Shadow;
        wDest->m_AccentColor = wSource->m_AccentColor;
        wDest->m_AccentOff = wSource->m_AccentOff;
        wDest->m_Cursor = wSource->m_Cursor;
        wDest->m_HasZIndex = wSource->m_HasZIndex;
        wDest->m_ZIndexAuto = wSource->m_ZIndexAuto;
        wDest->m_ZIndex = wSource->m_ZIndex;
    }

    void tFormatCss::Clear() {
        tFormatShare::Clear();
        ClearComponent();
    #ifdef checkfo
        m_CountCellCheck=0,
        m_FormatCell=false;
    #endif
    }

    void tFormatCss::ClearComponent() {
        m_Color.NotUse(true);
        m_BackgroundColor.NotUse(true);
      
        m_Width = tUnitCss(0, tUnitMetrics::none);
        m_Height = tUnitCss(0, tUnitMetrics::none);
      
        m_Padding = 0;
        m_Margin = 0;
        m_BorderRect = 0;
     
        m_Font = 0;
        m_Text = 0;
        if (m_FormatExtension!=0) {
            tFormatRoot::Instance()->DeleteFormatExtension(m_FormatExtension);
            m_FormatExtension = 0;
        }
        
        //m_CountCell = 0;
    }

    void tFormatCss::AllocExtension() {
        if (m_FormatExtension==0) {
            tFormatCssExtension* wFormatCssExtension = nullptr;
            tie(m_FormatExtension, wFormatCssExtension) = tFormatRoot::Instance()->AllocFormatExtension();
        }
    }
    
    tFormatCssExtension* tFormatCss::FormatExtension() {
        if (m_FormatExtension!=0) {
            return(tFormatRoot::Instance()->FormatExtension(m_FormatExtension));
        }
        return(nullptr);
    }

    const tFormatCssExtension* tFormatCss::FormatExtension() const {
        if (m_FormatExtension!=0) {
            return(tFormatRoot::Instance()->FormatExtension(m_FormatExtension));
        }
        return(nullptr);
    }
    

    tBool tFormatCss::IsEmpty() {
        // m_FormatExtension is a ref into tFormatRoot. 0 means no extension.
        auto wExtensionEmpty = [this]() -> tBool {
            const tFormatCssExtension* wExtension = FormatExtension();
            if (wExtension == nullptr) {
                return(true);
            }
            return(wExtension->IsEmpty());
        };
        return ((m_Color.NotUse()==true) &&
                (m_Width.IsNone()) &&
                (m_Height.IsNone()) &&
                (m_Padding== 0) &&
                (m_Margin == 0) &&
                (m_BorderRect == 0) &&
                (m_Font == 0) &&
                (m_Text == 0) &&
                wExtensionEmpty());
    }

    void tFormatCss::IncCell() { m_CountCell++; }

    void tFormatCss::DecCell() {
        assert(m_CountCell>0);
        m_CountCell--;
    }

    tInt tFormatCss::Cell() { return(m_CountCell); }
    
	void tFormatCss::Width(tUnitCss sWidth) { m_Width = sWidth; }
	tUnitCss tFormatCss::Width() { return(m_Width); }

	void tFormatCss::Height(tUnitCss sHeight) { m_Height = sHeight; }
	tUnitCss tFormatCss::Height() { return(m_Height); }

	void tFormatCss::MinWidth(tUnitCss sWidth) { AllocExtension(); FormatExtension()->m_MinWidth = sWidth; }
	tUnitCss tFormatCss::MinWidth() { 
        if (m_FormatExtension==0) {
            return(tUnitCss(0, tUnitMetrics::none));
        }
        return(FormatExtension()->m_MinWidth);
    }

	void tFormatCss::MaxWidth(tUnitCss sWidth) { AllocExtension(); FormatExtension()->m_MaxWidth = sWidth; }
	tUnitCss tFormatCss::MaxWidth() { 
        if (m_FormatExtension==0) {
            return(tUnitCss(0, tUnitMetrics::none));
        }
        return(FormatExtension()->m_MaxWidth);
    }

	void tFormatCss::MinHeight(tUnitCss sHeight) { AllocExtension(); FormatExtension()->m_MinHeight = sHeight; }
	tUnitCss tFormatCss::MinHeight() { 
        if (m_FormatExtension==0) {
            return(tUnitCss(0, tUnitMetrics::none));
        }
        return(FormatExtension()->m_MinHeight);
    }

	void tFormatCss::MaxHeight(tUnitCss sHeight) { AllocExtension(); FormatExtension()->m_MaxHeight = sHeight; }
	tUnitCss tFormatCss::MaxHeight() { 
        if (m_FormatExtension==0) {
            return(tUnitCss(0, tUnitMetrics::none));
        }
        return(FormatExtension()->m_MaxHeight);
    }
	void tFormatCss::CursorCss(tCursorCss sCursor) { AllocExtension(); FormatExtension()->m_Cursor = sCursor; }

    tCursorCss tFormatCss::CursorCss() {
        if (m_FormatExtension==0) {
            return(tCursorCss::NotSet);
        }
        return(FormatExtension()->m_Cursor);
    }

	void tFormatCss::ZIndex(tInt sZIndex) {
        AllocExtension();
        FormatExtension()->m_HasZIndex = true;
        FormatExtension()->m_ZIndexAuto = false;
        FormatExtension()->m_ZIndex = sZIndex;
    }
	void tFormatCss::ZIndexAuto() {
        AllocExtension();
        FormatExtension()->m_HasZIndex = true;
        FormatExtension()->m_ZIndexAuto = true;
        FormatExtension()->m_ZIndex = 0;
    }
	tBool tFormatCss::HasZIndex() {
        if (m_FormatExtension == 0) {
            return(false);
        }
        return(FormatExtension()->m_HasZIndex);
    }
	tBool tFormatCss::IsZIndexAuto() {
        if (m_FormatExtension == 0) {
            return(false);
        }
        return(FormatExtension()->m_ZIndexAuto);
    }
	tInt tFormatCss::ZIndex() {
        if ((m_FormatExtension == 0) || !FormatExtension()->m_HasZIndex || FormatExtension()->m_ZIndexAuto) {
            return(0);
        }
        return(FormatExtension()->m_ZIndex);
    }

	tLayoutCss& tFormatCss::LayoutCss() {
        // Callers write through the reference, so the layout has to live in the pool.
        AllocExtension();
        return(FormatExtension()->m_Layout);
    }

    const tLayoutCss& tFormatCss::LayoutCss() const {
        const tFormatCssExtension* wExtension = FormatExtension();
        if (wExtension == nullptr) {
            static const tLayoutCss sEmpty;
            return(sEmpty);
        }
        return(wExtension->m_Layout);
    }

    tString tFormatCss::RootKey(tFormatRoot* sFormatRoot) {
        tStringStream wStream;

        // Size
        if (!m_Width.IsNone()) wStream << "w" << m_Width;
        if (!m_Height.IsNone()) wStream << "h" << m_Height;
    
        // Color
		if (!m_Color.NotUse())	wStream << "c" << m_Color.Key();
		
		// BackgroundColor
		if (!m_BackgroundColor.NotUse()) wStream << "bc" << m_BackgroundColor.Key();
        
		
		// Margin
		if (m_Margin != 0) wStream << "m" << m_Margin;
		// Padding
		if (m_Padding != 0) wStream << "p" << m_Padding;

		// Font
		if (m_Font != 0) wStream << "f" << m_Font;
		// Text
		if (m_Text != 0) wStream << "t" << m_Text;

		// BorderRect
		if (m_BorderRect != 0) wStream << "b" << m_BorderRect;
        
        if (m_FormatExtension!=0) {
            wStream << FormatExtension()->RootKey(sFormatRoot);
        }

		return(wStream.str());
	};

	
	tString tFormatCss::Str(tFormatRoot* sFormatRoot,tBool sReturn) {
		tStringStream  wStream;
        tStringStream wStreamReturn;
        wStreamReturn << ";";
        if (sReturn) wStreamReturn << endl;
        
		tBool wOk = false;
		// Width
		if (!m_Width.IsNone()) {
			wOk = true;
			wStream << "width:" << m_Width;
		}
		// Height
		if (!m_Height.IsNone()) {
			if (wOk) wStream << wStreamReturn.str();
			wOk = true;
			wStream << "height:" << m_Height;
		}
	
		// Color
		if (!m_Color.NotUse()) {
            if (wOk) wStream << wStreamReturn.str();
			wOk = true;
			wStream << "color:" << m_Color.StrKey();
		}
		// BackgroundColor
		if (!m_BackgroundColor.NotUse()) {
            if (wOk) wStream << wStreamReturn.str();
			wOk = true;
			wStream << "background-color:" << m_BackgroundColor.StrKey();
		}
	

		// Margin
		tUnitRectCss* wMargin = sFormatRoot->Margin(m_Margin);
		if (wMargin != nullptr) {
            if (wOk) wStream << wStreamReturn.str();
			wOk = true;
			wStream << wMargin->Str("margin",sReturn);
		}

		// Padding
		tUnitRectCss* wPadding = sFormatRoot->Padding(m_Padding);
		if (wPadding != nullptr) {
            if (wOk) wStream << wStreamReturn.str();
			wOk = true;
			wStream << wPadding->Str("padding",sReturn);
		}


		// Font
		SkFormat::tFontCss* wFont = sFormatRoot->Font(m_Font);
		if (wFont != nullptr) {
            if (wOk) wStream << wStreamReturn.str();
			wOk = true;
			wStream << wFont->Str(sReturn);
		}

		// Text
		SkFormat::tTextCss* wText = sFormatRoot->Text(m_Text);
		if (wText != nullptr) {
            if (wOk) wStream << wStreamReturn.str();
            wOk = true;
            wStream << wText->Str(sReturn);
		}

		// BorderRect
		tBorderRectCss* wBorderRect = sFormatRoot->BorderRect(m_BorderRect);
		if (wBorderRect != nullptr) {
            if (wOk) wStream << wStreamReturn.str();
			wStream << wBorderRect->Str(sReturn);
            wOk=true;
        }
        if (wOk) wStream << wStreamReturn.str();

		return(wStream.str());
	}

	tColorCss& tFormatCss::Color() { return(m_Color); }

	tColorCss& tFormatCss::BackgroundColor() { return(m_BackgroundColor); }

	tColorCss& tFormatCss::AccentColor() {
        // Callers write through the reference, so the color has to live in the pool.
        AllocExtension();
        return(FormatExtension()->m_AccentColor);
    }
    const tColorCss& tFormatCss::AccentColor() const {
        const tFormatCssExtension* wExtension = FormatExtension();
        if (wExtension == nullptr) {
            static const tColorCss sEmpty;
            return(sEmpty);
        }
        return(wExtension->m_AccentColor);
    }
	tColorCss& tFormatCss::AccentOff() {
        AllocExtension();
        return(FormatExtension()->m_AccentOff);
    }
    const tColorCss& tFormatCss::AccentOff() const {
        const tFormatCssExtension* wExtension = FormatExtension();
        if (wExtension == nullptr) {
            static const tColorCss sEmpty;
            return(sEmpty);
        }
        return(wExtension->m_AccentOff);
    }

	void tFormatCss::Margin(tFormatRef sMarginRef) { m_Margin = sMarginRef; }
	tFormatRef tFormatCss::Margin() { return(m_Margin); }
	tUnitRectCss* tFormatCss::Margin(tFormatRoot* sFormatRoot) { 
		if (m_Margin != 0) return(sFormatRoot->Margin(m_Margin));
		return(nullptr);
	}

	void tFormatCss::Padding(tFormatRef sPaddingRef) { m_Padding = sPaddingRef; }
	tFormatRef tFormatCss::Padding() { return(m_Padding); }
	tUnitRectCss* tFormatCss::Padding(tFormatRoot* sFormatRoot) {
		if (m_Padding != 0) return(sFormatRoot->Padding(m_Padding));
		return(nullptr);
	}

	void tFormatCss::Shadow(tFormatRef sShadowRef) { AllocExtension(); FormatExtension()->m_Shadow = sShadowRef; }
	tFormatRef tFormatCss::Shadow() {
        tFormatCssExtension* wExtension = FormatExtension();
        if (wExtension == nullptr) {
            return(0);
        }
        return(wExtension->m_Shadow);
    }
	tShadowCss* tFormatCss::Shadow(tFormatRoot* sFormatRoot) {
		tFormatRef wShadow = Shadow();
		if (wShadow != 0) return(sFormatRoot->Shadow(wShadow));
		return(nullptr);
	}

	void tFormatCss::Font(tFormatRef sFontRef) { m_Font = sFontRef; }
	tFormatRef tFormatCss::Font() { return(m_Font); }
	tFontCss* tFormatCss::Font(tFormatRoot* sFormatRoot) {
		if (m_Font != 0) return(sFormatRoot->Font(m_Font));
		return(nullptr);
	}


	void tFormatCss::Text(tFormatRef sTextRef) { m_Text = sTextRef; }
	tFormatRef tFormatCss::Text() { return(m_Text); }
	tTextCss* tFormatCss::Text(tFormatRoot* sFormatRoot) {
		if (m_Text != 0) return(sFormatRoot->Text(m_Text));
		return(nullptr);
	}

	void tFormatCss::BorderRect(tFormatRef sBorderRectRef) { m_BorderRect = sBorderRectRef; }
	tFormatRef tFormatCss::BorderRect() { return(m_BorderRect); }
	tBorderRectCss* tFormatCss::BorderRect(tFormatRoot* sFormatRoot) {
		if (m_BorderRect != 0) return(sFormatRoot->BorderRect(m_BorderRect));
		return(nullptr);
	}

	void tFormatCss::Json(Writer<StringBuffer>* sWriter, tFormatRoot* sFormatRoot) {
		sWriter->StartObject();
		if (!m_Width.IsNone()) { sWriter->Key("w"); m_Width.Json(sWriter); }
		if (!m_Height.IsNone()) { sWriter->Key("h"); m_Height.Json(sWriter); }
		if (m_FormatExtension != 0) {
			FormatExtension()->Json(sWriter, sFormatRoot);
		}

		if (!m_Color.NotUse()) { sWriter->Key("c"); m_Color.Json(sWriter); }
		if (!m_BackgroundColor.NotUse()) { sWriter->Key("bc"); m_BackgroundColor.Json(sWriter); }
		if (m_Margin != 0) { sWriter->Key("m"); sFormatRoot->Margin(m_Margin)->Json(sWriter); }
		if (m_Padding != 0) { sWriter->Key("p"); sFormatRoot->Padding(m_Padding)->Json(sWriter); }

		if (m_Font != 0) { sWriter->Key("f"); sFormatRoot->Font(m_Font)->Json(sWriter); };
		if (m_Text != 0) { sWriter->Key("t"); sFormatRoot->Text(m_Text)->Json(sWriter); };

		if (m_BorderRect != 0) { sWriter->Key("br"); sFormatRoot->BorderRect(m_BorderRect)->Json(sWriter); }
		sWriter->EndObject();
	}

	void tFormatCss::Json(const rapidjson::Value& sValue, tFormatRoot* sFormatRoot) {
		if (sValue.HasMember("w")) { m_Width.Json(sValue["w"]); }
		if (sValue.HasMember("h")) { m_Height.Json(sValue["h"]); }
		if (sValue.HasMember("mnw") || sValue.HasMember("mxw") || sValue.HasMember("mnh") || sValue.HasMember("mxh")
			|| sValue.HasMember("cu") || sValue.HasMember("zi") || sValue.HasMember("ly") || sValue.HasMember("ac") || sValue.HasMember("ao")
			|| sValue.HasMember("sha")) {
			AllocExtension();
			FormatExtension()->Json(sValue, sFormatRoot);
		}

		if (sValue.HasMember("c")) { m_Color.Json(sValue["c"]); }
		if (sValue.HasMember("bc")) { m_BackgroundColor.Json(sValue["bc"]); }
		if (sValue.HasMember("m")) { tUnitRectCss wMargin; wMargin.Json(sValue["m"]);	sFormatRoot->Margin(wMargin); }
		if (sValue.HasMember("p")) { tUnitRectCss wPadding; wPadding.Json(sValue["p"]);	sFormatRoot->Padding(wPadding); }

		if (sValue.HasMember("f")) { tFontCss wFont; wFont.Json(sValue["f"]);	sFormatRoot->Font(wFont); }
		if (sValue.HasMember("t")) { tTextCss wText; wText.Json(sValue["t"]);	sFormatRoot->Text(wText); }

		if (sValue.HasMember("br")) { tBorderRectCss wBorderRect; wBorderRect.Json(sValue["br"]);	sFormatRoot->BorderRect(wBorderRect); }
	}

	tFormatCss& tFormatCss::operator=(const tFormatCss& sFormatCss) {
		assert(this != &sFormatCss);
		m_Width = sFormatCss.m_Width;
		m_Height = sFormatCss.m_Height;

		m_Color = sFormatCss.m_Color;
		m_BackgroundColor = sFormatCss.m_BackgroundColor;

		m_Padding = sFormatCss.m_Padding;
		m_Margin = sFormatCss.m_Margin;

		m_Font = sFormatCss.m_Font;
		m_Text = sFormatCss.m_Text;

		m_BorderRect = sFormatCss.m_BorderRect;
		if (m_FormatExtension != 0) {
			tFormatRoot::Instance()->DeleteFormatExtension(m_FormatExtension);
			m_FormatExtension = 0;
		}
		CopyExtension(sFormatCss);
		return(*this);
	}

    tFormatRef tFormatCss::CountCell() {
        return(m_CountCell);
    }

	tString tFormatCss::Debug(tFormatRoot* sFormatRoot) {
		tStringStream wStream;
		wStream << "[";
		// Width
		if (!m_Width.IsNone()) {
			wStream << "w:" << m_Width << " ";;
		}

		//Height
		if (!m_Height.IsNone()) {
			wStream << "h:" << m_Height << " ";;
		}
		if (m_FormatExtension != 0) {
			tFormatCssExtension* wExtension = FormatExtension();
			if (!wExtension->m_MinWidth.IsNone()) {
				wStream << "mnw:" << wExtension->m_MinWidth << " ";;
			}
			if (!wExtension->m_MaxWidth.IsNone()) {
				wStream << "mxw:" << wExtension->m_MaxWidth << " ";;
			}
			if (!wExtension->m_MinHeight.IsNone()) {
				wStream << "mnh:" << wExtension->m_MinHeight << " ";;
			}
			if (!wExtension->m_MaxHeight.IsNone()) {
				wStream << "mxh:" << wExtension->m_MaxHeight << " ";;
			}
			if (wExtension->m_Cursor != tCursorCss::NotSet) {
				wStream << "cu:" << CursorCssName(wExtension->m_Cursor) << " ";
			}
			if (wExtension->m_HasZIndex) {
				if (wExtension->m_ZIndexAuto) wStream << "zi:auto ";
				else wStream << "zi:" << wExtension->m_ZIndex << " ";
			}
			wExtension->m_Layout.Str(wStream);
		}

		// Color
		if (!m_Color.NotUse()) {
			wStream << "c:" << m_Color.StrKey() << " o:" << m_Color.Opacity() << " ";
		}
		if (!m_BackgroundColor.NotUse()) {
			wStream << "bc:" << m_BackgroundColor.StrKey() << " o:" << m_Color.Opacity() << " ";
		}
		if (m_FormatExtension != 0) {
			tFormatCssExtension* wExtension = FormatExtension();
			if (!wExtension->m_AccentColor.NotUse()) {
				wStream << "ac:" << wExtension->m_AccentColor.StrKey() << " ";
			}
			if (!wExtension->m_AccentOff.NotUse()) {
				wStream << "ao:" << wExtension->m_AccentOff.StrKey() << " ";
			}
		}
		// Margin
		tUnitRectCss* wMargin = sFormatRoot->Margin(m_Margin);
		if (wMargin != nullptr) {
			wStream << "m:" << wMargin->Key() <<  " Nb: "<< wMargin->Count() << " Ref:" << m_Margin << " ";
		}

		// Padding
		tUnitRectCss* wPadding = sFormatRoot->Padding(m_Padding);
		if (wPadding != nullptr) {
			wStream << "p:" << wPadding->Key() << " Nb: " << wPadding->Count() << " Ref:" << m_Padding << " ";
		}

		// Shadow
		tShadowCss* wShadow = Shadow(sFormatRoot);
		if (wShadow != nullptr) {
			wStream << "bs:" << wShadow->Key() << " Nb: " << wShadow->Count() << " Ref:" << Shadow() << " ";
		}

		// Font
		SkFormat::tFontCss* wFont = sFormatRoot->Font(m_Font);
		if (wFont != nullptr) {
			wStream <<  "f:" << wFont->Key() <<  " Nb: " << wFont->Count() << " Ref:" << m_Font << " ";
		}

		// Text
		SkFormat::tTextCss* wText = sFormatRoot->Text(m_Text);
		if (wText != nullptr) {
			wStream << "t:" << wText->Key() << " Nb: " << wText->Count() << " Ref:" << m_Text << " ";
		}

		// BorderRect
		tBorderRectCss* wBorderRect = sFormatRoot->BorderRect(m_BorderRect);
		if (wBorderRect != nullptr) {
			wStream << "b:" << wBorderRect->Key() << " Nb: " << wBorderRect->Count() << " Ref:" << m_BorderRect << " ";
		}

		wStream << "]";
        wStream << " Real " << m_CountCell;
#ifdef checkfo
        wStream << " Check " << m_CountCellCheck;
#endif
        
		return(wStream.str());
	};

#ifdef checkfo
    void tFormatCss::FormatCell(tBool sFormatCell) {
        m_FormatCell=sFormatCell;
    }

    tBool tFormatCss::FormatCell() { return(m_FormatCell); }

    void tFormatCss::ResetCellCheck() {
        m_CountCellCheck=0;
    }

    void tFormatCss::IncCountCellCheck() {
        m_CountCellCheck++;
    }

	void tFormatCss::ResetCheck(tFormatRoot* sFormatRoot) {
		// Margin
		tUnitRectCss* wMargin = sFormatRoot->Margin(m_Margin);
		if (wMargin != nullptr) {
			wMargin->ResetCheck();
		}

		// Padding
		tUnitRectCss* wPadding = sFormatRoot->Padding(m_Padding);
		if (wPadding != nullptr) {
			wPadding->ResetCheck();
		}

		// Shadow
		tShadowCss* wShadow = Shadow(sFormatRoot);
		if (wShadow != nullptr) {
			wShadow->ResetCheck();
		}

		// Font
		SkFormat::tFontCss* wFont = sFormatRoot->Font(m_Font);
		if (wFont != nullptr) {
			wFont->ResetCheck();
		}

		// Text
		SkFormat::tTextCss* wText = sFormatRoot->Text(m_Text);
		if (wText != nullptr) {
			wText->ResetCheck();
		}

		// BorderRect
		tBorderRectCss* wBorderRect = sFormatRoot->BorderRect(m_BorderRect);
		if (wBorderRect != nullptr) {
			wBorderRect->ResetCheck();
		}
	}

	void tFormatCss::IncCheck(tFormatRoot* sFormatRoot) {
		// Margin
		tUnitRectCss* wMargin = sFormatRoot->Margin(m_Margin);
		if (wMargin != nullptr) {
			wMargin->IncCheck();
		}

		// Padding
		tUnitRectCss* wPadding = sFormatRoot->Padding(m_Padding);
		if (wPadding != nullptr) {
			wPadding->IncCheck();
		}

		// Shadow
		tShadowCss* wShadow = Shadow(sFormatRoot);
		if (wShadow != nullptr) {
			wShadow->IncCheck();
		}

		// Font
		SkFormat::tFontCss* wFont = sFormatRoot->Font(m_Font);
		if (wFont != nullptr) {
			wFont->IncCheck();
		}

		// Text
		SkFormat::tTextCss* wText = sFormatRoot->Text(m_Text);
		if (wText != nullptr) {
			wText->IncCheck();
		}

		// BorderRect
		tBorderRectCss* wBorderRect = sFormatRoot->BorderRect(m_BorderRect);
		if (wBorderRect != nullptr) {
			wBorderRect->IncCheck();
		}
	}

    void tFormatCss::CheckCell(tFormatRoot* sFormatRoot) {
        if (m_CountCell!=m_CountCellCheck ) {
            cerr << "Error " << Str(sFormatRoot)  << "Real:" <<  m_CountCell << "== Check:" << m_CountCellCheck << endl;
        }
        //assert(m_CountCell==m_CountCellCheck);
    }

	void tFormatCss::Check(tFormatRoot* sFormatRoot) {
		// Margin
		tUnitRectCss* wMargin = sFormatRoot->Margin(m_Margin);
		if (wMargin != nullptr) {
			wMargin->Check();
		}

		// Padding
		tUnitRectCss* wPadding = sFormatRoot->Padding(m_Padding);
		if (wPadding != nullptr) {
			wPadding->Check();
		}

		// Shadow
		tShadowCss* wShadow = Shadow(sFormatRoot);
		if (wShadow != nullptr) {
			wShadow->Check();
		}

		// Font
		SkFormat::tFontCss* wFont = sFormatRoot->Font(m_Font);
		if (wFont != nullptr) {
			wFont->Check();
		}

		// Text
		SkFormat::tTextCss* wText = sFormatRoot->Text(m_Text);
		if (wText != nullptr) {
			wText->Check();
		}

		// BorderRect
		tBorderRectCss* wBorderRect = sFormatRoot->BorderRect(m_BorderRect);
		if (wBorderRect != nullptr) {
			wBorderRect->Check();
		}
	}
#endif // checkfo

    ///!  FormatMergeCss for merge FormatCss i n memory before apply ==============================
    tFormatMergeCss::tFormatMergeCss() :  tClass(),
    m_Width(tUnitCss(0, tUnitMetrics::none)),
    m_Height(tUnitCss(0, tUnitMetrics::none)),
    m_MinWidth(tUnitCss(0, tUnitMetrics::none)),
    m_MaxWidth(tUnitCss(0, tUnitMetrics::none)),
    m_MinHeight(tUnitCss(0, tUnitMetrics::none)),
    m_MaxHeight(tUnitCss(0, tUnitMetrics::none)),
    m_Margin(),
    m_Padding(),
    m_Shadow(),
    m_Color(),
    m_BackgroundColor(),
    m_AccentColor(),
    m_AccentOff(),
    m_BorderRect(),
    m_Font(),
    m_Text(),
    m_Cursor(tCursorCss::NotSet),
    m_HasZIndex(false),
    m_ZIndexAuto(false),
    m_ZIndex(0),
    m_Layout()
    {}

    void tFormatMergeCss::Clear() {
        m_Width=tUnitCss(0,tUnitMetrics::none);
        m_Height=tUnitCss(0,tUnitMetrics::none);
        m_MinWidth=tUnitCss(0,tUnitMetrics::none);
        m_MaxWidth=tUnitCss(0,tUnitMetrics::none);
        m_MinHeight=tUnitCss(0,tUnitMetrics::none);
        m_MaxHeight=tUnitCss(0,tUnitMetrics::none);
        m_Margin.Clear();
        m_Padding.Clear();
        m_Shadow.Clear();
        m_Color.NotUse(true);
        m_BackgroundColor.NotUse(true);
        m_AccentColor.NotUse(true);
        m_AccentOff.NotUse(true);
        m_BorderRect.Clear();
        m_Font.Clear();
        m_Text.Clear();
        m_Cursor = tCursorCss::NotSet;
        m_HasZIndex = false;
        m_ZIndexAuto = false;
        m_ZIndex = 0;
        m_Layout.Clear();
    }

    tString tFormatMergeCss::tFormatMergeCss::Str(tBool sReturn) {
        tStringStream  wStream;
        tStringStream wStreamReturn;
        wStreamReturn << ";";
        if (sReturn) wStreamReturn << endl;
        
        tBool wOk = false;
        // Width
        if (!m_Width.IsNone()) {
            wOk = true;
            wStream << "width:" << m_Width;
        }
        // Height
        if (!m_Height.IsNone()) {
            if (wOk) wStream << wStreamReturn.str();
            wOk = true;
            wStream << "height:" << m_Height;
        }
        if (!m_MinWidth.IsNone()) {
            if (wOk) wStream << wStreamReturn.str();
            wOk = true;
            wStream << "min-width:" << m_MinWidth;
        }
        if (!m_MaxWidth.IsNone()) {
            if (wOk) wStream << wStreamReturn.str();
            wOk = true;
            wStream << "max-width:" << m_MaxWidth;
        }
        if (!m_MinHeight.IsNone()) {
            if (wOk) wStream << wStreamReturn.str();
            wOk = true;
            wStream << "min-height:" << m_MinHeight;
        }
        if (!m_MaxHeight.IsNone()) {
            if (wOk) wStream << wStreamReturn.str();
            wOk = true;
            wStream << "max-height:" << m_MaxHeight;
        }
        if (m_Cursor != tCursorCss::NotSet) {
            if (wOk) wStream << wStreamReturn.str();
            wOk = true;
            wStream << "cursor:" << CursorCssName(m_Cursor);
        }
        if (m_HasZIndex) {
            if (wOk) wStream << wStreamReturn.str();
            wOk = true;
            wStream << "z-index:";
            if (m_ZIndexAuto) wStream << "auto";
            else wStream << m_ZIndex;
        }
        m_Layout.StrCss(wStream, wOk, wStreamReturn.str());

        // Color
        if (!m_Color.NotUse()) {
            if (wOk) wStream << wStreamReturn.str();
            wOk = true;
            wStream << "color:" << m_Color.StrKey();
        }
        // BackgroundColor
        if (!m_BackgroundColor.NotUse()) {
            if (wOk) wStream << wStreamReturn.str();
            wOk = true;
            wStream << "background-color:" << m_BackgroundColor.StrKey();
        }
        if (!m_AccentColor.NotUse()) {
            if (wOk) wStream << wStreamReturn.str();
            wOk = true;
            wStream << "accent-color:" << m_AccentColor.StrKey();
        }
        if (!m_AccentOff.NotUse()) {
            if (wOk) wStream << wStreamReturn.str();
            wOk = true;
            wStream << "accent-off:" << m_AccentOff.StrKey();
        }

        // Margin
        if (!m_Margin.Empty()) {
            if (wOk) wStream << wStreamReturn.str();
            wOk = true;
            wStream << m_Margin.Str("margin",sReturn);
        }

        // Padding
        if (!m_Padding.Empty()) {
            if (wOk) wStream << wStreamReturn.str();
            wOk = true;
            wStream << m_Padding.Str("padding",sReturn);
        }

        // Shadow
        if (!m_Shadow.Empty()) {
            if (wOk) wStream << wStreamReturn.str();
            wOk = true;
            wStream << m_Shadow.Str();
        }

        // Font
        if (!m_Font.Empty()) {
            if (wOk) wStream << wStreamReturn.str();
            wOk = true;
            wStream << m_Font.Str(sReturn);
        }

        // Text
        if (!m_Text.Empty()) {
            if (wOk) wStream << wStreamReturn.str();
            wOk = true;
            wStream << m_Text.Str(sReturn);
        }

        // BorderRect
        if (!m_BorderRect.Empty()) {
            if (wOk) wStream << wStreamReturn.str();
            wStream << m_BorderRect.Str(sReturn);
            wOk=true;
        }
        if (wOk) wStream << wStreamReturn.str();

        return(wStream.str());
        
    }

    tFormatString* tFormatMergeCss::FormatString() { return(m_Text.FormatString()); }
    
    tBorderRectCss*  tFormatMergeCss::BorderRect() { return(&m_BorderRect); }

    void tFormatMergeCss::JsonJavaScriptVariantDisplay(Writer<StringBuffer>* sWriter,tVariant* sVariant,tBool sCss) {
        if (sVariant==nullptr || sVariant->Type()==tVariantType::t_null) {
            return;
        }
        tFormatString wFormatString=*m_Text.FormatString();
        wFormatString.SetDefaultFormat(sVariant);
        tString wF = sVariant->FormatString(&wFormatString);
        sWriter->Key("f_value");
        sWriter->String(wF.c_str());
        if (wFormatString.Money()!=t_UnitMoney::None) {
            sWriter->Key("f_mo");
            sWriter->String(UnitMoneySymbol(wFormatString.Money()).c_str());
        }
    }

    void tFormatMergeCss::JsonJavaScriptStyle(Writer<StringBuffer>* sWriter,tBool sCss) {
        // An auto length has no pixel value: it is written only as CSS text.
        // Width
        if (!m_Width.IsNone() && (sCss || !m_Width.IsAuto())) {
            sWriter->Key("f_w");
            if (sCss) {
                sWriter->String(m_Width.Str().c_str());
            } else {
                sWriter->Int(tInt(m_Width.Pixels()));
            }
        }
        // Height
        if (!m_Height.IsNone() && (sCss || !m_Height.IsAuto())) {
            sWriter->Key("f_h");
            if (sCss) {
                sWriter->String(m_Height.Str().c_str());
            } else {
                sWriter->Int(tInt(m_Height.Pixels()));
            }
        }
        if (!m_MinWidth.IsNone() && (sCss || !m_MinWidth.IsAuto())) {
            sWriter->Key("f_mnw");
            if (sCss) {
                sWriter->String(m_MinWidth.Str().c_str());
            } else {
                sWriter->Int(tInt(m_MinWidth.Pixels()));
            }
        }
        if (!m_MaxWidth.IsNone() && (sCss || !m_MaxWidth.IsAuto())) {
            sWriter->Key("f_mxw");
            if (sCss) {
                sWriter->String(m_MaxWidth.Str().c_str());
            } else {
                sWriter->Int(tInt(m_MaxWidth.Pixels()));
            }
        }
        if (!m_MinHeight.IsNone() && (sCss || !m_MinHeight.IsAuto())) {
            sWriter->Key("f_mnh");
            if (sCss) {
                sWriter->String(m_MinHeight.Str().c_str());
            } else {
                sWriter->Int(tInt(m_MinHeight.Pixels()));
            }
        }
        if (!m_MaxHeight.IsNone() && (sCss || !m_MaxHeight.IsAuto())) {
            sWriter->Key("f_mxh");
            if (sCss) {
                sWriter->String(m_MaxHeight.Str().c_str());
            } else {
                sWriter->Int(tInt(m_MaxHeight.Pixels()));
            }
        }
        if (m_Cursor != tCursorCss::NotSet) {
            sWriter->Key("f_cu");
            sWriter->String(CursorCssName(m_Cursor).c_str());
        }
        if (m_HasZIndex) {
            sWriter->Key("f_zi");
            if (m_ZIndexAuto) sWriter->String("auto");
            else sWriter->Int(m_ZIndex);
        }
        if (!m_Layout.IsEmpty()) {
            sWriter->Key("f_ly");
            m_Layout.Json(sWriter);
        }
        //Color
        if (!m_Color.NotUse()) {
            sWriter->Key("f_c");
            sWriter->String(m_Color.StrKey().c_str());
        }
        if (!m_BackgroundColor.NotUse()) {
            sWriter->Key("f_bc");
            sWriter->String(m_BackgroundColor.StrKey().c_str());
        }
        if (!m_AccentColor.NotUse()) {
            sWriter->Key("f_ac");
            sWriter->String(m_AccentColor.StrKey().c_str());
        }
        if (!m_AccentOff.NotUse()) {
            sWriter->Key("f_ao");
            sWriter->String(m_AccentOff.StrKey().c_str());
        }
        // Css ====================================================================
        if (sCss) {
            if (!m_Margin.Empty()) {
                if (!m_Margin.All().Empty()) { sWriter->Key("f_m"); sWriter->String(m_Margin.All().Str().c_str());  }
                if (!m_Margin.Top().Empty()) { sWriter->Key("f_mt"); sWriter->String(m_Margin.Top().Str().c_str());  }
                if (!m_Margin.Left().Empty()) { sWriter->Key("f_ml"); sWriter->String(m_Margin.Left().Str().c_str());  }
                if (!m_Margin.Bottom().Empty()) { sWriter->Key("f_mb"); sWriter->String(m_Margin.Bottom().Str().c_str());  }
                if (!m_Margin.Right().Empty()) { sWriter->Key("f_mr"); sWriter->String(m_Margin.Right().Str().c_str());  }
            }
            if (!m_Padding.Empty()) {
                if (!m_Padding.All().Empty()) { sWriter->Key("f_p"); sWriter->String(m_Padding.All().Str().c_str());  }
                if (!m_Padding.Top().Empty()) { sWriter->Key("f_pt"); sWriter->String(m_Padding.Top().Str().c_str());  }
                if (!m_Padding.Left().Empty()) { sWriter->Key("f_pl"); sWriter->String(m_Padding.Left().Str().c_str());  }
                if (!m_Padding.Bottom().Empty()) { sWriter->Key("f_pb"); sWriter->String(m_Padding.Bottom().Str().c_str());  }
                if (!m_Padding.Right().Empty()) { sWriter->Key("f_pr"); sWriter->String(m_Padding.Right().Str().c_str());  }
            }
        } else {
        // format for canvas =====================================================
            if (!m_Margin.Empty()) {
                if (!m_Margin.All().Empty()) { sWriter->Key("f_m"); sWriter->Int(tInt(m_Margin.All().Pixels()));  }
                if (!m_Margin.Top().Empty()) { sWriter->Key("f_mt"); sWriter->Int(tInt(m_Margin.Top().Pixels()));  }
                if (!m_Margin.Left().Empty()) { sWriter->Key("f_ml"); sWriter->Int(tInt(m_Margin.Left().Pixels())); }
                if (!m_Margin.Bottom().Empty()) { sWriter->Key("f_mb"); sWriter->Int(tInt(m_Margin.Bottom().Pixels()));  }
                if (!m_Margin.Right().Empty()) { sWriter->Key("f_mr"); sWriter->Int(tInt(m_Margin.Right().Pixels()));  }
            }
            if (!m_Padding.Empty()) {
                if (!m_Padding.All().Empty()) { sWriter->Key("f_p"); sWriter->Int(tInt(m_Padding.All().Pixels()));  }
                if (!m_Padding.Top().Empty()) { sWriter->Key("f_pt"); sWriter->Int(tInt(m_Padding.Top().Pixels()));  }
                if (!m_Padding.Left().Empty()) { sWriter->Key("f_pl"); sWriter->Int(tInt(m_Padding.Left().Pixels()));  }
                if (!m_Padding.Bottom().Empty()) { sWriter->Key("f_pb"); sWriter->Int(tInt(m_Padding.Bottom().Pixels()));  }
                if (!m_Padding.Right().Empty()) { sWriter->Key("f_pr"); sWriter->Int(tInt(m_Padding.Right().Pixels()));  }
            }
        }
        
        // Shadow
        if (!m_Shadow.Empty()) {
                // futur
        }
        // Font
        if (!m_Font.Empty()) {
            if (m_Font.Name()!="") {
                sWriter->Key("f_f_n"); sWriter->String(m_Font.Name().c_str());
            }
            if ((m_Font.Family()!=tFontFamily::notuse) && ((m_Font.Family()!=tFontFamily::none))) {
                sWriter->Key("f_f_f"); sWriter->String(m_Font.FamilyStr().c_str());
            }
            if (!m_Font.Size().Empty()) {
                sWriter->Key("f_f_s"); sWriter->Int(tInt(m_Font.Size().Value()));
            }
            if ((m_Font.Style()!=tFontStyle::notuse) && (m_Font.Style()!=tFontStyle::none)) {
                sWriter->Key("f_st"); sWriter->Int(tInt(m_Font.Style()));
            }
            if ((m_Font.Weight()!=tFontWeight::notuse) && (m_Font.Weight()!=tFontWeight::none)) {
                sWriter->Key("f_we"); sWriter->Int(tInt(m_Font.Weight()));
            }
        }

        // Text ==================================================================
        if (!m_Text.Empty()) {
            if ((m_Text.TextAlign()!= tTextAlign::notuse) && ((m_Text.TextAlign()!= tTextAlign::none))) {
                sWriter->Key("f_ah"); sWriter->Int(tInt(m_Text.TextAlign()));
            }
            if ((m_Text.VerticalTextAlign()!= tVerticalTextAlign::notuse) && (m_Text.VerticalTextAlign()!= tVerticalTextAlign::none)) {
                sWriter->Key("f_av"); sWriter->Int(tInt(m_Text.VerticalTextAlign()));
            }
            if ((m_Text.UnderLine()!=tTextDecorationLine::notuse) && (m_Text.UnderLine()!=tTextDecorationLine::none)) {
                sWriter->Key("f_d_u"); sWriter->Int(1);
            }
            if ((m_Text.OverLine()!=tTextDecorationLine::notuse) && (m_Text.OverLine()!=tTextDecorationLine::none)) {
                sWriter->Key("f_d_o"); sWriter->Int(1);
            }
            if ((m_Text.LineThrough()!=tTextDecorationLine::notuse) && (m_Text.LineThrough()!=tTextDecorationLine::none)) {
                sWriter->Key("f_d_l"); sWriter->Int(1);
            }

            if (m_Text.TextWrap()!=tTextWrap::notuse) {
                sWriter->Key("f_tw"); sWriter->Int(tInt(m_Text.TextWrap()));
            }
            if (m_Text.Rotate()!=0) {
                sWriter->Key("f_tr"); sWriter->Double(m_Text.Rotate());
            }
     
            if (!m_Text.Str().empty()) {
                sWriter->Key("f_t"); sWriter->String(m_Text.Str().c_str());
            }
            
            
    #ifdef _DEBUGSK
            if (!m_Text.FormatString()->Empty()) {
                sWriter->Key("f_for");
                m_Text.FormatString()->Json(sWriter);
            }
    #endif
        }
        // BorderRect
        if (!m_BorderRect.Empty()) {
            if (sCss) {
                m_BorderRect.JsonJavaScript(sWriter);
            } else {
                m_BorderRect.JsonJavaScriptCanvas(sWriter);
            }
        }
    }

    void tFormatMergeCss::JsonJavaScript(Writer<StringBuffer>* sWriter,tVariant* sVariant,tBool sCss) {
        JsonJavaScriptVariantDisplay(sWriter, sVariant, sCss);
        tBool wIsTextAlign=false;
        if (!m_Text.Empty()) {
            if ((m_Text.TextAlign()!= tTextAlign::notuse) && ((m_Text.TextAlign()!= tTextAlign::none))) {
                wIsTextAlign=true;
            }
        }
        JsonJavaScriptStyle(sWriter, sCss);
        // Default left align for plain strings when no explicit align was serialized.
        if (!wIsTextAlign) {
            if (sVariant!=nullptr) {
                if (sVariant->Type()==tVariantType::t_string) {
                    sWriter->Key("f_ah"); sWriter->Int(tInt(tTextAlign::left));
                }
            }
        }
    }

} // end of namespace
