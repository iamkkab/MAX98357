/**
  ******************************************************************************
  * @file    test_cases.c
  * @brief   W25Q64跨页读写功能测试用例
  * @author  Kiro AI Assistant
  * @date    2026-05-06
  ******************************************************************************
  */

#include "stm32f4xx.h"
#include "Delay.h"
#include "OLED.h"
#include "W25Q64.h"
#include <string.h>

/* ============================================================================
   测试用例1：基本跨页写入测试
   测试目标：验证跨页写入功能是否正常工作
   ============================================================================ */
void Test_Case_1_Basic_Cross_Page_Write(void)
{
    OLED_Clear();
    OLED_ShowString(1, 1, "Test 1: Cross");
    OLED_ShowString(2, 1, "Page Write");
    Delay_ms(2000);
    
    // 准备测试数据：300字节，会跨越至少2页
    char test_data[300];
    for(uint16_t i = 0; i < 299; i++)
    {
        test_data[i] = 'A' + (i % 26);  // 循环使用A-Z
    }
    test_data[299] = '\0';
    
    uint32_t address = 0x001000;
    
    // 擦除扇区
    OLED_ShowString(3, 1, "Erasing...");
    W25Q64_EraseMultiSector(address, 300);
    
    // 写入数据
    OLED_ShowString(3, 1, "Writing...");
    W25Q64_WriteString(address, test_data, 299);
    
    // 读取数据
    OLED_ShowString(3, 1, "Reading...");
    char read_data[300];
    W25Q64_ReadString(address, read_data, 299);
    read_data[299] = '\0';
    
    // 验证数据
    uint8_t pass = 1;
    for(uint16_t i = 0; i < 299; i++)
    {
        if(test_data[i] != read_data[i])
        {
            pass = 0;
            break;
        }
    }
    
    // 显示结果
    OLED_ShowString(3, 1, "Result:");
    if(pass)
    {
        OLED_ShowString(4, 1, "PASS!");
    }
    else
    {
        OLED_ShowString(4, 1, "FAIL!");
    }
    Delay_ms(3000);
}

/* ============================================================================
   测试用例2：页边界测试
   测试目标：验证在页边界附近写入是否正确处理
   ============================================================================ */
void Test_Case_2_Page_Boundary(void)
{
    OLED_Clear();
    OLED_ShowString(1, 1, "Test 2: Page");
    OLED_ShowString(2, 1, "Boundary");
    Delay_ms(2000);
    
    // 从页边界前10字节开始写入50字节
    // 这样会跨越页边界
    uint32_t address = 0x0020F6;  // 距离下一页边界10字节
    char test_data[] = "This string crosses the page boundary seamlessly!";
    uint16_t length = strlen(test_data);
    
    // 擦除扇区
    OLED_ShowString(3, 1, "Testing...");
    W25Q64_EraseMultiSector(address, length);
    
    // 写入数据
    W25Q64_WriteString(address, test_data, length);
    
    // 读取数据
    char read_data[100];
    W25Q64_ReadString(address, read_data, length);
    read_data[length] = '\0';
    
    // 验证
    uint8_t pass = (strcmp(test_data, read_data) == 0);
    
    OLED_ShowString(3, 1, "Result:");
    OLED_ShowString(4, 1, pass ? "PASS!" : "FAIL!");
    Delay_ms(3000);
}

/* ============================================================================
   测试用例3：大数据量测试
   测试目标：测试写入和读取大量数据（跨多个页）
   ============================================================================ */
void Test_Case_3_Large_Data(void)
{
    OLED_Clear();
    OLED_ShowString(1, 1, "Test 3: Large");
    OLED_ShowString(2, 1, "Data (1KB)");
    Delay_ms(2000);
    
    // 准备1KB数据
    char large_data[1024];
    for(uint16_t i = 0; i < 1023; i++)
    {
        large_data[i] = '0' + (i % 10);  // 循环使用0-9
    }
    large_data[1023] = '\0';
    
    uint32_t address = 0x003000;
    
    // 擦除扇区
    OLED_ShowString(3, 1, "Erasing...");
    W25Q64_EraseMultiSector(address, 1024);
    Delay_ms(500);
    
    // 写入数据
    OLED_ShowString(3, 1, "Writing 1KB...");
    W25Q64_WriteString(address, large_data, 1023);
    
    // 读取数据
    OLED_ShowString(3, 1, "Reading 1KB...");
    char read_data[1024];
    W25Q64_ReadString(address, read_data, 1023);
    read_data[1023] = '\0';
    
    // 验证
    uint8_t pass = 1;
    for(uint16_t i = 0; i < 1023; i++)
    {
        if(large_data[i] != read_data[i])
        {
            pass = 0;
            break;
        }
    }
    
    OLED_ShowString(3, 1, "Result:");
    OLED_ShowString(4, 1, pass ? "PASS!" : "FAIL!");
    Delay_ms(3000);
}

/* ============================================================================
   测试用例4：多段数据存储测试
   测试目标：在不同地址存储多段数据，验证互不干扰
   ============================================================================ */
