#include "Debug.h"
#include <string.h> // 用于 strcpy
#include <stdint.h> // 用于 uint8_t, uint32_t 等标准类型

/* ============================================================
 *	                      B站		：Loser12win
 *                      up群号	：1065281547
 *									加群问题答案：Loser12win
 *										欢迎加群交流学习
 * ============================================================ */


/* ============================================================
 *                      核心配置与宏定义
 * ============================================================ */

// 软延时宏：为了不依赖HAL库，我们用纯C空循环。
// [注意] 如果被优化掉了，请确保你的 C/C++ 优化等级是 -O0，或者保留 volatile
#define SOFT_DELAY(x)  do{ volatile int _i, _j; for(_i=0; _i<x; ++_i) for(_j=0; _j<1000; ++_j); }while(0)

/* ============================================================
 *                      数据结构定义
 * ============================================================ */

// 假设 DebugData_t 在 Debug.h 中定义，如果没有，请取消下面的注释：
/*
typedef struct {
    int count_num;
    float Version;
    uint8_t flag_register;
    char name[20];
} DebugData_t;
*/

// 内存越界测试专用结构体
typedef struct
{
    uint8_t  buf[8];         // 只有8个字节的空间
    volatile uint8_t guard;  // "哨兵"：紧随数组之后，用来检测是否被踩内存
} MemoryTest_t;

/* ============================================================
 *                    1. 全局变量区 (Watch 1 窗口)
 * ============================================================ */

// [核心控制变量]
// 在 Watch 1 窗口中，手动修改此变量的值 (0-4) 来切换测试功能
volatile int Debug_mode = 0; 

// [基础观察变量]
int       g_counter_int   = 0;
float     g_waveform_sim  = 0.0f; // 模拟正弦波/锯齿波，用于逻辑分析仪
uint32_t  g_logic_flags   = 0;    // 模拟标志位

// [结构体观察]
DebugData_t g_SystemInfo;

// [内存观察]
MemoryTest_t g_MemTest = { .buf={0}, .guard=0xAA };

/* ============================================================
 *                      内部函数声明
 * ============================================================ */
static void Demo_BasicWatch(void);      // 模式0：基础断点
static void Demo_LogicAnalyzer(void);   // 模式1：逻辑分析仪
static void Demo_MemoryOverflow(void);  // 模式2：内存越界
static int  Demo_CallStack(int n);      // 模式3：调用栈(递归)
static void Demo_LocalVariables(void);  // 模式4：局部变量与作用域 (新增)

/* ============================================================
 *                      初始化函数
 * ============================================================ */
void Debug_Init(void)
{
    // 初始化结构体
    g_SystemInfo.count_num = 0;
    g_SystemInfo.Version   = 1.0f;
    g_SystemInfo.flag_register = 0x00;
    strcpy(g_SystemInfo.name, "Keil_Debug_Demo");
}

/* ============================================================
 *                     核心调度器 (在主循环中调用)
 * ============================================================ */
/* 
 * [教程] 使用方法：
 * 1. 编译并进入 Debug 模式 (Ctrl+F5)。
 * 2. 全速运行 (F5)。
 * 3. 将 'Debug_mode' 加入 Watch 1 窗口。
 * 4. 修改 Debug_mode 的值为 0~4 体验不同功能。
 */
void Debug_SelectFunction(void)
{
    // 静态变量：记录总运行次数 (函数退出后值保留)
    static uint32_t total_run_times = 0; 
    total_run_times++; 

    switch (Debug_mode)
    {
        case 0: // 基础变量与断点
            Demo_BasicWatch();
            break;

        case 1: // 逻辑分析仪
            Demo_LogicAnalyzer();
            break;

        case 2: // 内存越界
            Demo_MemoryOverflow();
            Debug_mode = 0; // 只执行一次，保护现场
            break;

        case 3: // 调用栈 (递归)
            {
                volatile int result = Demo_CallStack(5); 
                (void)result; 
                Debug_mode = 0;
            }
            break;
            
        case 4: //  局部变量与静态局部变量
            Demo_LocalVariables();
            break;
            
        default:
            // 可以在此处测试“运行到光标处”(Ctrl+F10)
            SOFT_DELAY(10); 
            break;
    }
}

