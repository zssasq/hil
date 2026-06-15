#include <iostream>
#include <iomanip>

#define CRC32_POLYNOMIAL 0xEDB88320L
/* -------------------------------------------------------------------------- Calculate a CRC value
value: Value -------------------------------------------------------------------------- */ 

unsigned long CalcCRC32Value(int value) {
    int i;
    unsigned long ulCRC; ulCRC = value;
    for ( i = 8 ; i > 0; --i ) {
        if ( ulCRC & 1 )
            ulCRC = ( ulCRC >> 1 ) ^ CRC32_POLYNOMIAL;
        else
            ulCRC >>= 1; 
    }
    return ulCRC; 
}

/* -------------------------------------------------------------------------- Calculates the CRC-32 of a data block
ulCount: Number of bytes in the data block
ucBuff: Data block
-------------------------------------------------------------------------- */

 
unsigned long CalcBlockCRC32( unsigned long ulCount, unsigned char *ucBuff ) { 
    unsigned long ulTmp1;
    unsigned long ulTmp2;
    unsigned long ulCRC = 0;
    while ( ulCount-- != 0 ) {
        printf("第%lu次--------------\n",ulCount);
        printf("    ulCRC = %lu, ulTmp1 = ( ulCRC >> 8 ) & 0x00FFFFFFL = %lu. \n ",ulCRC, ulTmp1);
        ulTmp1 = ( ulCRC >> 8 ) & 0x00FFFFFFL;
        // printf("    *ucBuff++ = ", *ucBuff++);
        ulTmp2 = CalcCRC32Value( ((int) ulCRC ^ *ucBuff++ ) & 0xFF ); 
        ulCRC = ulTmp1 ^ ulTmp2;
    }
    return ulCRC; 
}

int main() {  
    // 示例数据块  
    unsigned char dataBlock[] = {0x12, 0x34, 0x56, 0x78, 0x9A, 0xBC, 0xDE, 0xF0};  
    // unsigned char dataBlock[] = {0x01};  

    unsigned long dataBlockSize = sizeof(dataBlock) / sizeof(dataBlock[0]);  
  
    // 计算数据块的CRC32  
    unsigned long crcResult = CalcBlockCRC32(dataBlockSize, dataBlock);  
  
    // 输出结果  
    std::cout << std::hex << std::uppercase << "CRC32 of data block: " << std::setw(8) << std::setfill('0') << crcResult << std::endl;  
  
    return 0;  
}