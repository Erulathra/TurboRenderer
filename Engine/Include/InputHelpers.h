#pragma once

namespace Turbo
{
	enum struct EKey : u8
	{
		None,

		Space,
		Apostrophe,
		Comma,
		Minus,
		Period,
		Slash,

		Zero,
		One,
		Two,
		Three,
		Four,
		Five,
		Six,
		Seven,
		Eight,
		Nine,
		Semicolon,
		Equal,

		A,
		B,
		C,
		D,
		E,
		F,
		G,
		H,
		I,
		J,
		K,
		L,
		M,
		N,
		O,
		P,
		Q,
		R,
		S,
		T,
		U,
		V,
		W,
		X,
		Y,
		Z,

		LeftBracket,
		Backslash,
		RightBracket,
		Tilde,
		World1,
		World2,

		Escape,
		Enter,
		Tab,
		Backspace,
		Insert,
		Delete,

		Right,
		Left,
		Down,
		Up,

		PageUp,
		PageDown,
		Home,
		End,
		CapsLock,
		ScrollLock,
		NumLock,
		PrintScreen,
		Pause,

		F1,
		F2,
		F3,
		F4,
		F5,
		F6,
		F7,
		F8,
		F9,
		F10,
		F11,
		F12,
		F13,
		F14,
		F15,
		F16,
		F17,
		F18,
		F19,
		F20,
		F21,
		F22,
		F23,
		F24,
		F25,

		NumZero,
		NumOne,
		NumTwo,
		NumThree,
		NumFour,
		NumFive,
		NumSix,
		NumSeven,
		NumEight,
		NumNine,
		NumDecimal,
		NumDivide,
		NumMultiply,
		NumSubtract,
		NumAdd,
		NumEnter,
		NumEqual,

		LeftShift,
		LeftControl,
		LeftAlt,
		LeftSuper,

		RightShift,
		RightControl,
		RightAlt,
		RightSuper,

		Menu,

		MouseButton1,
		MouseButton2,
		MouseButton3,
		MouseButton4,
		MouseButton5,
		MouseButton6,
		MouseButton7,
		MouseButton8,

		MouseButtonLeft = MouseButton1,
		MouseButtonRight = MouseButton2,
		MouseButtonMiddle = MouseButton3,

		// TODO(SS): Gamepad
	};

	enum struct EKeyAction : u8
	{
		None,
		Press,
		Repeat,
		Release
	};

	enum struct EKeyMod : u8
	{
		None = 0,
		Shift = 1 << 0,
		Control = 1 << 1,
		Alt = 1 << 2,
	};
	DEFINE_ENUM_OPERATORS(EKeyMod)

	struct StringBuilder;

	extern LiteralString KeyToString(EKey key);
	extern LiteralString KeyActionToString(EKeyAction action);
	extern void KeyModsToString(EKeyMod mods, StringBuilder& builder);
} // namespace Turbo
