#include "stm32f10x.h"
#include "Delay.h"
#include "Key.h"
#include "LED.h"
#include "OLED.h"
#include "Motor.h"

// 引入小猫动画数据（确保你的 OLED_Data.h 或对应头文件已经包含了这些数组）
extern const unsigned char xinyue1[];
// ... 确保所有 xinyue 数组可用 ...
const uint8_t *anmi[13] = {
    xinyue1, xinyue2, xinyue3, xinyue4, xinyue5, xinyue6, xinyue7,
    xinyue8, xinyue9, xinyue10, xinyue11, xinyue12, xinyue13
};

uint8_t sys_mode = 0;
int16_t current_speed = 0;

int main(void) 
{
    // 1. 初始化所有硬件
    OLED_Init();
    LED_Init();
    Key_Init();
    Motor_Init();

    // 2. 初始化软件计数器与状态变量
    uint16_t time_count = 0;      // 用于 LED 闪烁计步
    uint16_t anim_count = 0;      // 用于 动画帧率计步
    uint8_t  anim_frame = 0;      // 当前播放到的动画帧 (0-12)
    uint16_t anim_threshold = 0;  // 动画刷新速度阈值

    // 3. 初始静态 UI (文字显示在左侧)
    OLED_ShowString(0, 0, "Mode:", OLED_8X16); 
    OLED_ShowString(0, 16, "Spd:", OLED_8X16); 
    OLED_ShowNum(40, 0, sys_mode, 1, OLED_8X16);
    OLED_ShowSignedNum(32, 16, current_speed, 3, OLED_8X16);
    OLED_Update();

    while(1)
    {
        // 【系统核心心跳】：整个死循环固定消耗 10 毫秒
        Delay_ms(10);
        time_count++;
        anim_count++;

        // ---------------- 任务 1: 按键扫描与状态更新 ----------------
        uint8_t KeyNum = Key_GetNum();
        if (KeyNum == 1)
        {
            sys_mode++;
            if (sys_mode > 3) sys_mode = 0;

            // 根据模式同步更新速度与动画阈值
            switch(sys_mode)
            {
                case 0: 
                    current_speed = 0;   
                    anim_threshold = 0;  // 0表示停止动画
                    break;
                case 1: 
                    current_speed = 50;  
                    anim_threshold = 20; // 20 * 10ms = 200ms一帧
                    break; 
                case 2: 
                    current_speed = 100; 
                    anim_threshold = 10; // 10 * 10ms = 100ms一帧 (速度翻倍)
                    break; 
                case 3: 
                    current_speed = -50; 
                    anim_threshold = 20; // 反转时保持基础动画速度
                    break; 
            }
            
           // 执行电机调速并更新 UI 文本
            Motor_SetSpeed(current_speed);
            OLED_ShowNum(40, 0, sys_mode, 1, OLED_8X16);
            OLED_ShowSignedNum(32, 16, current_speed, 3, OLED_8X16);
            OLED_Update();
            
            // 切换模式后，重置计步器，防止节奏错乱
            time_count = 0;
            anim_count = 0;
        }

        // ---------------- 任务 2: 后台非阻塞闪灯逻辑 ----------------
        if (sys_mode == 0)
        {
            LED_Green_OFF();
            LED_Red_OFF();
        }
        else if (sys_mode == 1) // 1档：绿灯慢闪 (500ms)
        {
            LED_Red_OFF();
            if (time_count >= 50)
            {
                LED_Green_Turn();
                time_count = 0;
            }
        }
        else if (sys_mode == 2) // 2档：绿灯快闪 (100ms)
        {
            LED_Red_OFF();
            if (time_count >= 10)
            {
                LED_Green_Turn();
                time_count = 0;
            }
        }
        else if (sys_mode == 3) // 反转：红灯慢闪 (500ms)
        {
            LED_Green_OFF();
            if (time_count >= 50)
            {
                LED_Red_Turn();
                time_count = 0;
            }
        }

        // ---------------- 任务 3: 后台非阻塞动画逻辑 ----------------
        // 只有当 anim_threshold 不为 0 (即电机转动) 且计数器达到阈值时才刷新帧
        if (anim_threshold > 0 && anim_count >= anim_threshold)
        {
            anim_count = 0; // 重置动画计时器
            
            // 切换到下一帧
            anim_frame++;
            if (anim_frame >= 13) 
            {
                anim_frame = 0; 
            }
            
            // 局部覆盖刷新图片，X坐标设为64，避开左侧的文本
            OLED_ShowImage(64, 2, 60, 60, anmi[anim_frame]);
            OLED_Update();
        }
    }
}