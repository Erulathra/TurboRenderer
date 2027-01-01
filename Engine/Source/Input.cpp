#include "Input.h"
#include "String.h"

namespace Turbo
{
	Input* Input::Create(Engine* engine) { return engine->persistentMemory.Allocate<Input>(); }

	void Input::Init(Engine* engine)
	{
		*this = {};
		actionList.Push(); // We treat idx 0 as null.
		MemZero(keyToActionsLookup.values, keyToActionsLookup.Capacity() * sizeof(u32));
	}

	void Input::Shutdown(Engine* engine) {}

	bool Input::OnEvent(Engine* engine, EEventType type, const EventData& eventData) 
	{
		if (type == EEventType::Key)
		{
			if (u32* foundIdx = keyToActionsLookup.Find(eventData.key.key))
			{
				u32 nextIdx = *foundIdx;
				while (nextIdx != 0) 
				{
					const ActionListEntry& action = actionList[nextIdx];
					nextIdx = action.nextIdx;
					engine->PushEvent(
						EEventType::InputAction,
						{
							.inputAction = {
								.name = action.name,
								.action = eventData.key.action,
								.modifier = eventData.key.modifier,
							},
						}
					);
				}

				return true;
			}
		}

		return false; 
	}

	void Input::RegisterAction(Name actionName, EKey binding)
	{
		u32& actionIdx = keyToActionsLookup.FindOrAdd(binding);
		if (actionIdx == 0)
		{
			actionList.Push({.name = actionName});
			actionIdx = actionList.Size() - 1;
		}
		else
		{
			u32 lastIdx = actionIdx;
			while (actionList[lastIdx].nextIdx != 0) 
			{
				lastIdx = actionList[lastIdx].nextIdx;
			}

			actionList.Push({.name = actionName});
			actionList[lastIdx].nextIdx = actionList.Size() - 1;
		}
	}

