#include "../../lv_examples.h"
#include <stdio.h>
#if LV_USE_ARC && LV_BUILD_EXAMPLES

static void value_changed_event_cb(lv_event_t * e);

void lv_example_arc_1(void)
{
    lv_obj_t * label = lv_label_create(lv_scr_act());

    /*Create an Arc*/
    lv_obj_t * arc = lv_arc_create(lv_scr_act());
    lv_obj_set_size(arc, 150, 150);
    lv_arc_set_rotation(arc, 180); // 设置弧度的结束位置 12点为0度， 顺时针寻转
    lv_arc_set_bg_angles(arc, 0, 90);  // 设置背景的角度 起始角度和结束角度
    lv_arc_set_value(arc, 10);  // 设置当前的数值
    lv_obj_center(arc);
    lv_obj_add_event_cb(arc, value_changed_event_cb, LV_EVENT_VALUE_CHANGED, label);

    /*Manually update the label for the first time*/
    lv_event_send(arc, LV_EVENT_VALUE_CHANGED, NULL);
}

static void value_changed_event_cb(lv_event_t * e)
{
    // 获取哪个控件触发本事件
    lv_obj_t * arc = lv_event_get_target(e);
    // 获取与之对应的用户数据（标签的指针）
    lv_obj_t * label = lv_event_get_user_data(e);

    lv_label_set_text_fmt(label, "%d%%", lv_arc_get_value(arc));

    if (lv_arc_get_value(arc) > 70)
    {
        printf( "压力很大..\n" );
    }
    

    /*Rotate the label to the current position of the arc*/
    lv_arc_rotate_obj_to_angle(arc, label, 25); // 25 可以理解为标签与弧度的距离
} 

#endif
