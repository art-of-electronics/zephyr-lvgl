/**
 * @file gui.c
 * @brief Application graphical user interface.
 */

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <errno.h>
#include <stdbool.h>

#include <lvgl.h>
#include <zephyr/logging/log.h>

#include <gui.h>
#include <morph_ball.h>
#include <theme.h>
#include <performance.h>


/*****************************************************************************
                          PRIVATE DEFINES / MACROS
*****************************************************************************/
LOG_MODULE_REGISTER(gui, LOG_LEVEL_INF);

#define SHOW_SIGNATURE      (true)

#define TITLE_OFFSET_Y      (12)
#define SIGNATURE_OFFSET_Y  (-8)

#define MOVEMENT_AREA_WIDTH         (304)
#define MOVEMENT_AREA_HEIGHT        (156)
#define MOVEMENT_AREA_OFFSET_Y      (15)

#define MOVEMENT_AREA_BORDER_WIDTH  (1)
#define MODE_LABEL_OFFSET_Y         (38)


/*****************************************************************************
                     PRIVATE STRUCTS / ENUMS / VARIABLES
*****************************************************************************/
static lv_obj_t *screen = NULL;

static lv_obj_t *title_label = NULL;
static lv_obj_t *mode_label = NULL;
static lv_obj_t *movement_area = NULL;


/*****************************************************************************
                         PRIVATE FUNCTION DECLARATIONS
*****************************************************************************/

/*****************************************************************************
                       PRIVATE FUNCTION IMPLEMENTATIONS
*****************************************************************************/
static void screen_create(void)
{
    screen = lv_screen_active();

    lv_obj_set_style_bg_color(screen, lv_color_hex(CHOZO_DARK_BLUE), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_set_scrollable(screen, false);
}

static void title_create(void)
{
    title_label = lv_label_create(screen);

    lv_obj_set_style_text_font(title_label, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(title_label, lv_color_hex(SAMUS_GREEN), 0);
    lv_obj_align(title_label, LV_ALIGN_TOP_MID, 0, TITLE_OFFSET_Y);
}

static void signature_create(void)
{
    lv_obj_t *label = lv_label_create(screen);

    lv_label_set_text(label, "@_art_of_electronics_");
    lv_obj_set_style_text_color(label, lv_color_hex(CHOZO_GOLD), 0);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_16, 0);
    lv_obj_align(label, LV_ALIGN_BOTTOM_MID, 0, SIGNATURE_OFFSET_Y);
}

static void movement_area_create(void)
{
    movement_area = lv_obj_create(screen);

    lv_obj_remove_style_all(movement_area);
    lv_obj_set_size(movement_area, MOVEMENT_AREA_WIDTH, MOVEMENT_AREA_HEIGHT);
    lv_obj_set_style_bg_color(movement_area, lv_color_hex(CHOZO_DARK_BLUE), 0);
    lv_obj_set_style_bg_opa(movement_area, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(movement_area, MOVEMENT_AREA_BORDER_WIDTH, 0);
    lv_obj_set_style_border_color(movement_area, lv_color_hex(DARK_SAMUS_ARMOR), 0);
    lv_obj_set_style_pad_all(movement_area, 0, 0);
    lv_obj_set_scrollable(movement_area, false);
    lv_obj_align(movement_area, LV_ALIGN_CENTER, 0, MOVEMENT_AREA_OFFSET_Y);
}

static void mode_label_create(void)
{
    mode_label = lv_label_create(screen);

    lv_obj_set_style_text_color(mode_label, lv_color_hex(SAMUS_YELLOW), 0);
    lv_obj_set_style_text_font(mode_label, &lv_font_montserrat_14, 0);
    lv_obj_align(mode_label, LV_ALIGN_TOP_MID, 0, MODE_LABEL_OFFSET_Y);
}


/*****************************************************************************
                           INTERFACE IMPLEMENTATION
*****************************************************************************/
int gui_init(void)
{
    int ret = 0;

    if (NULL == lv_display_get_default()) {
        LOG_ERR("LVGL display is not available");
        return -ENODEV;
    }

    screen_create();
    title_create();
    mode_label_create();
    movement_area_create();

    if (true == SHOW_SIGNATURE) {
        signature_create();
    }

    ret = morph_ball_init(movement_area);
    if (0 != ret) {
        LOG_ERR("Morph Ball initialization failed: %d", ret);
        return ret;
    }

    gui_mode_update();

    LOG_INF("GUI initialized");
    return 0;
}

void gui_process(void)
{
    performance_lvgl_process();
}

void gui_mode_update(void)
{
    const char *title = NULL;
    const char *mode = NULL;

    uint32_t accent_color = SAMUS_GREEN;

    switch (morph_ball_mode_get()) {
    case MORPH_BALL_MODE_AUTO:
        title = "CONTAINMENT CHAMBER";
        mode = "MODE: AUTO";
        accent_color = SAMUS_GREEN;
        break;
    case MORPH_BALL_MODE_JOYSTICK:
        title = "FUSION MORPH BALL";
        mode = "MODE: JOYSTICK";
        accent_color = SAMUS_BLUE;
        break;
    case MORPH_BALL_MODE_GRAVITY:
        title = "GRAVITY MORPH BALL";
        mode = "MODE: GRAVITY";
        accent_color = SAMUS_PURPLE;
        break;
    case MORPH_BALL_MODE_SPRING_BALL:
        title = "VARIA MORPH BALL";
        mode = "MODE: SPRING BALL";
        accent_color = SAMUS_VARIA_ORANGE;
        break;
    default:
        return;
    }

    lv_label_set_text(title_label, title);
    lv_label_set_text(mode_label, mode);

    lv_obj_set_style_text_color(title_label, lv_color_hex(accent_color), 0);
    lv_obj_set_style_border_color(movement_area, lv_color_hex(accent_color), 0);
}
