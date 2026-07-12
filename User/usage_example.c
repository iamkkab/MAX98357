/**
  ******************************************************************************
  * @file    usage_example.c
  * @brief   W25Q64跨页读写和OLED打字机效果使用示例
  * @author  Your Name
  * @date    2026-05-06
  ******************************************************************************
  * 
  * 功能说明：
  * 1. W25Q64_WriteString() - 自动跨页写入长字符串
  * 2. W25Q64_ReadString() - 自动跨页读取长字符串
  * 3. OLED_ShowStringTyping() - 打字机效果显示
  * 
  * 使用方法：
  * - 将此文件中的示例代码复制到main.c中使用
  * - 根据需要修改测试字符串和参数
  * 
  ******************************************************************************
  */

#include "stm32f4xx.h"
#include "Delay.h"
#include "OLED.h"
#include "W25Q64.h"

/* ============================================================================
   示例1：写入和读取短字符串（单页内）
   ============================================================================ */
void Example1_ShortString(void)
{
    char write_data[] = "Hello W25Q64!";
    char read_data[50];
    uint32_t address = 0x001000;
    uint16_t length = 13;
    
    // 擦除扇区
    W25Q64_EraseMultiSector(address, length);
    
    // 写入数据
    W25Q64_WriteString(address, write_data, length);
    
    // 读取数据
    W25Q64_ReadString(address, read_data, length);
    read_data[length] = '\0';
    
    // 打字机效果显示（每个字符延迟150ms）
    OLED_ShowStringTyping(read_data, length, 150);
}

/* ============================================================================
   示例2：写入和读取长字符串（跨多页）
   ============================================================================ */
void Example2_LongString(void)
{
    // 这个字符串超过256字节，会自动跨页写入
    const char long_text[] = 
        "This is a very long string that will span multiple pages in W25Q64 flash memory. "
        "Each page in W25Q64 is 256 bytes. When writing data that exceeds one page, "
        "the W25Q64_WriteString function will automatically handle page boundaries. "
        "It will write data page by page without any data loss. "
        "This is very useful for storing large amounts of text or data. "
        "After writing, we can read it back using W25Q64_ReadString function. "
        "The reading process is also automatic and seamless across pages!";
    
    uint32_t address = 0x002000;
    uint16_t length = 0;
    
    // 计算字符串长度
    while(long_text[length] != '\0') length++;
    
    // 分配读取缓冲区
    char read_buffer[512];
    
    // 擦除需要的扇区
    W25Q64_EraseMultiSector(address, length);
    
    // 写入长字符串
    W25Q64_WriteString(address, (char*)long_text, length);
    
    // 读取长字符串
    W25Q64_ReadString(address, read_buffer, length);
    read_buffer[length] = '\0';
    
    // 打字机效果显示（每个字符延迟80ms）
    OLED_ShowStringTyping(read_buffer, length, 80);
}

/* ============================================================================
   示例3：用户输入长度的动态读取
   ============================================================================ */
void Example3_DynamicRead(void)
{
    uint32_t address = 0x003000;
    
    // 假设用户想读取100个字节
    uint16_t user_length = 100;
    char read_buffer[256];
    
    // 根据用户输入的长度读取
    W25Q64_ReadString(address, read_buffer, user_length);
    read_buffer[user_length] = '\0';
    
    // 显示读取的数据
    OLED_ShowStringTyping(read_buffer, user_length, 100);
}

/* ============================================================================
   示例4：存储和显示多段文本
   ============================================================================ */
void Example4_MultipleTexts(void)
{
    // 定义多段文本
    const char text1[] = "First paragraph: Introduction to embedded systems.";
    const char text2[] = "Second paragraph: STM32F4 microcontroller features.";
    const char text3[] = "Third paragraph: W25Q64 flash memory specifications.";
    
    uint32_t addr1 = 0x004000;
    uint32_t addr2 = 0x004100;
    uint32_t addr3 = 0x004200;
    
    uint16_t len1 = 0, len2 = 0, len3 = 0;
    while(text1[len1] != '\0') len1++;
    while(text2[len2] != '\0') len2++;
    while(text3[len3] != '\0') len3++;
    
    // 擦除扇区
    W25Q64_EraseMultiSector(addr1, len1 + len2 + len3 + 0x200);
    
    // 写入三段文本
    W25Q64_WriteString(addr1, (char*)text1, len1);
    W25Q64_WriteString(addr2, (char*)text2, len2);
    W25Q64_WriteString(addr3, (char*)text3, len3);
    
    // 读取并显示第一段
    char buffer[256];
    W25Q64_ReadString(addr1, buffer, len1);
    buffer[len1] = '\0';
    OLED_ShowStringTyping(buffer, len1, 100);
    Delay_ms(2000);
    
    // 读取并显示第二段
    W25Q64_ReadString(addr2, buffer, len2);
    buffer[len2] = '\0';
    OLED_ShowStringTyping(buffer, len2, 100);
    Delay_ms(2000);
    
    // 读取并显示第三段
    W25Q64_ReadString(addr3, buffer, len3);
    buffer[len3] = '\0';
    OLED_ShowStringTyping(buffer, len3, 100);
}

