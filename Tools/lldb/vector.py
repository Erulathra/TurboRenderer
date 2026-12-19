import lldb


def TVec_Summary(valobj, internal_dict):
	valobj = valobj.GetNonSyntheticValue()

	components = []
	for name in ("x", "y", "z", "w"):
		child = valobj.GetChildMemberWithName(name)
		if not child.IsValid():
			continue
		components.append(child.GetValue() or child.GetSummary() or "?")

	return f"({', '.join(components)})"


def __lldb_init_module(debugger, internal_dict):
	type_regex = r"^(const )?Turbo::TVec[234]<.+>$"
	debugger.HandleCommand(
		f'type summary add -x "{type_regex}" --python-function '
		f"{__name__}.TVec_Summary"
	)
