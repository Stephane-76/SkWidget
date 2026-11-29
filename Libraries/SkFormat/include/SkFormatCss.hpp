//=============================================================================
// SkFormat (Sub system of Css )
//=============================================================================
#ifndef SkFormatCss_hpp
#define SkFormatCss_hpp

#include <SkAllocator.hpp>
#include "SkItemCss.hpp"
#include "SkFormatShare.hpp"
#include "SkLexerFormat.hpp"

#include "SkColor.hpp"
#include "SkBorder.hpp"
#include "SkFont.hpp"
#include "SkText.hpp"
#include "SkShadow.hpp"

using namespace SkRoot;

namespace SkFormat {

class tFormatRoot;

// SkFormat =================================================================
// CSS cursor property. Kept as a byte: the formats live in a shared allocator.
// Names follow CSS; CursorCssName / CursorCssFromName convert.
enum class tCursorCss : tByte {
    NotSet,
    Default,
    Arrow,
    Hand,       // pointer
    Text,
    Wait,
    Crosshair,
    Move,
    ResizeEW,   // ew-resize, col-resize
    ResizeNS,   // ns-resize, row-resize
    ResizeNESW,
    ResizeNWSE,
    NotAllowed,
    None
};

// CSS name of a cursor ("pointer", "ew-resize"...). NotSet gives "".
tString CursorCssName(tCursorCss sCursor);
// Cursor for a CSS name, with its aliases (hand, col-resize, grab...). Unknown: NotSet.
tCursorCss CursorCssFromName(const tString& sName);

// Layout properties ========================================================
// How a container lays its children out. Only the layout mode: the dock slot
// of a widget (top, left, client) stays in the XML.
enum class tDisplayCss : tByte {
    NotSet,
    Block,
    Inline,
    InlineBlock,
    Flex,
    Grid,
    // display: none. Last, so the stored values of the others do not move.
    None
};

// CSS position. NotSet means the rule did not write it. static is the web initial
// value and stays NotSet: only relative, absolute and fixed are stored.
enum class tPositionCss : tByte {
    NotSet,
    Relative,
    Absolute,
    Fixed
};

enum class tFlexDirectionCss : tByte {
    NotSet,
    Row,
    Column
};

enum class tFlexWrapCss : tByte {
    NotSet,
    NoWrap,
    Wrap
};

// justify-content
enum class tJustifyCss : tByte {
    NotSet,
    Start,
    End,
    Center,
    SpaceBetween,
    SpaceAround,
    SpaceEvenly
};

// align-items, justify-items, align-content
enum class tAlignCss : tByte {
    NotSet,
    Stretch,
    Start,
    End,
    Center
};

tString DisplayCssName(tDisplayCss sValue);
tDisplayCss DisplayCssFromName(const tString& sName);
tString PositionCssName(tPositionCss sValue);
tPositionCss PositionCssFromName(const tString& sName);
tString FlexDirectionCssName(tFlexDirectionCss sValue);
tFlexDirectionCss FlexDirectionCssFromName(const tString& sName);
tString FlexWrapCssName(tFlexWrapCss sValue);
tFlexWrapCss FlexWrapCssFromName(const tString& sName);
tString JustifyCssName(tJustifyCss sValue);
tJustifyCss JustifyCssFromName(const tString& sName);
tString AlignCssName(tAlignCss sValue);
tAlignCss AlignCssFromName(const tString& sName);

// The layout block of a rule. Held by tFormatCssExtension: every field has a
// NotSet state so a rule only carries what it wrote. The grid templates are
// kept as text ("auto 1fr repeat(2, 80px)") and parsed by the UI layer.
class tLayoutCss {
private:
    tDisplayCss         m_Display;
    tPositionCss        m_Position;
    // Insets of a positioned box. An empty unit means the property was not written.
    tUnitCss            m_Left;
    tUnitCss            m_Top;
    tUnitCss            m_Right;
    tUnitCss            m_Bottom;
    tFlexDirectionCss   m_FlexDirection;
    tFlexWrapCss        m_FlexWrap;
    // Flex item. A negative factor means the property was not written.
    tFloat              m_FlexGrow;
    tFloat              m_FlexShrink;
    // None means not written. Auto is a real value: content or the written size.
    tUnitCss            m_FlexBasis;
    tJustifyCss         m_JustifyContent;
    tAlignCss           m_AlignItems;
    tAlignCss           m_JustifyItems;
    tAlignCss           m_AlignContent;
    // gap: one length sets both, two lengths are row then column.
    tUnitCss            m_RowGap;
    tUnitCss            m_ColumnGap;
    tString             m_GridTemplateColumns;
    tString             m_GridTemplateRows;
    // Grid item placement, as written: "2", "span 3", "2 / 5", "1 / -1".
    tString             m_GridColumn;
    tString             m_GridRow;
public:
    tLayoutCss();

