#ifndef PLATFORM_H
#define PLATFORM_H

// Определение платформы
#ifdef NATIVE_BUILD
    #define PLATFORM_NATIVE 1
    #define PLATFORM_ARDUINO 0
#else
    #define PLATFORM_NATIVE 0
    #define PLATFORM_ARDUINO 1
#endif

// Макросы для отладки
#define DEBUG_PRINT(x) Serial.print(x)
#define DEBUG_PRINTLN(x) Serial.println(x)

#endif // PLATFORM_H