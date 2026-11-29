//=============================================================================
// SkKeyboardMac.hpp
// The character a key really types on macOS when Option is held.
// sk_app reports the key without its modifiers (charactersIgnoringModifiers),
// so Option+( arrives as "(" where the keyboard layout types "{". The window
// asks this bridge for the typed character (SkKeyboardMac.mm).
//=============================================================================
#ifndef SkKeyboardMac_hpp
#define SkKeyboardMac_hpp

#include "SkTypes.hpp"

using namespace SkRoot;

namespace SkUI {

#if defined(__APPLE__)

	/// @brief Watch the key presses of the application to remember what each one types.
	///        Safe to call twice. Call it once the window exists.
	void InstallMacKeyCharacters();

	/// @brief The character typed by the key press that sk_app is reporting, when it is not
	///        sBase (the same key without modifiers).
	/// @param sBase   character reported by sk_app
	/// @param sTyped  character of the layout, with Option applied
	/// @return        true when sTyped replaces sBase. False for a dead key, a function key,
	///                or when the press is not the one sBase comes from.
	tBool MacTypedCharacter(tInt sBase, tInt& sTyped);

#endif

}

#endif
