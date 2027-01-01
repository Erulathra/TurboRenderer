#pragma once

#include "InputHelpers.h"
#include "GLFW/glfw3.h"

namespace Turbo
{
	inline EKey ToTurboKey(i32 GLFWKey)
	{
		switch (GLFWKey) 
		{
			case GLFW_KEY_SPACE: return EKey::Space;
			case GLFW_KEY_APOSTROPHE: return EKey::Apostrophe;
			case GLFW_KEY_COMMA: return EKey::Comma;
			case GLFW_KEY_MINUS: return EKey::Minus;
			case GLFW_KEY_PERIOD: return EKey::Period;
			case GLFW_KEY_SLASH: return EKey::Slash;
			case GLFW_KEY_0: return EKey::Zero;
			case GLFW_KEY_1: return EKey::One;
			case GLFW_KEY_2: return EKey::Two;
			case GLFW_KEY_3: return EKey::Three;
			case GLFW_KEY_4: return EKey::Four;
			case GLFW_KEY_5: return EKey::Five;
			case GLFW_KEY_6: return EKey::Six;
			case GLFW_KEY_7: return EKey::Seven;
			case GLFW_KEY_8: return EKey::Eight;
			case GLFW_KEY_9: return EKey::Nine;
			case GLFW_KEY_SEMICOLON: return EKey::Semicolon;
			case GLFW_KEY_EQUAL: return EKey::Equal;
			case GLFW_KEY_A: return EKey::A;
			case GLFW_KEY_B: return EKey::B;
			case GLFW_KEY_C: return EKey::C;
			case GLFW_KEY_D: return EKey::D;
			case GLFW_KEY_E: return EKey::E;
			case GLFW_KEY_F: return EKey::F;
			case GLFW_KEY_G: return EKey::G;
			case GLFW_KEY_H: return EKey::H;
			case GLFW_KEY_I: return EKey::I;
			case GLFW_KEY_J: return EKey::J;
			case GLFW_KEY_K: return EKey::K;
			case GLFW_KEY_L: return EKey::L;
			case GLFW_KEY_M: return EKey::M;
			case GLFW_KEY_N: return EKey::N;
			case GLFW_KEY_O: return EKey::O;
			case GLFW_KEY_P: return EKey::P;
			case GLFW_KEY_Q: return EKey::Q;
			case GLFW_KEY_R: return EKey::R;
			case GLFW_KEY_S: return EKey::S;
			case GLFW_KEY_T: return EKey::T;
			case GLFW_KEY_U: return EKey::U;
			case GLFW_KEY_V: return EKey::V;
			case GLFW_KEY_W: return EKey::W;
			case GLFW_KEY_X: return EKey::X;
			case GLFW_KEY_Y: return EKey::Y;
			case GLFW_KEY_Z: return EKey::Z;
			case GLFW_KEY_LEFT_BRACKET: return EKey::LeftBracket;
			case GLFW_KEY_BACKSLASH: return EKey::Backslash;
			case GLFW_KEY_RIGHT_BRACKET: return EKey::RightBracket;
			case GLFW_KEY_GRAVE_ACCENT: return EKey::Tilde;
			case GLFW_KEY_WORLD_1: return EKey::World1;
			case GLFW_KEY_WORLD_2: return EKey::World2;
			case GLFW_KEY_ESCAPE: return EKey::Escape;
			case GLFW_KEY_ENTER: return EKey::Enter;
			case GLFW_KEY_TAB: return EKey::Tab;
			case GLFW_KEY_BACKSPACE: return EKey::Backspace;
			case GLFW_KEY_INSERT: return EKey::Insert;
			case GLFW_KEY_DELETE: return EKey::Delete;
			case GLFW_KEY_RIGHT: return EKey::Right;
			case GLFW_KEY_LEFT: return EKey::Left;
			case GLFW_KEY_DOWN: return EKey::Down;
			case GLFW_KEY_UP: return EKey::Up;
			case GLFW_KEY_PAGE_UP: return EKey::PageUp;
			case GLFW_KEY_PAGE_DOWN: return EKey::PageDown;
			case GLFW_KEY_HOME: return EKey::Home;
			case GLFW_KEY_END: return EKey::End;
			case GLFW_KEY_CAPS_LOCK: return EKey::CapsLock;
			case GLFW_KEY_SCROLL_LOCK: return EKey::ScrollLock;
			case GLFW_KEY_NUM_LOCK: return EKey::NumLock;
			case GLFW_KEY_PRINT_SCREEN: return EKey::PrintScreen;
			case GLFW_KEY_PAUSE: return EKey::Pause;
			case GLFW_KEY_F1: return EKey::F1;
			case GLFW_KEY_F2: return EKey::F2;
			case GLFW_KEY_F3: return EKey::F3;
			case GLFW_KEY_F4: return EKey::F4;
			case GLFW_KEY_F5: return EKey::F5;
			case GLFW_KEY_F6: return EKey::F6;
			case GLFW_KEY_F7: return EKey::F7;
			case GLFW_KEY_F8: return EKey::F8;
			case GLFW_KEY_F9: return EKey::F9;
			case GLFW_KEY_F10: return EKey::F10;
			case GLFW_KEY_F11: return EKey::F11;
			case GLFW_KEY_F12: return EKey::F12;
			case GLFW_KEY_F13: return EKey::F13;
			case GLFW_KEY_F14: return EKey::F14;
			case GLFW_KEY_F15: return EKey::F15;
			case GLFW_KEY_F16: return EKey::F16;
			case GLFW_KEY_F17: return EKey::F17;
			case GLFW_KEY_F18: return EKey::F18;
			case GLFW_KEY_F19: return EKey::F19;
			case GLFW_KEY_F20: return EKey::F20;
			case GLFW_KEY_F21: return EKey::F21;
			case GLFW_KEY_F22: return EKey::F22;
			case GLFW_KEY_F23: return EKey::F23;
			case GLFW_KEY_F24: return EKey::F24;
			case GLFW_KEY_F25: return EKey::F25;
			case GLFW_KEY_KP_0: return EKey::NumZero;
			case GLFW_KEY_KP_1: return EKey::NumOne;
			case GLFW_KEY_KP_2: return EKey::NumTwo;
			case GLFW_KEY_KP_3: return EKey::NumThree;
			case GLFW_KEY_KP_4: return EKey::NumFour;
			case GLFW_KEY_KP_5: return EKey::NumFive;
			case GLFW_KEY_KP_6: return EKey::NumSix;
			case GLFW_KEY_KP_7: return EKey::NumSeven;
			case GLFW_KEY_KP_8: return EKey::NumEight;
			case GLFW_KEY_KP_9: return EKey::NumNine;
			case GLFW_KEY_KP_DECIMAL: return EKey::NumDecimal;
			case GLFW_KEY_KP_DIVIDE: return EKey::NumDivide;
			case GLFW_KEY_KP_MULTIPLY: return EKey::NumMultiply;
			case GLFW_KEY_KP_SUBTRACT: return EKey::NumSubtract;
			case GLFW_KEY_KP_ADD: return EKey::NumAdd;
			case GLFW_KEY_KP_ENTER: return EKey::NumEnter;
			case GLFW_KEY_KP_EQUAL: return EKey::NumEqual;
			case GLFW_KEY_LEFT_SHIFT: return EKey::LeftShift;
			case GLFW_KEY_LEFT_CONTROL: return EKey::LeftControl;
			case GLFW_KEY_LEFT_ALT: return EKey::LeftAlt;
			case GLFW_KEY_LEFT_SUPER: return EKey::LeftSuper;
			case GLFW_KEY_RIGHT_SHIFT: return EKey::RightShift;
			case GLFW_KEY_RIGHT_CONTROL: return EKey::RightControl;
			case GLFW_KEY_RIGHT_ALT: return EKey::RightAlt;
			case GLFW_KEY_RIGHT_SUPER: return EKey::RightSuper;
			case GLFW_KEY_MENU: return EKey::Menu;
			default: break;
		}

		return EKey::None;
	}

