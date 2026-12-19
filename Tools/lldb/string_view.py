import lldb

def StringView_Summary(valobj, internal_dict):
	data_value = valobj.GetChildMemberWithName("data")
	size_value = valobj.GetChildMemberWithName("size")
	if not data_value.IsValid() or not size_value.IsValid():
		return ""

	size = size_value.GetValueAsUnsigned(0)
	if size == 0:
		return '""'

	address = data_value.GetValueAsUnsigned(0)
	if address == 0:
		return "<null>"

	process = valobj.GetProcess()
	error = lldb.SBError()
	raw = process.ReadMemory(address, size, error)
	if not error.Success() or raw is None:
		return "<unreadable>"

	return repr(raw.decode("utf-8", errors="replace"))


def __lldb_init_module(debugger, internal_dict):
	type_regex = r"^(const )?Turbo::StringView$"
	debugger.HandleCommand(
		f'type summary add -x "{type_regex}" --python-function '
		f"{__name__}.StringView_Summary"
	)
