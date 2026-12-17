/// CppSeparate IntType show_message_ext(StringType, StringType, StringType, StringType, StringType)
/// @desc Shows 3 buttons with custom text, returns the ID of the button pressed. Pressing X will act as button3.

function show_message_ext(title, text, button1, button2, button3)
{
	return question(text) ? 0 : 1
}

// Keep the non-native fallback, and make every native unsaved-work prompt use the modern dialog.
function motionforge_confirm_changes(title, message, save, discard, cancel)
{
    if (is_cpp()) return motionforge_confirm_dialog(title, message, save, discard, cancel);
    return show_message_ext(title, message, save, discard, cancel)
}