    void Clear();
    tBool IsEmpty() const;
    tBool operator==(const tLayoutCss& sOther) const;
    tBool operator!=(const tLayoutCss& sOther) const { return(!(*this == sOther)); }

    // The set fields of sOther replace the fields of this.
    void Merge(const tLayoutCss& sOther);

    void Display(tDisplayCss sValue) { m_Display = sValue; }
    tDisplayCss Display() const { return(m_Display); }
    void Position(tPositionCss sValue) { m_Position = sValue; }
    tPositionCss Position() const { return(m_Position); }
    void Left(tUnitCss sValue) { m_Left = sValue; }
    tUnitCss Left() const { return(m_Left); }
    void Top(tUnitCss sValue) { m_Top = sValue; }
    tUnitCss Top() const { return(m_Top); }
    void Right(tUnitCss sValue) { m_Right = sValue; }
    tUnitCss Right() const { return(m_Right); }
    void Bottom(tUnitCss sValue) { m_Bottom = sValue; }
    tUnitCss Bottom() const { return(m_Bottom); }
    void FlexDirection(tFlexDirectionCss sValue) { m_FlexDirection = sValue; }
    tFlexDirectionCss FlexDirection() const { return(m_FlexDirection); }
    void FlexWrap(tFlexWrapCss sValue) { m_FlexWrap = sValue; }
    tFlexWrapCss FlexWrap() const { return(m_FlexWrap); }
    void FlexGrow(tFloat sValue) { m_FlexGrow = sValue; }
    tFloat FlexGrow() const { return(m_FlexGrow); }
    void FlexShrink(tFloat sValue) { m_FlexShrink = sValue; }
    tFloat FlexShrink() const { return(m_FlexShrink); }
    void FlexBasis(tUnitCss sValue) { m_FlexBasis = sValue; }
    tUnitCss FlexBasis() const { return(m_FlexBasis); }
    void JustifyContent(tJustifyCss sValue) { m_JustifyContent = sValue; }
    tJustifyCss JustifyContent() const { return(m_JustifyContent); }
    void AlignItems(tAlignCss sValue) { m_AlignItems = sValue; }
    tAlignCss AlignItems() const { return(m_AlignItems); }
    void JustifyItems(tAlignCss sValue) { m_JustifyItems = sValue; }
    tAlignCss JustifyItems() const { return(m_JustifyItems); }
    void AlignContent(tAlignCss sValue) { m_AlignContent = sValue; }
    tAlignCss AlignContent() const { return(m_AlignContent); }
    void Gap(tUnitCss sValue) { m_RowGap = sValue; m_ColumnGap = sValue; }
    void RowGap(tUnitCss sValue) { m_RowGap = sValue; }
    tUnitCss RowGap() const { return(m_RowGap); }
    void ColumnGap(tUnitCss sValue) { m_ColumnGap = sValue; }
    tUnitCss ColumnGap() const { return(m_ColumnGap); }
    void GridTemplateColumns(const tString& sValue) { m_GridTemplateColumns = sValue; }
    const tString& GridTemplateColumns() const { return(m_GridTemplateColumns); }
    void GridTemplateRows(const tString& sValue) { m_GridTemplateRows = sValue; }
    const tString& GridTemplateRows() const { return(m_GridTemplateRows); }
    void GridColumn(const tString& sValue) { m_GridColumn = sValue; }
    const tString& GridColumn() const { return(m_GridColumn); }
    void GridRow(const tString& sValue) { m_GridRow = sValue; }
    const tString& GridRow() const { return(m_GridRow); }

    // Compact key, for the format pool.
    void Key(tStringStream& sStream) const;
    // CSS text, one "name:value" per set field. sOk is the separator state of the caller.
    void StrCss(tStringStream& sStream, tBool& sOk, const tString& sSeparator) const;
    // Debug text.
    void Str(tStringStream& sStream) const;
    void Json(Writer<StringBuffer>* sWriter) const;
    void Json(const Value& sValue);
};

class  tFormatCssExtension : public tClass {
private:
    friend class tFormatCss;
    tLayoutCss  m_Layout;
    tUnitCss    m_MinWidth;
    tUnitCss    m_MaxWidth;
    tUnitCss    m_MinHeight;
    tUnitCss    m_MaxHeight;
    tFormatRef  m_Shadow;
    tColorCss	m_AccentColor;
    tColorCss	m_AccentOff;
    tCursorCss  m_Cursor;
    // z-index. m_HasZIndex is false when the rule did not write it.
    // auto is a written value, distinct from an absent property, so a later rule can clear a level.
    tBool       m_HasZIndex;
    tBool       m_ZIndexAuto;
    tInt        m_ZIndex;
  
