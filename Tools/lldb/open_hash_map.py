import lldb


def format_value(value):
	value = value.GetNonSyntheticValue()

	summary = value.GetSummary()
	if summary:
		return summary

	text = value.GetValue()
	if text is not None:
		return text

	num_children = value.GetNumChildren()
	if num_children == 0:
		return "?"

	children = []
	for index in range(num_children):
		child = value.GetChildAtIndex(index)
		child_name = child.GetName()
		child_text = format_value(child)
		children.append(f"{child_name}={child_text}" if child_name else child_text)

	return "{" + ", ".join(children) + "}"


class TOpenHashMap_SyntheticChildrenProvider:
	def __init__(self, valobj, internal_dict):
		self.valobj = valobj
		self.values = None
		self.value_type = None
		self.entries = []
		self.update()

	def update(self):
		valobj = self.valobj.GetNonSyntheticValue()
		keys = valobj.GetChildMemberWithName("keys")
		values = valobj.GetChildMemberWithName("values")
		used_slots = valobj.GetChildMemberWithName("usedSlots")

		self.values = values
		self.value_type = None
		self.entries = []

		if not keys.IsValid() or not values.IsValid() or not used_slots.IsValid():
			return

		bit_data = used_slots.GetChildMemberWithName("data")
		value_type = values.GetType().GetArrayElementType()
		if not bit_data.IsValid() or not value_type.IsValid():
			return

		self.value_type = value_type
		capacity = keys.GetNumChildren()

		for word_index in range(bit_data.GetNumChildren()):
			word = bit_data.GetChildAtIndex(word_index).GetValueAsUnsigned(0)
			while word:
				bit_index = (word & -word).bit_length() - 1
				slot = word_index * 32 + bit_index
				word &= word - 1
				if slot >= capacity:
					continue

				key = keys.GetChildAtIndex(slot)
				name = f"[{format_value(key)}]"
				self.entries.append((name, slot))

	def num_children(self):
		return len(self.entries)

	def get_child_at_index(self, index):
		if index < 0 or index >= len(self.entries):
			return None

		name, slot = self.entries[index]
		offset = slot * self.value_type.GetByteSize()
		value = self.values.CreateChildAtOffset(name, offset, self.value_type)
		if value.IsValid():
			return value
		return self.values.GetChildAtIndex(slot)

	def get_child_index(self, name):
		for index, (entry_name, _) in enumerate(self.entries):
			if entry_name == name or entry_name == f"[{name}]":
				return index
		return None


def TOpenHashMap_Summary(valobj, internal_dict):
	valobj = valobj.GetNonSyntheticValue()
	num_elements = valobj.GetChildMemberWithName("numElements")
	if not num_elements.IsValid():
		return "TOpenHashMap"
	return f"TOpenHashMap[{num_elements.GetValueAsUnsigned(0)}]"


def __lldb_init_module(debugger, internal_dict):
	type_regex = r"^(const )?Turbo::TOpenHashMap<.+>$"

	debugger.HandleCommand(
		f'type synthetic add -x "{type_regex}" --python-class '
		f"{__name__}.TOpenHashMap_SyntheticChildrenProvider"
	)
	debugger.HandleCommand(
		f'type summary add -x "{type_regex}" --python-function '
		f"{__name__}.TOpenHashMap_Summary"
	)
