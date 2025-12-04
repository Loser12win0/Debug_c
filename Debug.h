#ifndef __DEBUG_H__
#define __DEBUG_H__

#include <stdint.h>
#include <string.h>
#include <stdio.h>

/* 定义一个用于观察的结构体 */
typedef struct {
    char    name[20];
    float   Version;
    int     count_num;
    uint8_t flag_register; 
} DebugData_t;

void Debug_Init(void);
void Debug_SelectFunction(void);

/* ================== 修正处 ================== */
/* 必须加上 volatile，与 .c 文件中的定义保持类型完全一致 */
extern volatile int Debug_mode; 

#endif
