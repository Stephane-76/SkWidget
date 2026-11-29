//=============================================================================
// SkLemonInterface // CSS interface width Lemon
//=============================================================================
#ifndef SkLemonFormatInterface_hpp
#define SkLemonFormatInterface_hpp
#include <SkTypes.hpp>
#include <SkClass.hpp>
#include <SkVariant.hpp>

#include "SkFormatRoot.hpp"
#include "SkLexerFormat.hpp"
#include "SkLemonFormatReserved.hpp"

#define _DEBUGSKLemon

using namespace SkRoot;

namespace SkFormat {
	
	//=========================================================================
	//! Class interface with Lemon. Used to compile a cell
	class tLemonFormatInterface : tClass {
	private:
        //! Format Root
        tFormatRoot*            m_FormatRoot;
        
        //! Format Css
        tFormatCss*             m_FormatCss;
        
        tStackKind              m_StackKind;
		//! Reserved word.
		tLemonFormatReserved    m_LemonReserved;
		
		//! For init done.
		void*				    m_LemonParser;

        //! String Compil
        tString                 m_Code;
        
		//! True if error.
		tBool                   m_CompilError;
     
		//! Explanation of the error.
		tString                 m_Error;
        tInt                    m_ErrorLine;
        tInt                    m_ErrorColumn;
        
        // Element ============================================================
        tUnitCss            m_Width;
        tUnitCss            m_Height;
        tUnitCss            m_MinWidth;
        tUnitCss            m_MaxWidth;
        tUnitCss            m_MinHeight;
        tUnitCss            m_MaxHeight;
        // grid-template-* being parsed, as text ("auto 1fr repeat(2, 80px)").
        tString             m_GridTracks;
        // Basis written in a flex shorthand. None until the rule gives one.
        tUnitCss            m_FlexBasis;
        
        tUnitRectCss        m_Padding;
        tBool               m_IsPadding;
        
        tUnitRectCss        m_Margin;
        tBool               m_IsMargin;

        tFontCss            m_FontCss;
        tBool               m_IsFont;
        
        tBorderRectCss      m_BorderRectCss;
        tBool               m_IsBorder;

        tShadowCss          m_ShadowCss;
        tBool               m_IsShadow;
        
        tTextCss            m_TextCss;
        tBool               m_IsText;
        
        tVectorUnitCss      m_VectorUnitCss;
        
        // Return Format for cell ========================================================
        tBool               m_IsCellAlloc;
        //! Cell Allocator
        tFormatRef          m_CellAlloc;
        
	public:
		/// @brief		Constructor SkLemonFunction.
		tLemonFormatInterface();

		/// @brief		Clear m_Current formula and m_StackFunction.
		void Clear();

		/// @brief		Drop the properties accumulated for the rule that just ended.
		void ClearRule();

		/// @brief		Call function with arguments.
		/// @param[in]  sCode const tChar* Code
		/// @return		tBool false if error
		tBool Compil(const tChar* sCode);

		/// @brief		The custom properties of a style sheet, as one ":root{--a:v;...}" block.
		///				Put it in front of another text so that text sees the variables:
		///				each Compil resolves var() with its own text only.
		/// @param[in]  sCss const tChar* Style sheet
		/// @return		tString empty when the sheet has no custom property or cannot be read
		static tString CustomPropertiesBlock(const tChar* sCss);
        
        /// @brief      Return Cell Alloc.
        /// @return     tFormatRef
        tFormatRef CellAlloc();

		// Reference Identifier ================================================
		/// @brief		Add Identifier (Reserved word).
		/// @param[in]  sName tString 
		/// @param[in]  sId tInt Id of reserved word
		/// @param[in]	sClass SkVirtualClass* Class for variant
		/// @param[in]	sKind tKind Kind of IdReference
		/// @return		tBool false if name already exist
		tBool AddIdRef(tString sName, tInt sId, tVirtualClass* sClass, tKind sKind);


		/// @brief		Return id of reserved word by name.
		/// @param[in]  sName tString
		/// @return		tInt Id
		tInt Id(tString sName);