  public:
    tFormatCssExtension();
    tFormatCssExtension(tFormatCssExtension& sFormatExtention);
    
    void Clear();
    tBool IsEmpty() const;
    
    /// @brief      Get key of element
    /// @return     tString
    tString RootKey(tFormatRoot* sFormatRoot);
    
    /// @brief      Get String Css
    /// @param[in]    sFormatRoot SkFormatRoot
    /// @param[in]  sKind tKind
    /// @param[in]  sReturn tBool
    /// @return        tString;
    tString Str(tFormatRoot* sFormatRoot, tBool sReturn=false);

    // Writes and reads the keys that live on the extension, inside the format object.
    void Json(Writer<StringBuffer>* sWriter, tFormatRoot* sFormatRoot);
    void Json(const rapidjson::Value& sValue, tFormatRoot* sFormatRoot);
};

class  alignas(SkAlign) tFormatCss : public tFormatShare {
private:
    tUnitCss    m_Width;
    tUnitCss	m_Height;
    
    tFormatRef	m_Margin;
    tFormatRef	m_Padding;
    
    tColorCss	m_Color;
    tColorCss	m_BackgroundColor;
    
    tFormatRef	m_BorderRect;
    tFormatRef	m_Font;
    tFormatRef	m_Text;

    // FormatExtension
    tFormatRef  m_FormatExtension;
    
    tInt        m_CountCell;
#ifdef checkfo
    tInt        m_CountCellCheck;
    tBool       m_FormatCell;
#endif
    // Allocates a new extension and copies sSource into it. A missing source stays at 0.
    void CopyExtension(const tFormatCss& sSource);
public:
    /// @brief		Constructor
    tFormatCss();
    
    /// @brief		Constructor of copy
    /// @param[in]	sFormatCss SkFormatCss
    tFormatCss(tFormatCss& sFormatCss);

    // Releases the extension this format owns. The allocator calls Clear() first on a reused slot.
    ~tFormatCss();
    
    /// @brief        Clear (callback SkAllocator)
    void Clear();
    
    /// @brief      Clear Component
    void ClearComponent();
    
    /// @brief      Alloc Extention
    void AllocExtension();

    /// @brief        Get Format Extension
    /// @return       tFormatCssExtension*
    tFormatCssExtension* FormatExtension();
    const tFormatCssExtension* FormatExtension() const;
    
    
    /// @brief      Test  is empty
    tBool IsEmpty();
    
    /// @brief      Get key of element
    /// @return     tString
    tString RootKey(tFormatRoot* sFormatRoot);
    
    /// @brief      Get String Css
    /// @param[in]	sFormatRoot SkFormatRoot
    /// @param[in]  sKind tKind
    /// @param[in]  sReturn tBool
    /// @return		tString;
    tString Str(tFormatRoot* sFormatRoot, tBool sReturn=false);
    
    /// @brief      Inc cell counter  / Spreadsheet
    void IncCell();
    
    /// @brief      Dec cell counter  / Spreadsheet
    void DecCell();
    
    /// @brief      Inc cell counter  / Spreadsheet
    /// @return     tIntt
    tInt Cell();
    
    /// @brief		Set width
    /// @param[in]	sWidth SkUnit
    void Width(tUnitCss sWidth);
    
    /// @brief		Get width
    /// @return		SkUnit
    tUnitCss Width();
    
    /// @brief		Set height
    /// @param[in]	sWidth SkUnit
    void Height(tUnitCss sHeight);
    
    /// @brief		Get height
    /// @return		SkUnit
    tUnitCss Height();

       /// @brief		Get color
    /// @return		SkColor
    tColorCss& Color();
    
    /// @brief		Get background color
    /// @return		SkColor
    tColorCss& BackgroundColor();

  /// @brief		Get ref on Margin
    /// @return		tFormatRef
    tFormatRef Margin();
    
    /// @brief		Get Margin
    /// @param[in]	sFormatRoot SkFormatRoot*
    /// @return		SkUnitRectCss*
    tUnitRectCss* Margin(tFormatRoot* sFormatRoot);
    
    /// @brief		Set ref on Padding
    /// @param[in]	sPaddingRef tFormatRef
    void Padding(tFormatRef sPaddingRef);
    
