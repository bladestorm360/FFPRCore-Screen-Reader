#pragma once
#include <string>

namespace ui::name_input {
// Called by the existing rendered name popup readers on the UI owner.
std::wstring opening_line(void* popup, std::wstring description);
void popup_closed(void* popup);
}
