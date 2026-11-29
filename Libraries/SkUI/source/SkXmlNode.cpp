//=============================================================================
// SkXmlNode.cpp
// RapidXML adapter. Widgets only see tXmlNode.
//=============================================================================
#include "SkXmlNode.hpp"

#include "rapidxml.hpp"

#include <iostream>
#include <vector>

namespace SkUI {

	namespace {

		// Skips text and comments. ReadXML only sees elements.
		class tRapidXmlNode : public tXmlNode {
			rapidxml::xml_node<>* m_Node;
			tRapidXmlNode* m_Child;
			tRapidXmlNode* m_Next;
			tBool m_ChildBuilt;
			tBool m_NextBuilt;

			static rapidxml::xml_node<>* NextElement(rapidxml::xml_node<>* sNode) {
				while (sNode != nullptr && sNode->type() != rapidxml::node_element) {
					sNode = sNode->next_sibling();
				}
				return sNode;
			}

			public:
				explicit tRapidXmlNode(rapidxml::xml_node<>* sNode)
					: m_Node(sNode), m_Child(nullptr), m_Next(nullptr), m_ChildBuilt(false), m_NextBuilt(false) {}

				~tRapidXmlNode() override {
					delete m_Child;
					delete m_Next;
				}

				tString Name() override {
					if (m_Node == nullptr || m_Node->name() == nullptr) {
						return "";
					}
					return m_Node->name();
				}

				const tChar* Attribute(const tChar* sName) override {
					if (m_Node == nullptr) {
						return nullptr;
					}
					rapidxml::xml_attribute<>* wAttribute = m_Node->first_attribute(sName);
					if (wAttribute == nullptr) {
						return nullptr;
					}
					return wAttribute->value();
				}

				tXmlNode* FirstChild() override {
					if (!m_ChildBuilt) {
						m_ChildBuilt = true;
						rapidxml::xml_node<>* wChild = (m_Node != nullptr) ? m_Node->first_node() : nullptr;
						wChild = NextElement(wChild);
						if (wChild != nullptr) {
							m_Child = new tRapidXmlNode(wChild);
						}
					}
					return m_Child;
				}

				tString Text() override {
					tString wText;
					if (m_Node == nullptr) {
						return wText;
					}
					for (rapidxml::xml_node<>* wChild = m_Node->first_node(); wChild != nullptr; wChild = wChild->next_sibling()) {
						if (wChild->type() != rapidxml::node_data && wChild->type() != rapidxml::node_cdata) {
							continue;
						}
						if (wChild->value() != nullptr) {
							wText += wChild->value();
						}
					}
					return wText;
				}

				tXmlNode* Next() override {
					if (!m_NextBuilt) {
						m_NextBuilt = true;
						rapidxml::xml_node<>* wNext = (m_Node != nullptr) ? m_Node->next_sibling() : nullptr;
						wNext = NextElement(wNext);
						if (wNext != nullptr) {
							m_Next = new tRapidXmlNode(wNext);
						}
					}
					return m_Next;
				}
		};

	}

	struct tXmlDocument::tImpl {
		std::vector<tChar> m_Buffer;
		rapidxml::xml_document<> m_Document;
		tRapidXmlNode* m_Root;

		tImpl() : m_Root(nullptr) {}
		~tImpl() { delete m_Root; }
	};

	tXmlDocument::tXmlDocument() : m_Impl(new tImpl()) {}

	tXmlDocument::~tXmlDocument() {
		delete m_Impl;
	}

	tBool tXmlDocument::Parse(const tString& sXml) {
		delete m_Impl->m_Root;
		m_Impl->m_Root = nullptr;
		m_Impl->m_Document.clear();
		m_Impl->m_Buffer.assign(sXml.begin(), sXml.end());
		m_Impl->m_Buffer.push_back('\0');
		try {
			m_Impl->m_Document.parse<0>(m_Impl->m_Buffer.data());
		} catch (const rapidxml::parse_error& wError) {
			std::cerr << "SkUI: XML parse failed " << wError.what() << std::endl;
			return false;
		}
		return true;
	}

	tXmlNode* tXmlDocument::Root(const tChar* sName) {
		if (m_Impl->m_Root != nullptr) {
			return m_Impl->m_Root;
		}
		rapidxml::xml_node<>* wNode = m_Impl->m_Document.first_node(sName);
		if (wNode == nullptr) {
			return nullptr;
		}
		m_Impl->m_Root = new tRapidXmlNode(wNode);
		return m_Impl->m_Root;
	}

}