	LiteralString KeyToString(EKey key)
	{
		switch (key) 
		{
		case EKey::None: return "None";
		case EKey::Space: return "Space";
		case EKey::Apostrophe: return "Apostrophe";
		case EKey::Comma: return "Comma";
		case EKey::Minus: return "Minus";
		case EKey::Period: return "Period";
		case EKey::Slash: return "Slash";
		case EKey::Zero:  return "0";
		case EKey::One:   return "1";
		case EKey::Two:   return "2";
		case EKey::Three: return "3";
		case EKey::Four:  return "4";
		case EKey::Five:  return "5";
		case EKey::Six:   return "6";
		case EKey::Seven: return "7";
		case EKey::Eight: return "8";
		case EKey::Nine:  return "9";
		case EKey::Semicolon: return "Semicolon";
		case EKey::Equal: return "Equal";
		case EKey::A: return "A";
		case EKey::B: return "B";
		case EKey::C: return "C";
		case EKey::D: return "D";
		case EKey::E: return "E";
		case EKey::F: return "F";
		case EKey::G: return "G";
		case EKey::H: return "H";
		case EKey::I: return "I";
		case EKey::J: return "J";
		case EKey::K: return "K";
		case EKey::L: return "L";
		case EKey::M: return "M";
		case EKey::N: return "N";
		case EKey::O: return "O";
		case EKey::P: return "P";
		case EKey::Q: return "Q";
		case EKey::R: return "R";
		case EKey::S: return "S";
		case EKey::T: return "T";
		case EKey::U: return "U";
		case EKey::V: return "V";
		case EKey::W: return "W";
		case EKey::X: return "X";
		case EKey::Y: return "Y";
		case EKey::Z: return "Z";
		case EKey::LeftBracket: return "LeftBracket";
		case EKey::Backslash: return "Backslash";
		case EKey::RightBracket: return "RightBracket";
		case EKey::Tilde: return "Tilde";
		case EKey::World1: return "World1";
		case EKey::World2: return "World2";
		case EKey::Escape: return "Escape";
		case EKey::Enter: return "Enter";
		case EKey::Tab: return "Tab";
		case EKey::Backspace: return "Backspace";
		case EKey::Insert: return "Insert";
		case EKey::Delete: return "Delete";
		case EKey::Right: return "Right";
		case EKey::Left: return "Left";
		case EKey::Down: return "Down";
		case EKey::Up: return "Up";
		case EKey::PageUp: return "PageUp";
		case EKey::PageDown: return "PageDown";
		case EKey::Home: return "Home";
		case EKey::End: return "End";
		case EKey::CapsLock: return "CapsLock";
		case EKey::ScrollLock: return "ScrollLock";
		case EKey::NumLock: return "NumLock";
		case EKey::PrintScreen: return "PrintScreen";
		case EKey::Pause: return "Pause";
		case EKey::F1: return "F1";
		case EKey::F2: return "F2";
		case EKey::F3: return "F3";
		case EKey::F4: return "F4";
		case EKey::F5: return "F5";
		case EKey::F6: return "F6";
		case EKey::F7: return "F7";
		case EKey::F8: return "F8";
		case EKey::F9: return "F9";
		case EKey::F10: return "F10";
		case EKey::F11: return "F11";
		case EKey::F12: return "F12";
		case EKey::F13: return "F13";
		case EKey::F14: return "F14";
		case EKey::F15: return "F15";
		case EKey::F16: return "F16";
		case EKey::F17: return "F17";
		case EKey::F18: return "F18";
		case EKey::F19: return "F19";
		case EKey::F20: return "F20";
		case EKey::F21: return "F21";
		case EKey::F22: return "F22";
		case EKey::F23: return "F23";
		case EKey::F24: return "F24";
		case EKey::F25: return "F25";
		case EKey::NumZero:     return "Num0";
		case EKey::NumOne:      return "Num1";
		case EKey::NumTwo:      return "Num2";
		case EKey::NumThree:    return "Num3";
		case EKey::NumFour:     return "Num4";
		case EKey::NumFive:     return "Num5";
		case EKey::NumSix:      return "Num6";
		case EKey::NumSeven:    return "Num7";
		case EKey::NumEight:    return "Num8";
		case EKey::NumNine:     return "Num9";
		case EKey::NumDecimal:  return "NumDecimal";
		case EKey::NumDivide:   return "NumDivide";
		case EKey::NumMultiply: return "NumMultiply";
		case EKey::NumSubtract: return "NumSubtract";
		case EKey::NumAdd:      return "NumAdd";
		case EKey::NumEnter:    return "NumEnter";
		case EKey::NumEqual:    return "NumEqual";
		case EKey::LeftShift:    return "LeftShift";
		case EKey::LeftControl:  return "LeftControl";
		case EKey::LeftAlt:      return "LeftAlt";
		case EKey::LeftSuper:    return "LeftSuper";
		case EKey::RightShift:   return "RightShift";
		case EKey::RightControl: return "RightControl";
		case EKey::RightAlt:     return "RightAlt";
		case EKey::RightSuper:   return "RightSuper";
		case EKey::Menu: return "Menu";
		case EKey::MouseButtonLeft: return "MouseButtonLeft";
		case EKey::MouseButtonRight: return "MouseButtonRight";
		case EKey::MouseButtonMiddle: return "MouseButtonMiddle";
		case EKey::MouseButton4: return "MouseButton4";
		case EKey::MouseButton5: return "MouseButton5";
		case EKey::MouseButton6: return "MouseButton6";
		case EKey::MouseButton7: return "MouseButton7";
		case EKey::MouseButton8: return "MouseButton8";
		default: break;
		}

		return "Unknown";
	}

	LiteralString KeyActionToString(EKeyAction action)
	{
		switch (action)
		{
		case EKeyAction::None: return "None";
		case EKeyAction::Press: return "Press";
		case EKeyAction::Repeat: return "Repeat";
		case EKeyAction::Release: return "Release";
		default: break;
		}

		return "Unknown";
	}

	static LiteralString ModEnumToString(EKeyMod mods)
	{
		switch (mods)
		{
		case EKeyMod::None: return "None";
		case EKeyMod::Shift: return "Shift";
		case EKeyMod::Control: return "Control";
		case EKeyMod::Alt: return "Alt";
		default: break;
		}

		return "Unknown";
	}

	void KeyModsToString(EKeyMod mods, StringBuilder& builder) 
	{
		String::EnumFlagsToString(builder, mods, ModEnumToString);
	}
}
