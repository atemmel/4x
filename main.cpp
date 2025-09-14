#include <raylib.h>

#include <forg/array.hpp>
#include <forg/core.hpp>
#include <forg/print.hpp>
#include <forg/state.hpp>

using namespace forg;

struct Pt {
    int x, y;
};

struct Cell {
    enum Kind {
        Open,
        Forest,
    };
    Kind kind;
};

enum MenuMode {
    NoMenu,
    CityProduction,
};

struct BuyableProduction {
    String name;
    int cost;
    // requirements(?)
};

struct Unit {
    enum Kind {
        City   = 255,
        Worker = 0,
        Scout  = 1,
    };
    Kind kind;
    Pt position;
};

const int draw_offset_x         = 10;
const int draw_offset_y         = 10;
const int cellsize              = 100;
const int drawer_item_offset_x  = 10;
const int drawer_item_offset_y  = 50;
const int drawer_item_spacing_y = 50;
const int drawer_item_text_size = 30;
const int drawer_width          = 300;

auto get_drawer_x() -> int {
    auto window_width = GetRenderWidth();
    auto menu_x       = window_width - drawer_width;
    return menu_x;
}

int gold                               = 100;
Array<Array<Cell>> cells               = {};
MenuMode menu_mode                     = NoMenu;
Array<Unit> units                      = {};
Unit *active_unit                      = nullptr;
Array<BuyableProduction> buyable_items = {
    {
        .name = "Worker",
        .cost = 50,
    },
    {
        .name = "Scout",
        .cost = 50,
    },
};

auto within(Rectangle rect, Vector2 pt) -> bool {
    return rect.x <= pt.x                  //
           && rect.x + rect.width >= pt.x  //
           && rect.y <= pt.y               //
           && rect.y + rect.height >= pt.y;
}

auto rect_from_cell(int x, int y) -> Rectangle {
    x = draw_offset_x + x * cellsize;
    y = draw_offset_y + y * cellsize;
    return Rectangle{
        .x      = (float)x,
        .y      = (float)y,
        .width  = cellsize,
        .height = cellsize,
    };
}

auto rect_from_drawer_item(int idx) -> Rectangle {
    auto menu_x = get_drawer_x();
    auto item_y = drawer_item_offset_y +
                  (idx * (drawer_item_text_size * 2 + drawer_item_spacing_y));
    auto item_rect = Rectangle{
        .x      = (float)menu_x,
        .y      = (float)item_y,
        .width  = drawer_width,
        .height = drawer_item_text_size * 2,
    };
    return item_rect;
}

auto city_production_menu_update() -> void {
    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        return;
    }

    for (int i = 0; i < buyable_items.size(); i++) {
        auto rect = rect_from_drawer_item(i);
        if (within(rect, GetMousePosition())) {
            println("Buying", buyable_items[i].name);
            units.append(Unit{
                .kind     = (Unit::Kind)i,
                .position = active_unit->position,
            });
            break;
        }
    }

    menu_mode = NoMenu;
}

auto update() -> bool {
    if (cells.empty()) {
        static bool shown_msg = false;
        if (!shown_msg) {
            println("No cells found :/");
            shown_msg = true;
        }
        return true;
    }

    switch (menu_mode) {
        case CityProduction:
            city_production_menu_update();
            return true;
        case NoMenu:
            break;
    }

    auto full_grid = Rectangle{
        .x      = draw_offset_x,
        .y      = draw_offset_y,
        .width  = cellsize * (float)cells[0].size(),
        .height = cellsize * (float)cells.size(),
    };

    auto mouse_pos = GetMousePosition();

    if (!within(full_grid, mouse_pos)) {
        return true;
    }

    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        return true;
    }

    for (auto &u : units) {
        auto pt   = u.position;
        auto rect = rect_from_cell(pt.x, pt.y);
        if (within(rect, mouse_pos)) {
            switch (u.kind) {
                case Unit::Scout:
                case Unit::Worker:
                    break;
                case Unit::City:
                    menu_mode   = CityProduction;
                    active_unit = &u;
                    break;
            }
        }
    }
    return true;
}