        /// @brief        Return SkLemonIdRef.
        /// @param[in]  sName tString name of Id
        /// @return        SkLemonIdRef&
        tLemonFormatIdRef& IdRef(tString sName);

        /// / @brief        Return Color.
        /// @param[in]  sName tString name of Id
        /// @return        tRecColor*
        const tRecColor* Color(tString sName);
        
		// Interface formula stack ==================================================
        /// @brief        Begin Css.
        /// @param[in]  sName  tLexerToken*
        /// @param[in]  sSpeudo  tLexerToken*
        void BeginCss(tLexerToken* sName,tLexerToken* sSpeudo);
        
        /// @brief        End Css.
        void EndCss();
    

        /// @brief       Begin Kind  (Font Border..)
        /// /// @param[in]  sToken tLexerToken*
        void BeginKind(tLexerToken* sToken);
        
        /// @brief        End Kind.  Pop()
        void EndKind();

        /// @brief        width/height: auto. The axis keeps no fixed length.
        void SizeAuto();

    
        /// @brief        ColorString balck white. red....
        /// @param[in]  sToken tLexerToken*
        void ColorStr(tLexerToken* sToken);

        /// @brief        ColorHash #FFEEFF..
        /// @param[in]  sToken tLexerToken*
        void ColorHash(tLexerToken* sToken);

        /// @brief        Color Rgb.(R,G,B).
        /// @param[in]  sR tSkLexerToken*
        /// @param[in]  sG tSkLexerToken*
        /// @param[in]  sB  tSkLexerToken*
        void ColorRgb(tLexerToken* sR,tLexerToken* sG,tLexerToken* sB);

        /// @brief      Color Rgb.(R,G,B),A.
        /// @param[in]  sR tSkLexerToken*
        /// @param[in]  sG tSkLexerToken*
        /// @param[in]  sB  tSkLexerToken*
        /// @param[in]  sA  tSkLexerToken*
        void ColorRgba(tLexerToken* sR,tLexerToken* sG,tLexerToken* sB,tLexerToken* sA);

        /// @brief      Opacity.
        /// @param[in]  sToken tLexerToken*
        void Opacity(tLexerToken* sToken);

        /// @brief      cursor: CSS name. An unknown name is a compile error.
        /// @param[in]  sToken tLexerToken*
        void Cursor(tLexerToken* sToken);

        /// @brief      z-index: an integer level, including 0 and negatives.
        void ZIndex(tLexerToken* sToken);
        /// @brief      z-index: auto. The initial value, written explicitly.
        void ZIndexAuto();

        /// @brief      Layout words. An unknown value is not an error: like a browser, the
        ///             declaration is ignored and the rest of the rule still applies.
        void Display(tLexerToken* sToken);
        void Position(tLexerToken* sToken);
        void FlexDirection(tLexerToken* sToken);
        void FlexWrap(tLexerToken* sToken);
        void JustifyContent(tLexerToken* sToken);
        void AlignItems(tLexerToken* sToken);
        void JustifyItems(tLexerToken* sToken);
        void AlignContent(tLexerToken* sToken);

        /// @brief      flex-grow and flex-shrink: a number, 0 or more. A negative one is ignored.
        void FlexGrow(tLexerToken* sToken);
        void FlexShrink(tLexerToken* sToken);
        /// @brief      flex: none (0 0) and auto (1 1). The basis is auto.
        void FlexKeyword(tFloat sGrow, tFloat sShrink);
        /// @brief      flex: grow and shrink, each nullptr for 1. The basis is the one the
        ///             rule pushed, otherwise 0px.
        void FlexFactors(tLexerToken* sGrow, tLexerToken* sShrink);
        /// @brief      flex: an auto basis.
        void FlexBasisAuto();
        /// @brief      flex: a unitless basis, valid only when it is 0.
        void FlexBasisNumber(tLexerToken* sToken);

