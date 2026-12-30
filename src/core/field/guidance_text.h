#pragma once
#include <string_view>

namespace field::guidance_text {
// These authored keys describe only the ordinary Confirm contact. They are
// recipe identifiers, so classify them before localization. Choices, timing,
// item use, and other instructions beyond contact remain part of guidance.
inline std::wstring_view instruction(std::wstring_view key, bool contact = true)
{
    if (!contact) return key;
    constexpr std::wstring_view prompts[] = {
        L"Interact.", L"Interact to unlock the door.", L"Talk to {0}.",
        L"Speak to {0} to continue.", L"Talk to the librarian.", L"Read {0}.",
        L"Speak to the boy.", L"Speak to the giant.", L"Speak to the soldier.",
        L"Speak to your ally.", L"Speak to the prisoners to free them.",
        L"Speak to the elder to begin the trial.",
        L"Speak to the sage to obtain the rod.", L"Continue to {0}.",
        L"Examine {0}.", L"Examine the bookshelf.", L"Examine the gravestone",
        L"Examine the painting", L"Examine the statue", L"Examine the switch",
        L"Examine the hidden switch", L"Examine the small opening.",
        L"Examine the crystal.", L"Examine the planter.", L"Examine the urn.",
        L"Examine the waterway.", L"Examine the pendant.", L"Read the diary.",
        L"Read the fallen book.", L"Read the notepad.", L"Open the cell bars.",
        L"Operate {0}.", L"Operate the switch.", L"Open the chest.",
        L"Open the Treasure Chest.", L"Open the chest at the left end of this car.",
        L"Open the chest beside the crates.", L"Open the chest that the moving chest was guarding.",
        L"Open the lower-right chest.", L"Open the upper-left chest.", L"Open the upper-middle chest.",
        L"Talk to {0} to rescue Mog.", L"Collect the item.",
    };
    for (auto prompt : prompts) if (key == prompt) return {};
    return key;
}
}