    /// @brief		Get ref on Padding
    /// @return		tFormatRef
    tFormatRef Padding();
    
    /// @brief		Get Padding
    /// @param[in]	sFormatRoot SkFormatRoot*
    /// @return		SkUnitRectCss*
    tUnitRectCss* Padding(tFormatRoot* sFormatRoot);
    
    /// @brief		Set minimum width
    /// @param[in]	sWidth SkUnit
    void MinWidth(tUnitCss sWidth);

    /// @brief		Get minimum width
    /// @return		SkUnit
    tUnitCss MinWidth();

    /// @brief		Set maximum width
    /// @param[in]	sWidth SkUnit
    void MaxWidth(tUnitCss sWidth);

    /// @brief		Get maximum width
    /// @return		SkUnit
    tUnitCss MaxWidth();

    /// @brief		Set minimum height
    /// @param[in]	sHeight SkUnit
    void MinHeight(tUnitCss sHeight);

    /// @brief		Get minimum height
    /// @return		SkUnit
    tUnitCss MinHeight();

    /// @brief		Set maximum height
    /// @param[in]	sHeight SkUnit
    void MaxHeight(tUnitCss sHeight);

    /// @brief		Get maximum height
    /// @return		SkUnit
    tUnitCss MaxHeight();

    /// @brief		Set the mouse cursor (CSS cursor property)
    void CursorCss(tCursorCss sCursor);

    /// @brief		Get the mouse cursor. NotSet when the rule has none.
    tCursorCss CursorCss();

    /// @brief		z-index integer. 0 and negatives are levels. Allocates the extension.
    void ZIndex(tInt sZIndex);
    /// @brief		z-index: auto. A written initial value, not an absent property.
    void ZIndexAuto();
    /// @brief		True when the rule wrote z-index, either an integer or auto.
    tBool HasZIndex();
    /// @brief		True when the rule wrote z-index: auto.
    tBool IsZIndexAuto();
    /// @brief		The integer level. 0 when the property is absent or auto.
    tInt ZIndex();

    /// @brief		Layout block (display, flex, grid, gap...). Writable: allocates the extension.
    tLayoutCss& LayoutCss();

    /// @brief		Layout block. Does not allocate. Empty when the format has no extension.
    const tLayoutCss& LayoutCss() const;
    
    /// @brief		Get accent color (checked / switch on). Writable: allocates the extension.
    /// @return		SkColor
    tColorCss& AccentColor();

    /// @brief		Accent color. Does not allocate. Unused when the format has no extension.
    const tColorCss& AccentColor() const;

    /// @brief		Get accent off color (switch off). Writable: allocates the extension.
    /// @return		SkColor
    tColorCss& AccentOff();

    /// @brief		Accent off color. Does not allocate. Unused when the format has no extension.
    const tColorCss& AccentOff() const;
    
    /// @brief		Set ref on Margin
    /// @param[in]	sMarginRef tFormatRef
    void Margin(tFormatRef sMarginRef);
    
    /// @brief		Set ref on Shadow
    /// @param[in]	sShadowRef tFormatRef
    void Shadow(tFormatRef sShadowRef);
    
    /// @brief		Get ref on Shadow
    /// @return		tFormatRef
    tFormatRef Shadow();
    
    /// @brief		Get Shadow
    /// @param[in]	sFormatRoot SkFormatRoot*
    /// @return		SkShadowCss*
    tShadowCss* Shadow(tFormatRoot* sFormatRoot);
    
    /// @brief		Set ref on font
    /// @param[in]	sFontRef tFormatRef
    void Font(tFormatRef sFontRef);
    
    /// @brief		Get ref on font
    /// @return		tFormatRef
    tFormatRef Font();
    
    /// @brief		Get Font
    /// @param[in]	sFormatRoot SkFormatRoot*
    /// @return		SkFontCss*
    tFontCss* Font(tFormatRoot* sFormatRoot);
    
    /// @brief		Set ref on text
    /// @param[in]	sTextRef tFormatRef
    void Text(tFormatRef sTextRef);
    
    /// @brief		Get ref on text
    /// @return		tFormatRef
    tFormatRef Text();
    
    /// @brief		Get Text
    /// @param[in]	sFormatRoot SkFormatRoot*
    /// @return		SkTextCss*
    tTextCss* Text(tFormatRoot* sFormatRoot);
    
    /// @brief		Set ref on BorderRect
    /// @param[in]	sBorderRectRef tFormatRef
    void BorderRect(tFormatRef sBorderRectRef);
    
    /// @brief		Get ref on Border rect
    /// @return		tFormatRef
    tFormatRef BorderRect();
    