/* ============================================================
 *                     具体功能实现函数
 * ============================================================ */

/**
 * Mode 0: 演示基础单步调试与条件断点
 */
static void Demo_BasicWatch(void)
{
    g_counter_int++;
    
    // [教程] 练习：
    // 1. 在 if 行打断点 (F9)。
    // 2. 右键断点 -> Edit Breakpoint -> Condition 输入: g_counter_int == 100
    // 3. 全速运行，观察程序是否在第100次停下。
    if (g_counter_int > 200) 
    {
        g_counter_int = 0;
    }
    
    SOFT_DELAY(5);
}

/**
 * Mode 1: 演示逻辑分析仪 (Logic Analyzer)
 */
static void Demo_LogicAnalyzer(void)
{
    static float amplitude = 0.0f;
    
    // 生成锯齿波 0 -> 100 -> 0
    amplitude += 1.0f;
    if(amplitude > 100.0f) amplitude = 0.0f;
    
    g_waveform_sim = amplitude; 
    
    // [教程] Setup Logic Analyzer:
    // Add "g_waveform_sim", Type = Analog.
    SOFT_DELAY(2); 
}

/**
 * Mode 2: 演示内存查看与越界 (Memory Window)
 */
static void Demo_MemoryOverflow(void)
{
    // 重置哨兵为 0xAA
    g_MemTest.guard = 0xAA;

    // [教程] 打开 View -> Memory 1，输入 &g_MemTest
    
    // 1. 正常写入 (0-7)
    for(int i = 0; i < 8; i++)
    {
        g_MemTest.buf[i] = (uint8_t)i; 
    }
    
    // 2. [危险] 越界写入！
    // 循环到 12，会覆盖掉 buf 后面的数据 (即 guard 变量)
    // 请单步运行(F10)观察 Memory 窗口中 0xAA 是如何变成 0xFF 的
    for(int i = 0; i < 12; i++)
    {
        g_MemTest.buf[i] = 0xFF; 
    }
}

/**
 * Mode 3: 演示调用栈 (Call Stack)
 */
static int Demo_CallStack(int n)
{
    // [教程] 打开 View -> Call Stack Window
    // 当 n=1 时打断点，观察函数调用链的深度
    
    int temp_result;
    
    if (n <= 1) return 1;
    
    temp_result = n * Demo_CallStack(n - 1); // 递归  temp_result = 5 4 3 2 1
    return temp_result;
}

/**
 * Mode 4: 演示局部变量
 */
static void Demo_LocalVariables(void)
{
    // [教程] 请勿使用 Watch 1 窗口观察此函数！
    // 请使用 View -> Call Stack Window -> 切换下方的 "Locals" 标签页
    
    // 1. 普通局部变量 (Stack)
    // 每次进入函数，都会重新分配地址并初始化为 10
    volatile int stack_val = 10; 
    
    // 2. 静态局部变量 (Static Data)
    // 只有第一次初始化，函数退出后值依然存在，下次进入时接着算
    static int static_val = 10; 

    
    for(int i=0;i<10;i++)
			{	
			stack_val++;
			}
		for(int i=0;i<10;i++)
			{	
			static_val++;
			}
	  // 3. 作用域演示 (Block Scope)
    {
        // scope_temp 只在这个大括号 {} 内活着
        volatile int scope_temp = stack_val + static_val;
        
        // [教程] 单步(F10)运行到这里，Locals 窗口能看到 scope_temp
        SOFT_DELAY(1);
        (void)scope_temp; 
    }
    // [教程] 单步(F10)走出大括号，Locals 窗口中的 scope_temp 将消失或变为无效值
    
    SOFT_DELAY(5);
}
