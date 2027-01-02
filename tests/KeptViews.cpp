// Controls that read other controls are kept while their own expressions come out the same.
#include <jsonui/jsonui.hpp>

#include <algorithm>
#include <iostream>
#include <string>

using namespace jsonui;

#define CHECK(condition)                                                                                     \
    do {                                                                                                     \
        if (!(condition)) {                                                                                  \
            std::cerr << "line " << __LINE__ << ": " #condition "\n";                                        \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (false)

namespace {
constexpr int kBoards = 20;

bool Shown(const frame& scene, std::string_view name) {
    return std::ranges::any_of(scene.controls, [&](const auto& node) { return node.id == name; });
}

std::string Text(const frame& scene, std::string_view name) {
    const auto it = std::ranges::find_if(scene.controls, [&](const auto& node) { return node.id == name; });
    return it == scene.controls.end() ? "(missing)" : it->text;
}

// A control that holds the title of the server, and boards that each wait for a title of their own.
std::string Page() {
    std::string page = R"J({"namespace":"kept","page":{"type":"screen","controls":[
        {"parser":{"type":"panel","size":[0,0],"bindings":[{"binding_name":"#title","binding_name_override":"#raw"}]}},
        {"rows":{"type":"stack_panel","size":[100,"100%c"],"collection_name":"rows",
            "factory":{"name":"rows","control_name":"kept.row"},
            "bindings":[{"binding_name":"#rows","binding_name_override":"#collection_length"}]}},
        {"echo":{"type":"label","text":"#said","bindings":[
            {"binding_type":"view","source_control_name":"parser","source_property_name":"#raw","target_property_name":"#said"}]}},
        {"fallback":{"type":"label","text":"#said","bindings":[
            {"binding_type":"view","source_control_name":"parser","source_property_name":"#elsewhere","target_property_name":"#said"}]}})J";
    for (int i = 0; i < kBoards; ++i) {
        const auto n = std::to_string(i);
        page += R"J(,{"board)J" + n + R"J(":{"type":"panel","size":[10,10],"bindings":[
            {"binding_type":"view","source_control_name":"parser",
             "source_property_name":"(not ((#raw - 'board)J" + n + R"J(:') = #raw))","target_property_name":"#visible"}],
            "controls":[{"fill)J" + n + R"J(":{"type":"image","texture":"textures/ui/Black","size":["100%","100%"]}}]}})J";
    }
    return page + R"J(]},"row":{"type":"panel","size":["100%",10]}})J";
}
}

int main() {
    context ctx;
    value document;
    std::string error;
    CHECK(value::Parse(Page(), document, error));
    auto screen = ctx.create_document(document, "kept.page");
    const extent view{320, 180};

    screen.set("#title", value(std::string("hello")));
    screen.layout(view);
    const auto all = screen.last_evaluation().rebuilt;
    CHECK(all > 2 * kBoards);

    // No board waits for this title, so only the controls that show it are built again.
    screen.set("#title", value(std::string("hello again")));
    const auto* scene = &screen.layout(view);
    CHECK(Text(*scene, "echo") == "hello again");
    CHECK(!Shown(*scene, "fill3"));
    CHECK(screen.last_evaluation().rebuilt <= 5);

    // One board opens, closes and opens again after it was kept in between.
    for (const bool open : {true, false, true}) {
        screen.set("#title", value(std::string(open ? "board3:1" : "other")));
        scene = &screen.layout(view);
        CHECK(Shown(*scene, "fill3") == open);
        CHECK(!Shown(*scene, "fill4"));
        CHECK(screen.last_evaluation().rebuilt <= 8);
        screen.set("#title", value(std::string(open ? "board3:2" : "another")));
        CHECK(Shown(screen.layout(view), "fill3") == open);
    }

    // The parser has no such property, so the host answers. A later answer still arrives.
    screen.set("#elsewhere", value(std::string("from the host")));
    CHECK(Text(screen.layout(view), "fallback") == "from the host");
    screen.set("#title", value(std::string("hello")));
    CHECK(Text(screen.layout(view), "fallback") == "from the host");
    screen.set("#elsewhere", value(std::string("changed")));
    CHECK(Text(screen.layout(view), "fallback") == "changed");

    // A list that grows and shrinks does not build the boards again.
    for (const int count : {3, 1, 4}) {
        std::vector<bindings> rows(static_cast<std::size_t>(count));
        screen.set("#rows", value(static_cast<long long>(count)));
        screen.set_collection("rows", std::move(rows));
        scene = &screen.layout(view);
        CHECK(std::ranges::count_if(scene->controls, [](const auto& node) { return node.id == "row"; }) == count);
        CHECK(screen.last_evaluation().rebuilt < kBoards);
    }
    return 0;
}
