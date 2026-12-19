import lldb

class TStaticStack_SyntheticChildrenProvider:
	def __init__(self, valobj, internal_dict):
		self.valobj = valobj
		self.data = None
		self.size = 0
		self.update()

	def update(self):
		valobj = self.valobj.GetNonSyntheticValue()
		size_value = valobj.GetChildMemberWithName("size")
		data_value = valobj.GetChildMemberWithName("data")

		self.data = data_value

		if not size_value.IsValid() or not data_value.IsValid():
			self.size = 0
			return

		self.size = size_value.GetValueAsUnsigned(0)

	def num_children(self):
		return self.size

	def get_child_at_index(self, index):
		return self.data.GetChildAtIndex(index)

	def get_child_index(self, name):
		try:
			return int(name.lstrip('[').rstrip(']'))
		except:
			return None


def TStaticStack_Summary(valobj, internal_dict):
	valobj = valobj.GetNonSyntheticValue()
	size_value = valobj.GetChildMemberWithName("size")
	return f"TStaticStack[{size_value.GetValueAsUnsigned(0)}]"


def __lldb_init_module(debugger, internal_dict):
	type_regex = r"^(const )?TStaticStack<.+>$"

	debugger.HandleCommand(
		f'type synthetic add -x "{type_regex}" --python-class '
		f"{__name__}.TStaticStack_SyntheticChildrenProvider"
	)
	debugger.HandleCommand(
		f'type summary add -x "{type_regex}" --python-function '
		f"{__name__}.TStaticStack_Summary"
	)