//=============================================================================
// SkXmlNode.hpp
// Element view for tWidget::ReadXML. RapidXML stays inside SkXmlNode.cpp.
//=============================================================================
#ifndef SkXmlNode_hpp
#define SkXmlNode_hpp

#include <SkTypes.hpp>

using namespace SkRoot;

namespace SkUI {

	class tXmlNode {
		public:
			virtual ~tXmlNode() {}

			virtual tString Name() = 0;
			virtual const tChar* Attribute(const tChar* sName) = 0;
			virtual tXmlNode* FirstChild() = 0;
			virtual tXmlNode* Next() = 0;

			// Character data inside the element. Attributes stay on Attribute().
			virtual tString Text() { return ""; }

			tString AttributeString(const tChar* sName) {
				const tChar* wValue = Attribute(sName);
				if (wValue == nullptr) {
					return "";
				}
				return wValue;
			}

			tBool AttributeBool(const tChar* sName, tBool sDefault) {
				const tChar* wValue = Attribute(sName);
				if (wValue == nullptr) {
					return sDefault;
				}
				tString wText(wValue);
				if (wText == "true" || wText == "1") {
					return true;
				}
				if (wText == "false" || wText == "0") {
					return false;
				}
				return sDefault;
			}
	};

	// Owns the RapidXML buffer. Attribute pointers stay valid until this object dies.
	class tXmlDocument {
		struct tImpl;
		tImpl* m_Impl;
		public:
			tXmlDocument();
			~tXmlDocument();

			tBool Parse(const tString& sXml);
			// First element with this name, or null when the document has none.
			tXmlNode* Root(const tChar* sName);
	};

}

#endif
