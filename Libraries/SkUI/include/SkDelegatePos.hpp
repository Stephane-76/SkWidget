//=============================================================================
// SKDelegatePos
/**
 * @page SKDelegatePos
 * @par
 * @par Allows placement of child widgets.
 * @par Following their placement property, Top, Bottom, Left, Right and Client.
 */
 //=============================================================================
#ifndef Sk_DelegatePos_hpp
#define Sk_DelegatePos_hpp


#define NOMINMAX

#include "SkiaInclude.hpp"

#include <SkTypes.hpp>
#include <SkClass.hpp>
#include <SkUnitMetrics.hpp>
#include <SkFormatCss.hpp>

#include <vector>

using namespace SkRoot;
using namespace SkFormat;

namespace SkUI {

	enum class tDisplay : tByte {
		Top,
		Bottom,
		Left,
		Right,
		Client,
		Absolute,
		Center,
		Css,
		Count
	};

	// How a parent places its children. Edge is the dock layout (top, left, client).
	enum class tLayout : tByte {
		Edge,
		Block,
		Inline,
		InlineBlock,
		Flex,
		Grid
	};

	// One column or row of a grid. Fixed is a length, Fr a share of the free
	// space, Auto the size of the content. MinMax is minmax(min, max): the
	// minimum is Fixed or Auto, the maximum Fixed, Fr or Auto.
	struct tGridTrack {
		enum class tKind : tByte {
			Fixed,
			Fr,
			Auto,
			MinMax
		};
		tKind		m_Kind;
		tUnitCss	m_Size;		// Fixed length. MinMax: the minimum when m_MinAuto is false.
		SkScalar	m_Fr;		// Fr share. MinMax: the share when m_MaxKind is Fr.
		tBool		m_MinAuto;	// MinMax: the minimum is the content.
		tKind		m_MaxKind;	// MinMax: Fixed, Fr or Auto.
		tUnitCss	m_MaxSize;	// MinMax: the maximum when m_MaxKind is Fixed.
	};
	typedef std::vector<tGridTrack> tGridTracks;

	enum class tFlexDirection : tByte {
		Row,
		Column
	};

	// Free space along a flex line. Start packs against the leading edge.
	enum class tJustifyContent : tByte {
		Start,
		End,
		Center,
		SpaceBetween,
		SpaceAround,
		SpaceEvenly
	};

	// Cross-axis alignment inside a flex line. Stretch fills an empty size.
	enum class tAlignItems : tByte {
		Stretch,
		Start,
		End,
		Center
	};


	class tWidget;

