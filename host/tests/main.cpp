#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest/doctest.h>

#include "lvgl.h"

int main(int argc, char** argv) {
    lv_init();  // some tests build LVGL screens (headless, no display driver needed)
    doctest::Context ctx(argc, argv);
    return ctx.run();
}