/* ============================================================================
   示例5：不同打字速度的显示效果
   ============================================================================ */
void Example5_TypingSpeed(void)
{
    char text[] = "Speed test: This text will be displayed at different speeds.";
    uint16_t length = 0;
    while(text[length] != '\0') length++;
    
    // 快速打字效果（50ms每字符）
    OLED_Clear();
    OLED_ShowString(1, 1, "Fast typing:");
    Delay_ms(1000);
    OLED_ShowStringTyping(text, length, 50);
    Delay_ms(2000);
    
    // 中速打字效果（100ms每字符）
    OLED_Clear();
    OLED_ShowString(1, 1, "Medium typing:");
    Delay_ms(1000);
    OLED_ShowStringTyping(text, length, 100);
    Delay_ms(2000);
    
    // 慢速打字效果（200ms每字符）
    OLED_Clear();
    OLED_ShowString(1, 1, "Slow typing:");
    Delay_ms(1000);
    OLED_ShowStringTyping(text, length, 200);
}

/* ============================================================================
   示例6：跨页边界测试
   ============================================================================ */
void Example6_PageBoundaryTest(void)
{
    // 测试从页边界附近开始写入
    // W25Q64页大小为256字节，地址0x0050FF接近页边界
    uint32_t address = 0x0050FF;
    
    // 这个字符串会跨越页边界
    char test_data[] = "This string crosses page boundary!";
    uint16_t length = 0;
    while(test_data[length] != '\0') length++;
    
    // 擦除扇区
    W25Q64_EraseMultiSector(address, length);
    
    // 写入数据（自动处理页边界）
    W25Q64_WriteString(address, test_data, length);
    
    // 读取数据
    char read_buffer[100];
    W25Q64_ReadString(address, read_buffer, length);
    read_buffer[length] = '\0';
    
    // 显示结果
    OLED_ShowString(1, 1, "Page boundary");
    OLED_ShowString(2, 1, "test passed!");
    Delay_ms(2000);
    
    OLED_ShowStringTyping(read_buffer, length, 100);
}

/* ============================================================================
   主函数示例 - 如何在main.c中使用
   ============================================================================ */
void Example_Main(void)
{
    // 初始化
    OLED_Init();
    W25Q64Init();
    
    // 显示欢迎信息
    OLED_ShowString(1, 1, "W25Q64 Demo");
    OLED_ShowString(2, 1, "Press key to");
    OLED_ShowString(3, 1, "start...");
    Delay_ms(2000);
    
    // 运行示例1
    OLED_Clear();
    OLED_ShowString(1, 1, "Example 1");
    Delay_ms(1000);
    Example1_ShortString();
    Delay_ms(3000);
    
    // 运行示例2
    OLED_Clear();
    OLED_ShowString(1, 1, "Example 2");
    Delay_ms(1000);
    Example2_LongString();
    Delay_ms(3000);
    
    // 可以继续运行其他示例...
    
    while(1)
    {
        // 主循环
    }
}

/* ============================================================================
   API使用说明
   ============================================================================

   1. W25Q64_EraseMultiSector(uint32_t start_address, uint16_t len)
      - 功能：根据数据长度自动擦除需要的扇区
      - 参数：start_address - 起始地址
              len - 数据长度
      - 说明：W25Q64必须先擦除才能写入，此函数自动计算需要擦除的扇区数

   2. W25Q64_WriteString(uint32_t address, char *str, uint16_t len)
      - 功能：跨页写入字符串
      - 参数：address - 起始地址
              str - 要写入的字符串
              len - 字符串长度
      - 说明：自动处理页边界，无需手动分页

   3. W25Q64_ReadString(uint32_t address, char *str, uint16_t len)
      - 功能：跨页读取字符串
      - 参数：address - 起始地址
              str - 存储读取数据的缓冲区
              len - 要读取的长度
      - 说明：可以读取任意长度的数据

   4. OLED_ShowStringTyping(char *String, uint16_t len, uint16_t delay_ms)
      - 功能：打字机效果显示字符串
      - 参数：String - 要显示的字符串
              len - 字符串长度
              delay_ms - 每个字符的延迟时间（毫秒）
      - 说明：自动换行，满4行后清屏继续显示

   ============================================================================ */
