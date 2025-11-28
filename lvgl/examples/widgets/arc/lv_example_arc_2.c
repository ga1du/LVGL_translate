#include "../../lv_examples.h"

#if LV_USE_ARC && LV_BUILD_EXAMPLES

static void set_angle(void * obj, int32_t v)
{
    lv_arc_set_value(obj, v);
}

/**
 * Create an arc which acts as a loader.
 */
void lv_example_arc_2(void)
{
    /*Create an Arc*/
    lv_obj_t * arc = lv_arc_create(lv_scr_act());
    lv_arc_set_rotation(arc, 270);
    lv_arc_set_bg_angles(arc, 0, 360);
    lv_obj_remove_style(arc, NULL, LV_PART_KNOB);   /* 不允许移动 Be sure the knob is not displayed*/
    lv_obj_clear_flag(arc, LV_OBJ_FLAG_CLICKABLE);  /* 不允许手动调整To not allow adjusting by click*/
    lv_obj_center(arc);



    // 直接设置他的值为 50  = 50%
    // lv_arc_set_value(arc , 50) ;

    // 使用动效
    lv_anim_t a;                                    // 定义动画结构体变量
    lv_anim_init(&a);                               // 初始化动画结构体
    lv_anim_set_var(&a, arc);                       // 设置动画作用的对象
    lv_anim_set_exec_cb(&a, set_angle);             // 设置动画执行回调函数
    lv_anim_set_time(&a, 1000);                     // 设置动画持续时间（毫秒）
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE); // 设置重复次数（无限循环）
    lv_anim_set_repeat_delay(&a, 500);              // 设置重复延迟时间（毫秒）
    lv_anim_set_values(&a, 0, 100);                 // 设置动画起始值和结束值
    lv_anim_start(&a);                              // 启动动画


}

#endif