    /// @brief		Get BorderRect
    /// @param[in]	sFormatRoot SkFormatRoot*
    /// @return		SkBorderRectCss*
    tBorderRectCss*  BorderRect(tFormatRoot* sFormatRoot);
    

    // Json ===============================================================
    /// @brief		Writer Json.
    /// @param[in]	sWriter Writer<StringBuffer>*
    void Json(Writer<StringBuffer>* sWriter, tFormatRoot* sFormatRoot);
    
    /// @brief		Reader Json.
    /// @param[in]	sValue Value&
    void Json(const rapidjson::Value& sValue, tFormatRoot* sFormatRoot);
    
    /// brief		copy assignment
    /// @param[in]	sFormatCss SkFormatCss
    tFormatCss& operator=(const tFormatCss& sFormatCss);
    
    /// @brief      Return CountCell
    /// @return     tFormatRef
    tFormatRef CountCell();
    
    /// @brief      Get key of element
    /// @param[in]	sFormatRoot SkFormatRoot
    tString Debug(tFormatRoot* sFormatRoot);
    
#ifdef checkfo
    /// @brief      Set FormatCell
    /// @param[in]    sFormatCell  tBool
    void FormatCell(tBool sFormatCell);
    
    /// @brief      Set FormatCell
    /// @returnl
    tBool FormatCell();
    
    /// @brief Reset cell check
    void ResetCellCheck();

    /// @brief In count cell check
    void IncCountCellCheck();
    
    /// @brief      Reset check
    /// @param[in]	sFormatRoot SkFormatRoot
    void ResetCheck(tFormatRoot* sFormatRoot);
    
    /// @brief      Inc check
    /// @param[in]	sFormatRoot SkFormatRoot
    void IncCheck(tFormatRoot* sFormatRoot);
    
    /// @brief      Check cell
    /// @param[in]  sFormatRoot SkFormatRoot
    void CheckCell(tFormatRoot* sFormatRoot);
    
    /// @brief      Check
    /// @param[in]	sFormatRoot SkFormatRoot
    void Check(tFormatRoot* sFormatRoot);
#endif // checkfo
};

typedef std::map<tString, tFormatCss*> tMapFormatCss;
typedef std::map<tString, tFormatCss*>::iterator tMapFormatCssIterator;

//!  FormatMergeCss for merge FormatCss i n memory before apply ==============================
class  alignas(SkAlign) tFormatMergeCss : public tClass {
private:
    friend class tFormatRoot;
    tUnitCss        m_Width;
    tUnitCss        m_Height;
    tUnitCss        m_MinWidth;
    tUnitCss        m_MaxWidth;
    tUnitCss        m_MinHeight;
    tUnitCss        m_MaxHeight;
    
    tUnitRectCss    m_Margin;
    tUnitRectCss    m_Padding;
    tShadowCss      m_Shadow;
    
    tColorCss       m_Color;
    tColorCss       m_BackgroundColor;
    tColorCss       m_AccentColor;
    tColorCss       m_AccentOff;
    
    tBorderRectCss  m_BorderRect;
    tFontCss        m_Font;
    tTextCss        m_Text;
    tCursorCss      m_Cursor;
    tBool           m_HasZIndex;
    tBool           m_ZIndexAuto;
    tInt            m_ZIndex;
    tLayoutCss      m_Layout;
public:
    /// @brief        Constructor
    tFormatMergeCss();
  
    /// @brief        Clear
    void Clear();
    
    /// @brief      Get String Css
    /// @param[in]  sReturn tBool
    /// @return        tString;
    tString Str(tBool sReturn=false);
    
    /// @brief      Get Format String
    /// @return     tFormatString*
    tFormatString* FormatString();
    
    /// @brief      Get  borderRect
    /// @return     tBorderRect*
    tBorderRectCss* BorderRect();
  
    /// @brief        Writer Json for react.
    /// @param[in]    sWriter Writer<StringBuffer>*
    /// @param[in]    sVariant tVariant
    /// @param [in] sCss tBool (Css or Canvas)
    void JsonJavaScript(Writer<StringBuffer>* sWriter,tVariant* sVariant,tBool sCss);

    /// @brief Display value keys only (f_value, f_mo) — per-cell, not deduplicated.
    void JsonJavaScriptVariantDisplay(Writer<StringBuffer>* sWriter,tVariant* sVariant,tBool sCss);

    /// @brief Style keys only (no f_value) — candidate for JsonView format table dedup.
    void JsonJavaScriptStyle(Writer<StringBuffer>* sWriter,tBool sCss);
};

}; // end of namespace


#endif // end of SkFormatCss_hpp
