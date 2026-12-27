/**
 * @file gui.c
 * @brief Containment chamber and animation mode selection.
 */

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <stdint.h>

#include <zephyr/version.h>
#include <zephyr/logging/log.h>
#include <lvgl.h>

#include <gui.h>
#include <metroid.h>
#include <morph_ball.h>
#include <performance.h>
#include <theme.h>


/*****************************************************************************
                          PRIVATE DEFINES / MACROS
*****************************************************************************/
LOG_MODULE_REGISTER(gui, LOG_LEVEL_INF);

#define SHOW_SIGNATURE      (true)
#define SHOW_PERFORMANCE    (true)
#define PRINT_PERFORMANCE   (true)
#define GRADIENT_BG         (true)

#define ANIMATION_PERIOD_MS (2U)
#define MAX_ELAPSED_MS      (100U)
#define CHAMBER_MARGIN      (12)
#define HEADER_HEIGHT       (68)
#define FOOTER_HEIGHT       (40)

#define GUI_VERSION_TEXT_SIZE   (64U)


/*****************************************************************************
                     PRIVATE STRUCTS / ENUMS / VARIABLES
*****************************************************************************/
typedef enum {
    GUI_MODE_METROID,
    GUI_MODE_MORPH_BALL,
} gui_mode_t;

static gui_mode_t current_mode;
static lv_obj_t *mode_label;
static lv_obj_t *title_label;
static uint32_t last_update_ms;


/*****************************************************************************
                         PRIVATE FUNCTION DECLARATIONS
*****************************************************************************/

/*****************************************************************************
                       PRIVATE FUNCTION IMPLEMENTATIONS
*****************************************************************************/
static lv_obj_t *create_label(lv_obj_t *parent, const char *text,
                              const lv_font_t *font, uint32_t color)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, font, LV_PART_MAIN);
    lv_obj_set_style_text_color(label, lv_color_hex(color), LV_PART_MAIN);
    return label;
}

static void set_mode(gui_mode_t mode)
{
    current_mode = mode;

    metroid_set_active(mode == GUI_MODE_METROID);
    morph_ball_set_active(mode == GUI_MODE_MORPH_BALL);
    last_update_ms = lv_tick_get();

    lv_label_set_text(title_label, (mode == GUI_MODE_METROID) ?
                                  ("CONTAINMENT CHAMBER") : ("STM32H7S78 DEMO"));
    
    lv_label_set_text(mode_label, (mode == GUI_MODE_METROID) ?
                                  ("MODE 1: METROID") : ("MODE 2: MORPH BALL"));
    LOG_INF("Mode: %s", (mode == GUI_MODE_METROID) ? ("Metroid") : ("Morph Ball"));
}

static void animation_cb(lv_timer_t *timer)
{
    (void)timer;
    uint32_t now_ms = lv_tick_get();
    uint32_t elapsed_ms = now_ms - last_update_ms;

    last_update_ms = now_ms;
    if (0U == elapsed_ms) {
        return;
    }
    if (MAX_ELAPSED_MS < elapsed_ms) {
        elapsed_ms = MAX_ELAPSED_MS;
    }

    if (GUI_MODE_METROID == current_mode) {
        metroid_update(elapsed_ms);
    } else {
        morph_ball_update(elapsed_ms);
    }

    performance_animation_record();
}


/*****************************************************************************
                           INTERFACE IMPLEMENTATION
*****************************************************************************/
void gui_init(void)
{
    char version_text[GUI_VERSION_TEXT_SIZE] = {0};

    lv_obj_t *screen = lv_screen_active();
    lv_display_t *display = lv_obj_get_display(screen);
    int32_t width = lv_display_get_horizontal_resolution(display);
    int32_t height = lv_display_get_vertical_resolution(display);

    lv_obj_set_scrollable(screen, false);
    lv_obj_set_style_pad_all(screen, 0, LV_PART_MAIN);
    lv_obj_set_style_bg_color(screen, lv_color_hex(CHOZO_DARK_BLUE), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);

    lv_obj_t *chamber = lv_obj_create(screen);
    lv_obj_remove_style_all(chamber);
    lv_obj_set_scrollable(chamber, false);
    lv_obj_set_size(chamber, width - 2 * CHAMBER_MARGIN,
                    height - HEADER_HEIGHT - FOOTER_HEIGHT);
    lv_obj_set_pos(chamber, CHAMBER_MARGIN, HEADER_HEIGHT);
    lv_obj_set_style_bg_color(chamber, lv_color_hex(CHOZO_DARK_BLUE), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(chamber, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_outline_color(chamber, lv_color_hex(CHOZO_GOLD), LV_PART_MAIN);
    lv_obj_set_style_outline_width(chamber, 1, LV_PART_MAIN);
    lv_obj_set_style_outline_opa(chamber, LV_OPA_COVER, LV_PART_MAIN);

    if (true == GRADIENT_BG) {
        lv_obj_set_style_bg_grad_color(chamber, lv_color_hex(CHAMBER_GRADIENT), LV_PART_MAIN);
        lv_obj_set_style_bg_grad_dir(chamber, LV_GRAD_DIR_VER, LV_PART_MAIN);
    }

    title_label = create_label(screen, "", &lv_font_montserrat_40, SAMUS_VARIA_ORANGE);
    lv_obj_align(title_label, LV_ALIGN_TOP_LEFT, CHAMBER_MARGIN, 8);

    mode_label = create_label(screen, "", &lv_font_montserrat_20, SAMUS_VARIA_ORANGE);
    lv_obj_align(mode_label, LV_ALIGN_BOTTOM_LEFT, CHAMBER_MARGIN, -8);

    lv_obj_t *hint = create_label(screen, "USER: Switch mode",
                                  &lv_font_montserrat_14, CHOZO_GOLD);
    lv_obj_align(hint, LV_ALIGN_BOTTOM_RIGHT, -CHAMBER_MARGIN, -10);

    if (true == SHOW_SIGNATURE) {
        (void)snprintf(version_text, sizeof(version_text),
                       "Zephyr %u.%u x LVGL %u.%u",
                       (unsigned int)KERNEL_VERSION_MAJOR,
                       (unsigned int)KERNEL_VERSION_MINOR,
                       (unsigned int)lv_version_major(),
                       (unsigned int)lv_version_minor());
        lv_obj_t *signature = create_label(screen, version_text,
                                           &lv_font_montserrat_14, DARK_SAMUS_BLUE);
        lv_obj_align(signature, LV_ALIGN_BOTTOM_MID, 0, -10);
    }

    lv_obj_update_layout(screen);
    metroid_init(chamber);
    morph_ball_init(chamber);

    if (true == SHOW_PERFORMANCE) {
        int ret = performance_init(screen, PRINT_PERFORMANCE);
        if (0 > ret) {
            LOG_ERR("Performance initialization failed: %d", ret);
        }
    }

    set_mode(GUI_MODE_METROID);

    if (NULL == lv_timer_create(animation_cb, ANIMATION_PERIOD_MS, NULL)) {
        LOG_ERR("Animation timer creation failed");
    }
}

void gui_toggle_mode(void)
{
    set_mode((current_mode == GUI_MODE_METROID) ?
             (GUI_MODE_MORPH_BALL) : (GUI_MODE_METROID));
}