struct MyState : public State {
    MyState() {
        cells.resize(10);
        for (auto &c : cells) {
            c.resize(10);
            for (auto &d : c) {
                d = {
                    .kind = Cell::Kind::Forest,
                };
            }
        }

        for (int i = 3; i < 7; i++) {
            for (int j = 3; j < 7; j++) {
                cells[i][j].kind = Cell::Kind::Open;
            }
        }

        units.append(Unit{
            .kind = Unit::Kind::City,
            .position =
                {
                    .x = 5,
                    .y = 5,

                },
        });
    }

    auto update() -> bool override {
        return ::update();
    }

    auto drawGrid() -> void {
        const auto color_forest = Color{
            .r = 0,
            .g = 155,
            .b = 0,
            .a = 255,
        };
        const auto color_open = Color{
            .r = 88,
            .g = 57,
            .b = 39,
            .a = 255,
        };
        const auto color_city = Color{
            .r = 255,
            .g = 128,
            .b = 128,
            .a = 255,
        };
        const auto color_city_hover = Color{
            .r = 205,
            .g = 108,
            .b = 108,
            .a = 255,
        };
        for (int i = 0; i < cells.size(); i++) {
            for (int j = 0; j < cells[i].size(); j++) {
                auto color = cells[i][j].kind == Cell::Kind::Forest
                                 ? color_forest
                                 : color_open;
                auto x     = draw_offset_x + j * cellsize;
                auto y     = draw_offset_y + i * cellsize;
                DrawRectangle(x, y, cellsize, cellsize, color);
            }
        }

        for (auto &u : units) {
            auto rect = rect_from_cell(u.position.x, u.position.y);
            if (u.kind == Unit::City) {
                auto color     = color_city;
                auto mouse_pos = GetMousePosition();
                if (within(rect, mouse_pos)) {
                    color = color_city_hover;
                }
                DrawRectangle(rect.x, rect.y, cellsize, cellsize, color);
                DrawText("City", rect.x, rect.y, 40, WHITE);
            } else if (u.kind == Unit::Worker) {
                DrawText("W", rect.x + 20, rect.y + 20, 40, WHITE);
            } else if (u.kind == Unit::Scout) {
                DrawText("S", rect.x + 20, rect.y + 20, 40, WHITE);
            }
        }
    }

    auto drawCityProductionMenu() -> void {
        auto menu_x = get_drawer_x();
        DrawRectangle(menu_x, 0, drawer_width, GetRenderHeight(),
                      Color{
                          .r = 0,
                          .g = 0,
                          .b = 0,
                          .a = 200,
                      });

        for (int i = 0; i < buyable_items.size(); i++) {
            const auto *item = &buyable_items[i];
            auto item_x      = menu_x + drawer_item_offset_x;
            auto item_rect   = rect_from_drawer_item(i);

            if (within(item_rect, GetMousePosition())) {
                DrawRectangleRec(item_rect, Color{
                                                .r = 100,
                                                .g = 100,
                                                .b = 100,
                                                .a = 200,
                                            });
            }

            DrawText(item->name.data(), item_x, item_rect.y,
                     drawer_item_text_size, WHITE);

            auto cost = String::fmt(item->cost, " gold");
            DrawText(cost.data(), item_x, item_rect.y + drawer_item_text_size,
                     drawer_item_text_size, WHITE);
        }
    }

    auto drawMenu() -> void {
        switch (menu_mode) {
            case NoMenu:
                return;
            case CityProduction:
                drawCityProductionMenu();
                return;
        }
    }

    auto draw() -> void override {
        ClearBackground(Color{
            .r = 35,
            .g = 35,
            .b = 45,
            .a = 255,
        });

        drawGrid();
        drawMenu();

        DrawText("Running", 30, 30, 20, WHITE);
    }
};

auto main() -> int {
    println("Starting...");
    return state::run<MyState>("4x", 1080, 1080);
}
