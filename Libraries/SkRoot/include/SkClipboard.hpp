//=============================================================================
// SkClipboard  tClipboard
/**
 * @page tClipboard
 * @par
 * @par Interface with clipboard 
 * @par
 * The clipboard carries two contents:
 *   - the payload (Text): the internal JSON or XML of Sker (spreadsheet, Word).
 *     It never goes to the system.
 *   - the plain text (PlainText): what other applications see. It is the only
 *     content sent to the system clipboard.
 * Without a system bridge (unit tests, platforms not written yet) the clipboard
 * stays inside the process.
 */
//==============================================================================
#ifndef SkClipboard_hpp
#define SkClipboard_hpp

#include "SkTypes.hpp"
#include "SkClass.hpp"
namespace SkRoot {
    class tClipboard : public tClass {
        public:
            /// @brief Read the plain text of the system clipboard
            /// @param[out] oText text read
            /// @return true when the system clipboard was read (an empty text is a success)
            typedef tBool (*tReadSystem)(tString& oText);

            /// @brief Write the plain text to the system clipboard
            /// @param[in] sText text to write
            /// @return true when the text was written
            typedef tBool (*tWriteSystem)(const tString& sText);

        private:
            //! Internal payload (JSON or XML of Sker)
            tString m_Text;
            //! Plain text sent to the system
            tString m_Plain;
            //! True when m_Plain belongs to m_Text (set by Set or taken from the system)
            tBool m_HasPlain;

            static tReadSystem s_ReadSystem;
            static tWriteSystem s_WriteSystem;
        public:
            /// @brief Constructor for clipboard
            tClipboard();

            /// @brief Install the bridge to the system clipboard (nullptr removes it)
            /// @param[in] sRead function to read the system text
            /// @param[in] sWrite function to write the system text
            static void System(tReadSystem sRead, tWriteSystem sWrite);

            /// @brief True when a system bridge is installed
            static tBool HasSystem();

            /// @brief Set the internal payload only. The system clipboard is left alone
            ///        and the plain text is reset.
            /// @param[in] sText payload
            void Text(tString sText);

            /// @brief Get the internal payload
            /// @return Payload (JSON or XML of Sker, or plain text coming from the system)
            tString Text();

            /// @brief Copy: set the payload and the plain text, send the plain text to the system
            /// @param[in] sPayload internal payload
            /// @param[in] sPlain text other applications will paste
            void Set(tString sPayload, tString sPlain);

            /// @brief Get the plain text that goes with the payload
            /// @return Plain text, or the payload when no plain text was given
            tString PlainText();

            /// @brief Paste: look at the system clipboard before reading the clipboard.
            ///        When another application changed it, its text replaces the payload and the
            ///        plain text. Nothing changes when the system text is the one this
            ///        clipboard wrote, or when no bridge is installed.
            void Refresh();
    };
}
#endif