        /// @brief      grid-template-* and grid-column/row: the value is gathered as text in m_GridTracks.
        void TrackText(const tString& sText);
        void TrackFr(tLexerToken* sValue, tLexerToken* sUnit);
        void TrackWord(tLexerToken* sToken);
        /// @brief      repeat( or minmax(. Another name is a compile error.
        void TrackFunctionBegin(tLexerToken* sName);
        void TrackComma();
        void TrackFunctionEnd();
        /// @brief      "span N" of a grid line. Another word is a compile error.
        void GridSpan(tLexerToken* sWord, tLexerToken* sCount);
        

        /// @brief      FontFamily..
        /// @param[in]  sName tLexerToken*
        void FontName(tLexerToken* sName);

        /// @brief      FontFamily..
        /// @param[in]  sFamily tLexerToken*
        void FontFamily(tLexerToken* sFamily);
   
        /// @brief      FontStyle..
        /// @param[in]  sToken tLexerToken*
        void FontStyle(tLexerToken* sToken);

        /// @brief      FontWeight..
        /// @param[in]  sToken tLexerToken*
        void FontWeight(tLexerToken* sToken);

        /// @brief      FontVariant..
        /// @param[in]  sToken tLexerToken*
        void FontVariant(tLexerToken* sToken);

        /// @brief      FontStretch.
        /// @param[in]  sType  tLexerToken*`
        /// @param[in]  sPercent  tLexerToken*`
        void FontStretch(tLexerToken* sToken);

        /// @brief      FontLineHeight.
        /// @param[in]  sToken tLexerToken*
        void FontLineHeight(tLexerToken* sToken);

        /// @brief        TextAlign..
        /// @param[in]  sToken tLexerToken*
        void TextAlign(tLexerToken* sToken);
        
        /// @brief      VerticaltAlign..
        /// @param[in]  sToken tLexerToken*
        void VerticalAlign(tLexerToken* sToken);
        
        /// @brief      TextDecoration
        /// @param[in]  sToken tLexerToken*
        void TextDecoration(tLexerToken* sToken);

        /// @brief      TextWrap..
        /// @param[in]  sToken tLexerToken*
        void TextWrap(tLexerToken* sToken);
        
        ///@brief Text Rotatio, degrees
        ///param[in] sToken tLexerToken*
        void TextRotate(tLexerToken* sToken);
        
        /// @brief      Border Style
        /// @param[in]  sToken tLexerToken*
        void BorderStyle(tLexerToken* sToken);

        /// @brief      Mark the current box-shadow as inset.
        void ShadowInset();
        
        /// @brief        Border Style
        /// @param[in]  sUnit tKind
        /// @param[in]  sToken tLexerToken*
        void PushUnit(tKind sUnit,tLexerToken* sToken);

        /// @brief      Format String
        /// @param[in]  sToken tLexerToken*
        /// @param[in]  sPrecision tLexerToken* 
        void FormatString(tLexerToken* sToken,tLexerToken*  sPrecision=nullptr);
        
        void FormatStringMoney(tLexerToken* sToken,tLexerToken* sMoney,tLexerToken* sPrecision=nullptr);
        
		/// @brief		Return m_LemonParser for init done. 
		/// @return		SkLemonFunction
		void* LemonParser();

		/// @brief		Set m_LemonParser for init done. 
		/// @param[in]	sLemonParser void*
		void LemonParser(void* sLemonParser);

		/// @brief		Set compil error true or false.
		/// @param[in]	sValue tBool
		void CompilError(tBool sValue);

		/// @brief		return compil error. 
		/// @param[in]	tBool
		tBool CompilError();

		/// @brief		Set explanation of the error.
        /// @param[in]  sRow tInt
        /// @param[in]  sCol  tInt
		/// @param[in]	sLexerError tString
		void Error(tString sLexerError,tInt sRow,tInt sCol);

        
		/// @brief		Returnf  error.
		/// @return		tString
		tString Error();
        
        /// @brief      Return error Column
        /// @return     tInt
        tInt ErrorColumn();

        /// @brief      Return error Line
        /// @return     tInt
        tInt ErrorLine();

        /// @brief        Return explanation of the error.
        /// @return       tString
        tString ErrorWithDetail();

		/// @brief		For debug on console.
		void Debug();
	};
}
#endif