	inline EKey ToTurboMouseButton(i32 GLFWButton)
	{
		switch (GLFWButton)
		{
			case GLFW_MOUSE_BUTTON_1: return EKey::MouseButton1;
			case GLFW_MOUSE_BUTTON_2: return EKey::MouseButton2;
			case GLFW_MOUSE_BUTTON_3: return EKey::MouseButton3;
			case GLFW_MOUSE_BUTTON_4: return EKey::MouseButton4;
			case GLFW_MOUSE_BUTTON_5: return EKey::MouseButton5;
			case GLFW_MOUSE_BUTTON_6: return EKey::MouseButton6;
			case GLFW_MOUSE_BUTTON_7: return EKey::MouseButton7;
			case GLFW_MOUSE_BUTTON_8: return EKey::MouseButton8;
			default: break;
		}

		return EKey::None;
	}

	inline EKeyAction ToTurboKeyAction(i32 action)
	{
		switch (action) 
		{
			case GLFW_PRESS: return EKeyAction::Press;
			case GLFW_REPEAT: return EKeyAction::Repeat;
			case GLFW_RELEASE: return EKeyAction::Release;
		}

		return EKeyAction::None;
	}

	inline EKeyMod ToTurboKeyMod(i32 mods)
	{
		EKeyMod result = EKeyMod::None;

		if ((mods & GLFW_MOD_SHIFT) != 0)   { result |= EKeyMod::Shift; }
		if ((mods & GLFW_MOD_ALT) != 0)     { result |= EKeyMod::Alt; }
		if ((mods & GLFW_MOD_CONTROL) != 0) { result |= EKeyMod::Control; }

		return result;
	}
}
