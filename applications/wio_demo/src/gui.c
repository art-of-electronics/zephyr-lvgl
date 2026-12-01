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
#include <theme.h>


/*****************************************************************************
                          PRIVATE DEFINES / MACROS
*****************************************************************************/
LOG_MODULE_REGISTER(gui, LOG_LEVEL_INF);

#define SHOW_SIGNATURE      (true)

#define TITLE_OFFSET_Y      (12)
#define SIGNATURE_OFFSET_Y  (-8)

#define BALL_SIZE           (48)


/*****************************************************************************
                     PRIVATE STRUCTS / ENUMS / VARIABLES
*****************************************************************************/
static lv_obj_t *screen = NULL;
static lv_obj_t *ball = NULL;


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
    lv_obj_t *label = lv_label_create(screen);

    lv_label_set_text(label, "MORPH BALL");
    lv_obj_set_style_text_color(label, lv_color_hex(SAMUS_BLUE), 0);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_20, 0);
    lv_obj_align(label, LV_ALIGN_TOP_MID, 0, TITLE_OFFSET_Y);
}


static void signature_create(void)
{
    lv_obj_t *label = lv_label_create(screen);

    lv_label_set_text(label, "@_art_of_ecelctronics_");
    lv_obj_set_style_text_color(label, lv_color_hex(CHOZO_GOLD), 0);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_16, 0);
    lv_obj_align(label, LV_ALIGN_BOTTOM_MID, 0, SIGNATURE_OFFSET_Y);
}


static void ball_create(void)
{
    ball = lv_obj_create(screen);

    lv_obj_remove_style_all(ball);
    lv_obj_set_size(ball, BALL_SIZE, BALL_SIZE);
    lv_obj_set_style_radius(ball, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(ball, lv_color_hex(SAMUS_BLUE), 0);
    lv_obj_set_style_bg_opa(ball, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(ball, 3, 0);
    lv_obj_set_style_border_color(ball, lv_color_hex(SAMUS_GREEN), 0);
    lv_obj_set_scrollable(ball, false);
    lv_obj_center(ball);
}


/*****************************************************************************
                           INTERFACE IMPLEMENTATION
*****************************************************************************/
int gui_init(void)
{
    if (NULL == lv_display_get_default()) {
        LOG_ERR("LVGL display is not available");
        return -ENODEV;
    }

    screen_create();
    title_create();
    ball_create();

    if (true == SHOW_SIGNATURE) {
        signature_create();
    }

    LOG_INF("GUI initialized");

    return 0;
}


void gui_process(void)
{
    (void)lv_timer_handler();
}