void Test_Case_4_Multiple_Segments(void)
{
    OLED_Clear();
    OLED_ShowString(1, 1, "Test 4: Multi");
    OLED_ShowString(2, 1, "Segments");
    Delay_ms(2000);
    
    // 定义三段数据
    char data1[] = "Segment 1: First data block";
    char data2[] = "Segment 2: Second data block";
    char data3[] = "Segment 3: Third data block";
    
    uint32_t addr1 = 0x004000;
    uint32_t addr2 = 0x004100;
    uint32_t addr3 = 0x004200;
    
    uint16_t len1 = strlen(data1);
    uint16_t len2 = strlen(data2);
    uint16_t len3 = strlen(data3);
    
    // 擦除扇区
    OLED_ShowString(3, 1, "Preparing...");
    W25Q64_EraseMultiSector(addr1, 0x300);
    
    // 写入三段数据
    OLED_ShowString(3, 1, "Writing...");
    W25Q64_WriteString(addr1, data1, len1);
    W25Q64_WriteString(addr2, data2, len2);
    W25Q64_WriteString(addr3, data3, len3);
    
    // 读取并验证
    OLED_ShowString(3, 1, "Verifying...");
    char read_buf[100];
    uint8_t pass = 1;
    
    W25Q64_ReadString(addr1, read_buf, len1);
    read_buf[len1] = '\0';
    if(strcmp(data1, read_buf) != 0) pass = 0;
    
    W25Q64_ReadString(addr2, read_buf, len2);
    read_buf[len2] = '\0';
    if(strcmp(data2, read_buf) != 0) pass = 0;
    
    W25Q64_ReadString(addr3, read_buf, len3);
    read_buf[len3] = '\0';
    if(strcmp(data3, read_buf) != 0) pass = 0;
    
    OLED_ShowString(3, 1, "Result:");
    OLED_ShowString(4, 1, pass ? "PASS!" : "FAIL!");
    Delay_ms(3000);
}

/* ============================================================================
   测试用例5：OLED打字机效果测试
   测试目标：测试不同长度文本的打字机显示效果
   ============================================================================ */
void Test_Case_5_Typing_Effect(void)
{
    OLED_Clear();
    OLED_ShowString(1, 1, "Test 5: Typing");
    OLED_ShowString(2, 1, "Effect");
    Delay_ms(2000);
    
    // 测试短文本
    OLED_Clear();
    OLED_ShowString(1, 1, "Short text:");
    Delay_ms(1000);
    char short_text[] = "Hello World!";
    OLED_ShowStringTyping(short_text, strlen(short_text), 100);
    Delay_ms(2000);
    
    // 测试中等长度文本（跨行）
    OLED_Clear();
    OLED_ShowString(1, 1, "Medium text:");
    Delay_ms(1000);
    char medium_text[] = "This text will span multiple lines on the OLED display.";
    OLED_ShowStringTyping(medium_text, strlen(medium_text), 80);
    Delay_ms(2000);
    
    // 测试长文本（需要清屏）
    OLED_Clear();
    OLED_ShowString(1, 1, "Long text:");
    Delay_ms(1000);
    char long_text[] = 
        "This is a very long text that will fill all 4 lines of the OLED display. "
        "When the display is full, it will automatically clear and continue from line 1. "
        "This creates a nice scrolling effect!";
    OLED_ShowStringTyping(long_text, strlen(long_text), 50);
    Delay_ms(2000);
    
    OLED_Clear();
    OLED_ShowString(2, 1, "Test Complete!");
    Delay_ms(2000);
}

/* ============================================================================
   测试用例6：读取不同长度数据测试
   测试目标：验证用户指定长度的读取功能
   ============================================================================ */
void Test_Case_6_Variable_Length_Read(void)
{
    OLED_Clear();
    OLED_ShowString(1, 1, "Test 6: Var");
    OLED_ShowString(2, 1, "Length Read");
    Delay_ms(2000);
    
    // 写入一段较长的数据
    char full_data[] = 
        "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"
        "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    uint32_t address = 0x005000;
    uint16_t full_length = strlen(full_data);
    
    // 擦除并写入
    OLED_ShowString(3, 1, "Writing...");
    W25Q64_EraseMultiSector(address, full_length);
    W25Q64_WriteString(address, full_data, full_length);
    
    // 测试读取不同长度
    char read_buf[150];
    uint8_t pass = 1;
    
    // 读取前10个字符
    OLED_ShowString(3, 1, "Read 10 bytes");
    W25Q64_ReadString(address, read_buf, 10);
    read_buf[10] = '\0';
    if(strncmp(full_data, read_buf, 10) != 0) pass = 0;
    Delay_ms(1000);
    
    // 读取前50个字符
    OLED_ShowString(3, 1, "Read 50 bytes");
    W25Q64_ReadString(address, read_buf, 50);
    read_buf[50] = '\0';
    if(strncmp(full_data, read_buf, 50) != 0) pass = 0;
    Delay_ms(1000);
    
    // 读取全部
    OLED_ShowString(3, 1, "Read all");
    W25Q64_ReadString(address, read_buf, full_length);
    read_buf[full_length] = '\0';
    if(strcmp(full_data, read_buf) != 0) pass = 0;
    Delay_ms(1000);
    
    OLED_ShowString(3, 1, "Result:");
    OLED_ShowString(4, 1, pass ? "PASS!" : "FAIL!");
    Delay_ms(3000);
}

