// check-sources: text.cpp ui/navigation_buffer.cpp
// Actual focus detour and renderer reader exercised with in-memory native-shaped rows.
#define main retained_party_main
#include "party_esper_check.cpp"
#undef main
#include "../src/core/shop/shop_patches.cpp"

namespace shop_fixture {
void* controller = nullptr;
std::wstring cached_price;
void native_description(void*, void*, const void*) {}
void* canvas(void* text, const void*) { return fixture::get(*static_cast<fixture::Node*>(text), "canvas"); }
bool culled(void* canvas, const void*) { return static_cast<fixture::Node*>(canvas)->id != 0; }
float alpha(void* canvas, const void*) { return static_cast<fixture::Node*>(canvas)->alpha; }
}
namespace menu_state { void reset_all() {} }
namespace dedup {
bool index(const char* key, int64_t value, Scope scope) { return text(key, std::to_wstring(value), scope); }
}
namespace ffpr::shop {
void* cached_or_find_controller() { return shop_fixture::controller; }
void set_cached_controller(void* controller) { shop_fixture::controller = controller; }
int current_state(void* controller) { return static_cast<fixture::Node*>(controller)->command; }
void set_shop_menu_active(bool) {}
bool is_in_magic_slot_selection() { return false; }
void set_in_magic_slot_selection(bool) {}
bool entered_equipment_submenu() { return false; }
void set_entered_equipment_submenu(bool) {}
void clear_state() {}
void magic_reset_state() {}
void set_last_item(const std::wstring&, const std::wstring& price, int, int) { shop_fixture::cached_price = price; }
void* master_get_data(ref::Class&, int) { return nullptr; }
std::wstring description_from_ui() { return L"A chemist's mixing ingredient."; }
std::wstring strip_icon_markup(std::wstring_view value) { return text::clean(value); }
bool live(void* owner, ref::Class&) { return unity::alive(owner); }
}

int main()
{
    using namespace fixture;
    using namespace ffpr::shop;
    fixture::game = game::Id::FF5;
    Node controller, wrapper, list, cursor, row, view, icon, canvas;
    Node name = make_text(L"Dragon Fang"), stock = make_text(L"16"), price = make_text(L"2500");
    List rows{&row};
    set(controller, "listController", &wrapper);
    set(wrapper, "listController", &list);
    set(list, "selectCursor", &cursor);
    set(list, "productContentList", &rows);
    set(row, "shopListItemContentView", &view);
    set(row, "iconTextView", &icon);
    set(icon, "nameText", &name);
    set(view, "haveText", &stock);
    set(view, "priceText", &price);
    set(stock, "canvas", &canvas);
    set(price, "canvas", &canvas);
    cursor.id = 0;
    canvas.id = 1;
    autodetail = false;
    shop_fixture::controller = &controller;
    o_SetDescription = &shop_fixture::native_description;
    extra_methods["get_canvasRenderer"] = reinterpret_cast<void*>(&shop_fixture::canvas);
    extra_methods["get_cull"] = reinterpret_cast<void*>(&shop_fixture::culled);
    extra_methods["GetInheritedAlpha"] = reinterpret_cast<void*>(&shop_fixture::alpha);
    extra_methods["GetAlpha"] = reinterpret_cast<void*>(&shop_fixture::alpha);
    int failures = 0;
    auto expect = [&](bool passed, const char* reason) {
        if (!passed) { ++failures; std::printf("FAIL %s\n", reason); }
    };
    auto focus = [&](int state) {
        controller.command = state;
        dedup::reset(kItemCtx);
        spoken.clear();
        d_SetDescription(&controller, nullptr, nullptr);
    };

    expect(displayed::text(&price).empty(), "ordinary UI reads still reject a clipped cell");
    focus(STATE_SELECT_SELL_ITEM);
    expect(spoken == std::vector<std::wstring>{L"Dragon Fang. 16 owned. 2500 gil"}, "Sell reads item, stock, price during native scroll");
    expect(shop_fixture::cached_price == L"2500", "unit price remains raw in the trade cache");
    stock.value = L"0";
    price.value = L"3000";
    focus(STATE_SELECT_PRODUCT);
    expect(spoken == std::vector<std::wstring>{L"Dragon Fang. 0 owned. 3000 gil"}, "Buy keeps the displayed zero ownership count");
    name.value = L"Fire";
    stock.active = false;
    focus(STATE_SELECT_PRODUCT);
    expect(spoken == std::vector<std::wstring>{L"Fire. 3000 gil"}, "Buy omits a spell's hidden stock cell");
    stock.active = true;
    canvas.alpha = 0;
    focus(STATE_SELECT_PRODUCT);
    expect(spoken == std::vector<std::wstring>{L"Fire"}, "a transparent numeric cell stays silent");
    canvas.alpha = 1;
    autodetail = true;
    name.value = L"Dragon Fang";
    stock.value = L"10";
    focus(STATE_SELECT_SELL_ITEM);
    expect(spoken == std::vector<std::wstring>{L"Dragon Fang. 10 owned. 3000 gil. A chemist's mixing ingredient."}, "Autodetail follows displayed ownership and price");
    focus(STATE_SELECT_COMMAND);
    expect(spoken.empty(), "shop command focus cannot read item cells");
    canvas.id = 0;
    autodetail = false;
    for (const auto title : {game::Id::FF1, game::Id::FF2, game::Id::FF3, game::Id::FF4, game::Id::FF6}) {
        fixture::game = title;
        stock.value = L"0";
        focus(STATE_SELECT_PRODUCT);
        expect(spoken == std::vector<std::wstring>{L"Dragon Fang. 0 owned. 3000"}, "Buy speaks the displayed zero in the other titles");
        stock.value = L"10";
        focus(STATE_SELECT_SELL_ITEM);
        expect(spoken == std::vector<std::wstring>{L"Dragon Fang. 10 owned. 3000"}, "Sell speaks displayed ownership in the other titles");
        stock.active = false;
        focus(STATE_SELECT_PRODUCT);
        expect(spoken == std::vector<std::wstring>{L"Dragon Fang. 3000"}, "A hidden stock cell still stays silent");
        stock.active = true;
    }
    expect(wrong == 0, "shop list reads stay on the UI owner");
    std::printf("All six shop Buy and Sell focused rows: %d failures\n", failures);
    return failures ? 1 : 0;
}