	class tDelegatePos : public tClass {
		private:
			friend class tWidget;
			struct tFlexPiece {
				tWidget* m_Widget;
				// The starting size on the main axis, then the size once the line is resolved.
				SkScalar m_Main;
				SkScalar m_Cross;
				SkScalar m_Grow;
				SkScalar m_Shrink;
			};
			struct tFlexLine {
				std::vector<tFlexPiece> m_Items;
				SkScalar m_Cross;
				// Sum of the grow factors of the items.
				SkScalar m_Grow;
				// Item sizes and gaps along the main axis.
				SkScalar m_Used;
			};
			void PackFlexLines(tWidget* sParent, tBool sColumn, tBool sWrap, SkScalar sGap, SkScalar sMain, SkScalar sCross, std::vector<tFlexLine>& sLines);
			// Shares the free space of a line out by flex-grow, or the overflow by flex-shrink,
			// within the min and max of each item. The cross size follows the new main size.
			void ResolveFlexLine(tWidget* sParent, tFlexLine& sLine, tBool sColumn, SkScalar sGap, SkScalar sMain, SkScalar sCross);
			// Smallest main size an item shrinks to: its content, unless it has a min-width or
			// min-height. sCross is the item width when the main axis is vertical.
			SkScalar FlexMinMain(tWidget* sWidget, tBool sColumn, SkScalar sMain, SkScalar sCross);
			// A child in its cells. Lines are 1-based, like CSS.
			struct tGridItem {
				tWidget* m_Widget;
				tInt m_Column;
				tInt m_ColumnSpan;
				tInt m_Row;
				tInt m_RowSpan;
				SkScalar m_Width;
			};
			// Explicit placements first, then the others row by row in the first free cells.
			void PlaceGridItems(tWidget* sParent, std::vector<tGridItem>& sItems, tInt& sColumns, tInt& sRows);
			// Track sizing shared by both axes. Fixed and minimum sizes first, auto
			// tracks from the content, fixed maximums grown with the free space,
			// then fr tracks from what is left. sIntrinsic measures without free
			// space: fr tracks hug their content. sStretchAuto hands the free space
			// of a grid without fr tracks to the auto tracks.
			void SizeGridTracks(tWidget* sParent, const tGridTracks& sTracks, std::vector<tGridItem>& sItems, tBool sColumns, tInt sCount, SkScalar sAvailable, tBool sIntrinsic, tBool sStretchAuto, std::vector<SkScalar>& sSizes);
			void SizeGridColumns(tWidget* sParent, std::vector<tGridItem>& sItems, tInt sColumns, SkScalar sWidth, SkScalar sGap, tBool sIntrinsic, std::vector<SkScalar>& sSizes);
			void SizeGridRows(tWidget* sParent, std::vector<tGridItem>& sItems, tInt sRows, SkScalar sHeight, SkScalar sRowGap, SkScalar sColumnGap, const std::vector<SkScalar>& sColumns, std::vector<SkScalar>& sSizes);
			// Width of the item inside its cells: definite, stretched or content.
			SkScalar GridItemWidth(tGridItem& sItem, SkScalar sCell);
			// Width of the grid when nothing constrains it: tracks and gaps.
			SkScalar GridIntrinsicWidth(tWidget* sParent, SkScalar sAvailable);
			// Border box of an auto width or height: content, gap, padding, border and margin.
			void EnsureFormat(tWidget* sWidget);
			// XML length wins. Otherwise the CSS length. Empty means auto.
			tBool DefiniteSize(tWidget* sWidget, tBool sWidth, SkScalar sParent, SkScalar& sSize);
			SkRect ContentChrome(tWidget* sWidget, SkScalar sWidth);
			void FitToChildren(tWidget* sWidget);
			void Reflow(tWidget* sParent);
			SkScalar ContentWidth(tWidget* sWidget, SkScalar sAvailable);
			SkScalar ContentHeight(tWidget* sWidget, SkScalar sWidth);
			// Set while this widget's content size is being measured.
			tBool			m_Measuring;
			SkRect			m_Rect;
			tDisplay		m_Display;
			// CSS position. NotSet and relative stay in the flow. Absolute and fixed do not.
			tPositionCss	m_PositionCss;
			// display:none from the base rule. The widget leaves the layout and is not drawn.
			tBool			m_DisplayNone;
			// Flex item: share of the free space, share of the overflow, and the starting
			// main size. An empty basis is the written size, or the content.
			SkScalar		m_FlexGrow;
			SkScalar		m_FlexShrink;
			tUnitCss		m_FlexBasis;
			tLayout			m_Layout;
			tFlexDirection	m_FlexDirection;
			tBool			m_FlexWrap;
			tJustifyContent	m_JustifyContent;
			tAlignItems		m_AlignItems;
			// Row gap is between lines (block, wrapped flex, grid rows), column
			// gap between items on a line and between grid columns.
			tUnitCss		m_RowGap;
			tUnitCss		m_ColumnGap;
			SkRect			m_FieldRect;
			// Grid container: the tracks. Rows beyond the template are auto.
			tGridTracks		m_GridColumns;
			tGridTracks		m_GridRows;
			// Horizontal alignment of an item in its cell. Vertical is m_AlignItems.
			tAlignItems		m_JustifyItems;
			// Free height of the grid: Stretch grows the auto rows, Center and End move the rows.
			tAlignItems		m_AlignContent;
			// Grid item: placement in the parent grid. 0 is auto. A negative end
			// line (-1 is the last line of the template) replaces the span.
			tInt			m_GridColumn;
			tInt			m_GridColumnSpan;
			tInt			m_GridColumnEnd;
			tInt			m_GridRow;
			tInt			m_GridRowSpan;
			tInt			m_GridRowEnd;
			// Fields written by the XML or by code. ApplyLayoutCss leaves them alone.
			enum tExplicit : tInt {
				eLayout = 1 << 0,
				eFlexDirection = 1 << 1,
				eFlexWrap = 1 << 2,
				eJustifyContent = 1 << 3,
				eAlignItems = 1 << 4,
				eJustifyItems = 1 << 5,
				eAlignContent = 1 << 6,
				eRowGap = 1 << 7,
				eColumnGap = 1 << 8,
				eGridColumns = 1 << 9,
				eGridRows = 1 << 10,
				eGridColumn = 1 << 11,
				eGridRow = 1 << 12
			};
			tInt			m_Explicit;
		public:
			// Layout properties of the base CSS rule, for the fields the XML did
			// not write. Null does nothing.
			void ApplyLayoutCss(tFormatCss* sFormat);
			// True when the base rule says display:none.
			tBool DisplayNone() const { return(m_DisplayNone); }
			tDelegatePos();
			~tDelegatePos();

			void Display(tDisplay sDisplay);
			void Layout(tLayout sLayout);
			void FlexDirection(tFlexDirection sDirection);
			void FlexWrap(tBool sWrap);
			void JustifyContent(tJustifyContent sJustify);
			void AlignItems(tAlignItems sAlign);
			// Both gaps at once, or one of them.
			void Gap(tUnitCss sGap);
			void RowGap(tUnitCss sGap);
			void ColumnGap(tUnitCss sGap);
			void GridTemplateColumns(const tGridTracks& sTracks);
			void GridTemplateRows(const tGridTracks& sTracks);
			void JustifyItems(tAlignItems sAlign);
			void AlignContent(tAlignItems sAlign);
			// Start line (1-based, 0 for auto), span (at least 1) and negative end line (0 for none).
			void GridColumn(tInt sStart, tInt sSpan, tInt sEnd);
			void GridRow(tInt sStart, tInt sSpan, tInt sEnd);

			void Rect(SkRect sRect);

			void Normalyze();

			void WidgetPosAndRect(tWidget* sWidget);

			// Row gap resolves a percentage against the height, column gap against the width.
			SkScalar RowGapPixels(tWidget* sParent);
			SkScalar ColumnGapPixels(tWidget* sParent);
			void Place(tWidget* sWidget, SkScalar sX, SkScalar sY, SkScalar sWidth, SkScalar sHeight);
			// position: relative. The flow position stays, x and y are the offset.
			void ShiftRelative(tWidget* sWidget);
			// position: absolute and fixed. Outside the flow, at x and y in the parent.
			void PlacePositioned(tWidget* sParent);
			void LayoutBlock(tWidget* sParent);
			void LayoutInline(tWidget* sParent, tBool sKeepHeight);
			void LayoutFlex(tWidget* sParent);
			void LayoutGrid(tWidget* sParent);
			// Height of a wrapping row, so a block parent can grow the panel.
			SkScalar FlexCrossSize(tWidget* sParent, SkScalar sMain);

			void SetChildrenPosAndRect(tWidget* sParent);

	};





}; // end of Namespace SkUI


#endif
