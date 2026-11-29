//=============================================================================
// SkWordXML
// Rich text as XML: paragraphs and runs with their word format.
// The same fragment is the clipboard copy and a child of an editor in an
// application file (layout.xml). RapidXML stays inside SkWordXML.cpp.
//=============================================================================
#ifndef SkWordXML_hpp
#define SkWordXML_hpp

#include "SkWord.hpp"

namespace SkUI {
	class tXmlNode;
}

namespace SkWord {

	class tWordXml {
		public:
			/// @brief      Whole document, without the end-of-text marker.
			/// @param[in]  sWord tWordProcess*
			/// @return     <word> fragment, or <word/> when there is nothing to write
			static tString Write(tWordProcess* sWord);

			/// @brief      Selection [sBegin, sEnd), end excluded, either order.
			/// @param[in]  sWord tWordProcess*
			/// @param[in]  sBegin tCursorWord
			/// @param[in]  sEnd tCursorWord
			/// @return     <word> fragment, or empty when the range has nothing
			static tString Write(tWordProcess* sWord, tCursorWord sBegin, tCursorWord sEnd);

			/// @brief      Text of the selection without any format, for other applications.
			///             A return becomes a line break, a tab stays a tab.
			/// @param[in]  sWord tWordProcess*
			/// @param[in]  sBegin tCursorWord
			/// @param[in]  sEnd tCursorWord
			/// @return     plain UTF-8 text, empty when the range has nothing
			static tString PlainText(tWordProcess* sWord, tCursorWord sBegin, tCursorWord sEnd);

			/// @brief      Parse a <word> or <p> fragment. Caller owns the paragraphs
			///             until they are handed to ReplaceParagraphs or deleted.
			/// @param[in]  sXml tString
			/// @param[out] sOut tParagraphVector
			/// @param[in]  sDefault missing format fields are taken from this face
			/// @return     true when at least one paragraph was added
			static tBool Read(const tString& sXml, tParagraphVector& sOut, tWordFormat* sDefault);

			/// @brief      Read <p> children of a widget node, or the node itself when it is <p>.
			/// @param[in]  sNode SkUI::tXmlNode*
			/// @param[out] sOut tParagraphVector
			/// @param[in]  sDefault tWordFormat*
			/// @return     true when at least one paragraph was added
			static tBool Read(SkUI::tXmlNode* sNode, tParagraphVector& sOut, tWordFormat* sDefault);
	};

}

#endif