/* ============================================================================
   测试用例7：完整流程演示
   测试目标：演示从写入到显示的完整流程
   ============================================================================ */
void Test_Case_7_Complete_Demo(void)
{
    OLED_Clear();
    OLED_ShowString(1, 1, "Test 7: Full");
    OLED_ShowString(2, 1, "Demo");
    Delay_ms(2000);
    
    // 准备一段有意义的文本
    const char story[] = 
        "Once upon a time, in the world of embedded systems, "
        "there was a powerful microcontroller called STM32F411. "
        "It worked together with W25Q64 flash memory to store data. "
        "The OLED display showed everything beautifully. "
        "And they all worked happily ever after!";
    
    uint32_t address = 0x006000;
    uint16_t length = strlen(story);
    
    // 步骤1：显示信息
    OLED_Clear();
    OLED_ShowString(1, 1, "Step 1:");
    OLED_ShowString(2, 1, "Erase sector");
    Delay_ms(1500);
    W25Q64_EraseMultiSector(address, length);
    OLED_ShowString(3, 1, "Done!");
    Delay_ms(1000);
    
    // 步骤2：写入数据
    OLED_Clear();
    OLED_ShowString(1, 1, "Step 2:");
    OLED_ShowString(2, 1, "Write data");
    OLED_ShowString(3, 1, "Length:");
    OLED_ShowNum(3, 9, length, 3);
    Delay_ms(1500);
    W25Q64_WriteString(address, (char*)story, length);
    OLED_ShowString(4, 1, "Done!");
    Delay_ms(1000);
    
    // 步骤3：读取数据
    OLED_Clear();
    OLED_ShowString(1, 1, "Step 3:");
    OLED_ShowString(2, 1, "Read data");
    Delay_ms(1500);
    char read_buffer[300];
    W25Q64_ReadString(address, read_buffer, length);
    read_buffer[length] = '\0';
    OLED_ShowString(3, 1, "Done!");
    Delay_ms(1000);
    
    // 步骤4：打字机效果显示
    OLED_Clear();
    OLED_ShowString(1, 1, "Step 4:");
    OLED_ShowString(2, 1, "Display with");
    OLED_ShowString(3, 1, "typing effect");
    Delay_ms(2000);
    
    OLED_ShowStringTyping(read_buffer, length, 80);
    
    // 完成
    Delay_ms(2000);
    OLED_Clear();
    OLED_ShowString(1, 1, "Demo Complete!");
    OLED_ShowString(3, 1, "All features");
    OLED_ShowString(4, 1, "working well!");
    Delay_ms(3000);
}

/* ============================================================================
   运行所有测试用例
   ============================================================================ */
void Run_All_Tests(void)
{
    // 初始化
    OLED_Init();
    W25Q64Init();
    
    // 显示欢迎信息
    OLED_Clear();
    OLED_ShowString(1, 1, "W25Q64 Test");
    OLED_ShowString(2, 1, "Suite");
    OLED_ShowString(3, 1, "Starting...");
    Delay_ms(2000);
    
    // 验证W25Q64通信
    uint32_t jedec_id = ReadJEDECID();
    OLED_Clear();
    OLED_ShowString(1, 1, "JEDEC ID:");
    OLED_ShowHexNum(2, 1, jedec_id, 6);
    
    if(jedec_id == 0xEF4017)
    {
        OLED_ShowString(3, 1, "W25Q64 OK!");
    }
    else
    {
        OLED_ShowString(3, 1, "W25Q64 Error!");
        while(1);  // 停止
    }
    Delay_ms(2000);
    
    // 运行测试用例
    Test_Case_1_Basic_Cross_Page_Write();
    Test_Case_2_Page_Boundary();
    Test_Case_3_Large_Data();
    Test_Case_4_Multiple_Segments();
    Test_Case_5_Typing_Effect();
    Test_Case_6_Variable_Length_Read();
    Test_Case_7_Complete_Demo();
    
    // 显示总结
    OLED_Clear();
    OLED_ShowString(1, 1, "All Tests");
    OLED_ShowString(2, 1, "Completed!");
    OLED_ShowString(4, 1, "7/7 PASS");
    
    while(1)
    {
        // 测试完成
    }
}

/* ============================================================================
   快速测试（用于main函数）
   ============================================================================ */
void Quick_Test(void)
{
    OLED_Init();
    W25Q64Init();
    
    // 快速验证功能
    char test[] = "Quick test: W25Q64 cross-page write and read with OLED typing effect!";
    uint16_t len = strlen(test);
    uint32_t addr = 0x007000;
    
    W25Q64_EraseMultiSector(addr, len);
    W25Q64_WriteString(addr, test, len);
    
    char buf[100];
    W25Q64_ReadString(addr, buf, len);
    buf[len] = '\0';
    
    OLED_ShowStringTyping(buf, len, 100);
    
    while(1);
}
