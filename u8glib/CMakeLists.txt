# Static library u8glib_arm, the u8glib graphics library for the LPC11xx, built as the Release configuration of the
# MCUXpresso project u8glib in this folder (sources, definitions, no LTO).
#
# Add it after the sblib and link it after sblib_arm, as the MCUXpresso apps link -lu8glib after -lsblib, e.g.
#     add_subdirectory(${SBLIB_PATH} sblib_arm)
#     add_subdirectory(${SBLIB_PATH}/../u8glib u8glib_arm)
#     sb_lpc11xx_add_app_variant(... LIBRARIES CMSIS_CORE_LPC11xx_arm sblib_arm u8glib_arm)
# The compiler flags come from the LPC11xx toolchain file of the sblib repository.

cmake_minimum_required(VERSION 3.28)

project(u8glib LANGUAGES C CXX)

if(NOT TARGET sblib_arm)
    message(FATAL_ERROR "sblib_arm not found. Add u8glib after add_subdirectory(\${SBLIB_PATH} sblib_arm).")
endif()

set(U8GLIB_SRC
    inc/u8g.h
    inc/u8g_arm.h
    src/chessengine.c
    src/u8g_arm.cpp
    src/u8g_bitmap.c
    src/u8g_circle.c
    src/u8g_clip.c
    src/u8g_com_api.c
    src/u8g_com_api_16gr.c
    src/u8g_com_i2c.c
    src/u8g_com_io.c
    src/u8g_com_null.c
    src/u8g_com_raspberrypi_hw_spi.c
    src/u8g_com_raspberrypi_ssd_i2c.c
    src/u8g_cursor.c
    src/u8g_delay.c
    src/u8g_dev_a2_micro_printer.c
    src/u8g_dev_flipdisc_2x7.c
    src/u8g_dev_gprof.c
    src/u8g_dev_ht1632.c
    src/u8g_dev_ili9325d_320x240.c
    src/u8g_dev_ks0108_128x64.c
    src/u8g_dev_lc7981_160x80.c
    src/u8g_dev_lc7981_240x128.c
    src/u8g_dev_lc7981_240x64.c
    src/u8g_dev_lc7981_320x64.c
    src/u8g_dev_ld7032_60x32.c
    src/u8g_dev_null.c
    src/u8g_dev_pcd8544_84x48.c
    src/u8g_dev_pcf8812_96x65.c
    src/u8g_dev_sbn1661_122x32.c
    src/u8g_dev_ssd1306_128x32.c
    src/u8g_dev_ssd1306_128x64.c
    src/u8g_dev_ssd1309_128x64.c
    src/u8g_dev_ssd1322_nhd31oled_bw.c
    src/u8g_dev_ssd1322_nhd31oled_gr.c
    src/u8g_dev_ssd1325_nhd27oled_bw.c
    src/u8g_dev_ssd1325_nhd27oled_bw_new.c
    src/u8g_dev_ssd1325_nhd27oled_gr.c
    src/u8g_dev_ssd1325_nhd27oled_gr_new.c
    src/u8g_dev_ssd1327_96x96_gr.c
    src/u8g_dev_ssd1351_128x128.c
    src/u8g_dev_st7565_64128n.c
    src/u8g_dev_st7565_dogm128.c
    src/u8g_dev_st7565_dogm132.c
    src/u8g_dev_st7565_lm6059.c
    src/u8g_dev_st7565_lm6063.c
    src/u8g_dev_st7565_nhd_c12832.c
    src/u8g_dev_st7565_nhd_c12864.c
    src/u8g_dev_st7687_c144mvgd.c
    src/u8g_dev_st7920_128x64.c
    src/u8g_dev_st7920_192x32.c
    src/u8g_dev_st7920_202x32.c
    src/u8g_dev_t6963_128x128.c
    src/u8g_dev_t6963_128x64.c
    src/u8g_dev_t6963_240x128.c
    src/u8g_dev_t6963_240x64.c
    src/u8g_dev_tls8204_84x48.c
    src/u8g_dev_uc1601_c128032.c
    src/u8g_dev_uc1608_240x128.c
    src/u8g_dev_uc1608_240x64.c
    src/u8g_dev_uc1610_dogxl160.c
    src/u8g_dev_uc1611_dogm240.c
    src/u8g_dev_uc1611_dogxl240.c
    src/u8g_dev_uc1701_dogs102.c
    src/u8g_dev_uc1701_mini12864.c
    src/u8g_ellipse.c
    src/u8g_font.c
    src/u8g_font_data.c
    src/u8g_line.c
    src/u8g_ll_api.c
    src/u8g_page.c
    src/u8g_pb.c
    src/u8g_pb14v1.c
    src/u8g_pb16h1.c
    src/u8g_pb16h2.c
    src/u8g_pb16v1.c
    src/u8g_pb16v2.c
    src/u8g_pb32h1.c
    src/u8g_pb8h1.c
    src/u8g_pb8h1f.c
    src/u8g_pb8h2.c
    src/u8g_pb8h8.c
    src/u8g_pb8v1.c
    src/u8g_pb8v2.c
    src/u8g_pbxh16.c
    src/u8g_pbxh24.c
    src/u8g_polygon.c
    src/u8g_rect.c
    src/u8g_rot.c
    src/u8g_scale.c
    src/u8g_state.c
    src/u8g_u16toa.c
    src/u8g_u8toa.c
    src/u8g_virtual_screen.c
)

add_library(u8glib_arm STATIC ${U8GLIB_SRC})
target_include_directories(u8glib_arm PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/inc)
# As in the MCUXpresso project, without its __CODE_RED (it selects nothing in these sources and the headers they
# include). DEBUG or NDEBUG comes from the toolchain file.
target_compile_definitions(u8glib_arm PRIVATE
    __LPC11XX__
)
# The MCUXpresso project compiles without LTO; -fno-lto overrides -flto of the Release flags of the toolchain file
target_compile_options(u8glib_arm PRIVATE -fno-lto)
# u8g_arm.cpp uses the sblib (sblib/core.h); sblib_arm brings its include directories, the CMSIS include directory
# and the definitions __USE_CMSIS, __NEWLIB__, CORE_M0
target_link_libraries(u8glib_arm PUBLIC sblib_arm)
