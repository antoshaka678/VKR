// ====================================================
// 6-ОСЕВОЙ РОБОТ-МАНИПУЛЯТОР VKR - НАТИВНАЯ ВЕРСИЯ
// Адаптировано для работы без Arduino
// Световая индикация на основе RGB-ленты
// ====================================================

#ifdef NATIVE_BUILD
// ============= НАТИВНАЯ ВЕРСИЯ (для ПК) =============
#include <iostream>
#include <chrono>
#include <thread>
#include <string>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <vector>
#include <algorithm>

// Константы
#define PI 3.14159265358979323846

// ==================== ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ ====================

/**
 * Получение времени в миллисекундах
 */
unsigned long millis() {
    static auto programStartTime = std::chrono::steady_clock::now();
    auto now = std::chrono::steady_clock::now();
    return std::chrono::duration_cast<std::chrono::milliseconds>(now - programStartTime).count();
}

/**
 * Задержка в миллисекундах
 */
void delay(unsigned long milliseconds) {
    std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
}

// ==================== СИСТЕМА СВЕТОВОЙ ИНДИКАЦИИ ====================

/**
 * КЛАСС ДЛЯ УПРАВЛЕНИЯ АДРЕСНОЙ RGB-ЛЕНТОЙ
 * В нативной версии эмулирует работу ленты через консоль
 */
class LEDStrip {
private:
    // Цветовые режимы
    enum LEDMode {
        MODE_OFF = 0,       // Выключено
        MODE_WAITING,       // Ожидание (синий)
        MODE_WORKING,       // Работа (зеленый)
        MODE_PAUSE,         // Пауза (желтый)
        MODE_CALIBRATING,   // Калибровка (белый)
        MODE_ERROR,         // Ошибка (красный)
        MODE_EMERGENCY,     // Авария (мигающий красный)
        MODE_SUCCESS        // Успех (мигающий зеленый)
    };
    
    // Текущий режим
    LEDMode currentMode;
    LEDMode previousMode;
    
    // Параметры ленты (симуляция)
    int numLEDs;
    bool isAnimated;
    unsigned long lastUpdate;
    
    // Структура для хранения цвета
    struct RGBColor {
        uint8_t red;
        uint8_t green;
        uint8_t blue;
        
        RGBColor() : red(0), green(0), blue(0) {}
        RGBColor(uint8_t r, uint8_t g, uint8_t b) : red(r), green(g), blue(b) {}
    };
    
    // Цвета для каждого режима
    const RGBColor COLOR_OFF = RGBColor(0, 0, 0);
    const RGBColor COLOR_WAITING = RGBColor(0, 0, 255);     // Синий
    const RGBColor COLOR_WORKING = RGBColor(0, 255, 0);     // Зеленый
    const RGBColor COLOR_PAUSE = RGBColor(255, 255, 0);     // Желтый
    const RGBColor COLOR_CALIBRATING = RGBColor(255, 255, 255); // Белый
    const RGBColor COLOR_ERROR = RGBColor(255, 0, 0);       // Красный
    const RGBColor COLOR_SUCCESS = RGBColor(0, 255, 0);     // Зеленый
    
    // Эффекты
    bool blinking;
    unsigned long blinkStartTime;
    int blinkInterval;
    
public:
    /**
     * Конструктор
     * @param leds Количество светодиодов в ленте
     * @param pin Пин подключения (не используется в симуляции)
     */
    LEDStrip(int leds = 8) : numLEDs(leds), currentMode(MODE_OFF), 
                              previousMode(MODE_OFF), isAnimated(false),
                              blinking(false), blinkInterval(500) {
        std::cout << "[LED] Инициализация RGB-ленты (" << leds << " светодиодов)" << std::endl;
        lastUpdate = 0;
        blinkStartTime = 0;
    }
    
    /**
     * Установка режима индикации
     */
    void setMode(LEDMode mode) {
        if (currentMode != mode) {
            previousMode = currentMode;
            currentMode = mode;
            
            std::string modeName;
            switch(mode) {
                case MODE_WAITING: modeName = "ОЖИДАНИЕ (синий)"; break;
                case MODE_WORKING: modeName = "РАБОТА (зеленый)"; break;
                case MODE_PAUSE: modeName = "ПАУЗА (желтый)"; break;
                case MODE_CALIBRATING: modeName = "КАЛИБРОВКА (белый)"; break;
                case MODE_ERROR: modeName = "ОШИБКА (красный)"; break;
                case MODE_EMERGENCY: modeName = "АВАРИЯ (мигающий красный)"; break;
                case MODE_SUCCESS: modeName = "УСПЕХ (мигающий зеленый)"; break;
                default: modeName = "ВЫКЛЮЧЕНО"; break;
            }
            
            std::cout << "[LED] Режим изменен: " << modeName << std::endl;
            
            // Включение/выключение анимации
            blinking = (mode == MODE_EMERGENCY || mode == MODE_SUCCESS);
            if (blinking) {
                blinkStartTime = getCurrentMillis();
            }
            
            updateLEDs();
        }
    }
    
    /**
     * Установка режима ожидания (синий)
     */
    void setWaiting() {
        setMode(MODE_WAITING);
    }
    
    /**
     * Установка режима работы (зеленый)
     */
    void setWorking() {
        setMode(MODE_WORKING);
    }
    
    /**
     * Установка режима паузы (желтый)
     */
    void setPause() {
        setMode(MODE_PAUSE);
    }
    
    /**
     * Установка режима калибровки (белый)
     */
    void setCalibrating() {
        setMode(MODE_CALIBRATING);
    }
    
    /**
     * Установка режима ошибки (красный)
     */
    void setError() {
        setMode(MODE_ERROR);
    }
    
    /**
     * Установка режима аварии (мигающий красный)
     */
    void setEmergency() {
        setMode(MODE_EMERGENCY);
    }
    
    /**
     * Установка режима успеха (мигающий зеленый)
     */
    void setSuccess() {
        setMode(MODE_SUCCESS);
    }
    
    /**
     * Выключение ленты
     */
    void turnOff() {
        setMode(MODE_OFF);
    }
    
    /**
     * Обновление состояния ленты (вызывать в основном цикле)
     */
    void update() {
        if (blinking) {
            unsigned long currentTime = getCurrentMillis();
            if (currentTime - blinkStartTime >= blinkInterval) {
                // Переключение состояния мигания
                if (currentMode == MODE_EMERGENCY) {
                    static bool emergencyState = false;
                    emergencyState = !emergencyState;
                    if (emergencyState) {
                        std::cout << "[LED] АВАРИЯ: МИГАНИЕ КРАСНЫМ" << std::endl;
                    }
                }
                blinkStartTime = currentTime;
            }
        }
    }
    
    /**
     * Отображение прогресса в виде бегущей полосы
     * @param progress Прогресс от 0.0 до 1.0
     */
    void showProgress(float progress) {
        std::cout << "[LED] Прогресс: [";
        int bars = static_cast<int>(progress * 20);
        for (int i = 0; i < 20; i++) {
            if (i < bars) {
                // Разные цвета в зависимости от прогресса
                if (progress < 0.33) std::cout << "\033[31m#\033[0m"; // Красный
                else if (progress < 0.66) std::cout << "\033[33m#\033[0m"; // Желтый
                else std::cout << "\033[32m#\033[0m"; // Зеленый
            } else {
                std::cout << " ";
            }
        }
        std::cout << "] " << static_cast<int>(progress * 100) << "%" << std::endl;
    }
    
    /**
     * Анимация запуска системы
     */
    void startupAnimation() {
        std::cout << "\n[LED] Запуск световой индикации..." << std::endl;
        
        // Последовательное включение светодиодов
        for (int i = 0; i < numLEDs; i++) {
            std::cout << "[LED] Светодиод " << i+1 << ": ";
            if (i < 2) std::cout << "\033[34m#\033[0m"; // Синий
            else if (i < 5) std::cout << "\033[32m#\033[0m"; // Зеленый
            else std::cout << "\033[33m#\033[0m"; // Желтый
            std::cout << std::endl;
            ::delay(100);  // Используем глобальную delay
        }
        
        // Бегущий огонь
        std::cout << "[LED] Тест RGB-ленты: ";
        for (int j = 0; j < 3; j++) {
            for (int i = 0; i < numLEDs; i++) {
                std::cout << "\r[LED] Тест RGB-ленты: " << std::string(i, '#') << " ";
                std::cout.flush();
                ::delay(50);  // Используем глобальную delay
            }
        }
        std::cout << "\r[LED] Тест RGB-ленты: " << std::string(numLEDs, '#') << " ✓" << std::endl;
        
        setWaiting();
    }
    
private:
    /**
     * Получение текущего времени в миллисекундах
     */
    unsigned long getCurrentMillis() {
        auto now = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(
            now.time_since_epoch());
        return duration.count();
    }
    
    /**
     * Обновление светодиодов в соответствии с текущим режимом
     */
    void updateLEDs() {
        RGBColor color = getCurrentColor();
        
        // В реальной системе здесь код управления аппаратной лентой
        // В симуляции выводим информацию в консоль
        if (currentMode != MODE_OFF) {
            std::cout << "[LED] Цвет: ";
            
            // Вывод цветного символа в консоль (если поддерживается)
            const char* colorCode = "";
            switch(currentMode) {
                case MODE_WAITING: colorCode = "\033[34m"; break;     // Синий
                case MODE_WORKING: colorCode = "\033[32m"; break;     // Зеленый
                case MODE_PAUSE: colorCode = "\033[33m"; break;       // Желтый
                case MODE_CALIBRATING: colorCode = "\033[37m"; break; // Белый
                case MODE_ERROR: colorCode = "\033[31m"; break;       // Красный
                case MODE_EMERGENCY: colorCode = "\033[31m"; break;   // Красный
                case MODE_SUCCESS: colorCode = "\033[32m"; break;     // Зеленый
                default: colorCode = "\033[0m"; break;
            }
            
            std::cout << colorCode << "███\033[0m ";
            
            // Информация о цвете в RGB
            std::cout << "(R:" << static_cast<int>(color.red) 
                      << " G:" << static_cast<int>(color.green) 
                      << " B:" << static_cast<int>(color.blue) << ")";
            
            if (blinking) {
                std::cout << " [МИГАНИЕ]";
            }
            
            std::cout << std::endl;
        }
    }
    
    /**
     * Получение текущего цвета в зависимости от режима и состояния
     */
    RGBColor getCurrentColor() {
        switch(currentMode) {
            case MODE_WAITING: return COLOR_WAITING;
            case MODE_WORKING: return COLOR_WORKING;
            case MODE_PAUSE: return COLOR_PAUSE;
            case MODE_CALIBRATING: return COLOR_CALIBRATING;
            case MODE_ERROR: return COLOR_ERROR;
            case MODE_EMERGENCY: 
                // Мигание для аварийного режима
                return ((getCurrentMillis() / blinkInterval) % 2 == 0) ? 
                       COLOR_ERROR : COLOR_OFF;
            case MODE_SUCCESS:
                // Мигание для успешного завершения
                return ((getCurrentMillis() / blinkInterval) % 2 == 0) ? 
                       COLOR_SUCCESS : COLOR_OFF;
            default: return COLOR_OFF;
        }
    }
};

// Глобальный объект световой индикации
LEDStrip statusLED(12); // 12 светодиодов в ленте

// ==================== ОСТАЛЬНЫЕ КОНСТАНТЫ ====================

// Параметры Денавита-Хартенберга для VKR (в метрах и радианах)
const float DH_A[6] = {0.00000, 0.06397, 0.24922, 0.06400, 0.06050, 0.02384};
const float DH_ALPHA[6] = {-PI/2, 0.0, -PI/2, -PI/2, PI/2, 0.0};
const float DH_D[6] = {0.03250, 0.17128, 0.00000, 0.10200, 0.00000, 0.00039};

// Три ключевые позиции (углы в радианах)
const float POSITION_0[6] = {0.00000, 0.00000, 0.00000, 0.00000, 0.00000, 0.00000};
const float POSITION_1[6] = {0.00000, 0.73296, 0.14346, 0.00000, 0.68486, 0.00000};
const float POSITION_2[6] = {1.57080, 0.73296, 0.14346, 0.00000, 0.68486, 0.00000};

// Коэффициенты преобразования углов в шаги
const float STEPS_PER_RAD[6] = {
    11718.6,  // Ось 1
    10185.9,  // Ось 2
    10185.9,  // Ось 3
    5602.2,   // Ось 4
    1018.6,   // Ось 5
    1018.6    // Ось 6
};

// Параметры движения
const float MAX_SPEED = 500.0;     // Макс. скорость (шагов/сек)
const float ACCELERATION = 200.0;  // Ускорение (шагов/сек²)
const float MOVEMENT_SPEED = 300.0; // Рабочая скорость
const float POSITION_TOLERANCE = 0.00174; // 0.1 градуса

// ==================== ГЛОБАЛЬНЫЕ ПЕРЕМЕННЫЕ ====================

// Текущие углы суставов (радианы)
float currentAngles[6] = {0, 0, 0, 0, 0, 0};

// Текущие координаты инструмента
float currentPosition[3] = {0, 0, 0};

// Флаги состояния
bool isHomed = false;
bool emergencyStop = false;
bool waitingForCommand = true;
bool systemPaused = false;

// ==================== ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ ====================

/**
 * Форматирование числа с заданной точностью
 */
std::string formatFloat(float value, int precision = 4) {
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(precision) << value;
    return stream.str();
}

/**
 * Преобразование радианы в градусы
 */
std::string radToDegStr(float radians) {
    float degrees = radians * 180.0f / PI;
    return formatFloat(degrees, 1) + "°";
}

// ==================== ФУНКЦИИ КИНЕМАТИКИ ====================

/**
 * ФУНКЦИЯ ПРЯМОЙ КИНЕМАТИКИ
 */
void forwardKinematics(float angles[6], float &x, float &y, float &z) {
    float T[4][4] = {
        {1, 0, 0, 0},
        {0, 1, 0, 0},
        {0, 0, 1, 0},
        {0, 0, 0, 1}
    };
    
    for (int i = 0; i < 6; i++) {
        float theta = angles[i];
        float a = DH_A[i];
        float alpha = DH_ALPHA[i];
        float d = DH_D[i];
        
        float ct = cos(theta);
        float st = sin(theta);
        float ca = cos(alpha);
        float sa = sin(alpha);
        
        float A[4][4] = {
            {ct, -st*ca, st*sa, a*ct},
            {st, ct*ca, -ct*sa, a*st},
            {0, sa, ca, d},
            {0, 0, 0, 1}
        };
        
        float temp[4][4] = {{0}};
        for (int row = 0; row < 4; row++) {
            for (int col = 0; col < 4; col++) {
                for (int k = 0; k < 4; k++) {
                    temp[row][col] += T[row][k] * A[k][col];
                }
            }
        }
        
        for (int row = 0; row < 4; row++) {
            for (int col = 0; col < 4; col++) {
                T[row][col] = temp[row][col];
            }
        }
    }
    
    x = T[0][3];
    y = T[1][3];
    z = T[2][3];
    
    currentPosition[0] = x;
    currentPosition[1] = y;
    currentPosition[2] = z;
}

/**
 * ФУНКЦИЯ ОБРАТНОЙ КИНЕМАТИКИ
 */
bool inverseKinematics(float targetX, float targetY, float targetZ, 
                       float targetPhi, float targetTheta, float targetPsi,
                       float resultAngles[6]) {
    
    try {
        // 1. Расчет угла первого сустава
        resultAngles[0] = atan2(targetY, targetX);
        
        // 2. Расчет положения запястья
        float d6 = DH_D[5];
        float wristX = targetX - d6 * sin(targetTheta) * cos(targetPhi);
        float wristY = targetY - d6 * sin(targetTheta) * sin(targetPhi);
        float wristZ = targetZ - d6 * cos(targetTheta);
        
        // 3. Расчет углов второго и третьего суставов
        float dx = wristX - DH_A[0] * cos(resultAngles[0]);
        float dy = wristY - DH_A[0] * sin(resultAngles[0]);
        float dz = wristZ - DH_D[0];
        
        float r = sqrt(dx*dx + dy*dy);
        float D = (r*r + dz*dz - DH_A[1]*DH_A[1] - DH_A[2]*DH_A[2]) / (2 * DH_A[1] * DH_A[2]);
        
        if (fabs(D) > 1.0) {
            std::cout << "ОШИБКА: Точка недостижима!" << std::endl;
            return false;
        }
        
        resultAngles[2] = atan2(sqrt(1 - D*D), D);
        resultAngles[1] = atan2(dz, r) - atan2(DH_A[2] * sin(resultAngles[2]), 
                                             DH_A[1] + DH_A[2] * cos(resultAngles[2]));
        
        // 4. Углы ориентации 
        resultAngles[3] = 0.0;
        resultAngles[4] = targetTheta;
        resultAngles[5] = 0.0;
        
        // Проверка пределов
        for (int i = 0; i < 6; i++) {
            if (resultAngles[i] < -PI || resultAngles[i] > PI) {
                std::cout << "ОШИБКА: Сустав " << (i+1) << " выходит за пределы!" << std::endl;
                return false;
            }
        }
        
        return true;
        
    } catch (const std::exception& e) {
        std::cout << "ОШИБКА в расчетах: " << e.what() << std::endl;
        return false;
    }
}

// ==================== ФУНКЦИИ УПРАВЛЕНИЯ ДВИЖЕНИЕМ ====================

/**
 * Эмуляция движения к заданным углам
 */
void moveToAngles(float targetAngles[6]) {
    std::cout << "\n=== НАЧАЛО ДВИЖЕНИЯ ===" << std::endl;
    
    // Установка режима работы (зеленый)
    statusLED.setWorking();
    
    // Расчет разницы углов
    float angleDiffs[6];
    for (int i = 0; i < 6; i++) {
        angleDiffs[i] = targetAngles[i] - currentAngles[i];
        std::cout << "Сустав " << (i+1) << ": " 
                  << radToDegStr(currentAngles[i]) << " → " 
                  << radToDegStr(targetAngles[i]) 
                  << " (Δ=" << radToDegStr(angleDiffs[i]) << ")" << std::endl;
    }
    
    // Расчет времени движения
    float maxAngleDiff = 0;
    for (int i = 0; i < 6; i++) {
        if (fabs(angleDiffs[i]) > maxAngleDiff) {
            maxAngleDiff = fabs(angleDiffs[i]);
        }
    }
    
    // Эмуляция движения с визуализацией
    int steps = 10; // Количество шагов для плавности
    for (int step = 0; step <= steps; step++) {
        float progress = (float)step / steps;
        
        // Отображение прогресса на световой индикации
        statusLED.showProgress(progress);
        
        // Вывод прогресса в консоль
        if (step % 2 == 0) {
            std::cout << "  Прогресс: [" << std::string(progress * 20, '=') 
                      << std::string(20 - progress * 20, ' ') << "] " 
                      << int(progress * 100) << "%\r";
            std::cout.flush();
        }
        
        // Интерполяция углов
        for (int i = 0; i < 6; i++) {
            currentAngles[i] += angleDiffs[i] / steps;
        }
        
        // Проверка аварийной остановки
        if (emergencyStop) {
            std::cout << "\n\n!!! ДВИЖЕНИЕ ПРЕРВАНО - АВАРИЙНАЯ ОСТАНОВКА !!!" << std::endl;
            statusLED.setEmergency();
            return;
        }
        
        ::delay(100); // Имитация времени движения
        
        // Обновление световой индикации
        statusLED.update();
    }
    
    // Финализация углов
    for (int i = 0; i < 6; i++) {
        currentAngles[i] = targetAngles[i];
    }
    
    // Расчет новой позиции
    float x, y, z;
    forwardKinematics(currentAngles, x, y, z);
    
    std::cout << "\n\n✓ ДВИЖЕНИЕ ЗАВЕРШЕНО" << std::endl;
    std::cout << "Новая позиция: X=" << formatFloat(x, 3) 
              << "м, Y=" << formatFloat(y, 3) 
              << "м, Z=" << formatFloat(z, 3) << "м" << std::endl;
    
    // Кратковременная индикация успеха
    statusLED.setSuccess();
    ::delay(500);
    
    // Возврат в режим ожидания
    statusLED.setWaiting();
}

/**
 * Движение к заданным координатам
 */
void moveToCoordinates(float x, float y, float z, float phi, float theta, float psi) {
    std::cout << "\n=== РАСЧЕТ ОБРАТНОЙ КИНЕМАТИКИ ===" << std::endl;
    std::cout << "Целевые координаты: X=" << formatFloat(x) 
              << "м, Y=" << formatFloat(y) 
              << "м, Z=" << formatFloat(z) << "м" << std::endl;
    std::cout << "Ориентация: φ=" << radToDegStr(phi) 
              << ", θ=" << radToDegStr(theta) 
              << ", ψ=" << radToDegStr(psi) << std::endl;
    
    float targetAngles[6];
    if (inverseKinematics(x, y, z, phi, theta, psi, targetAngles)) {
        std::cout << "✓ Обратная кинематика успешно рассчитана" << std::endl;
        moveToAngles(targetAngles);
    } else {
        std::cout << "✗ Ошибка при расчете обратной кинематики" << std::endl;
        statusLED.setError();
        ::delay(1000);
        statusLED.setWaiting();
    }
}

// ==================== ФУНКЦИИ БЕЗОПАСНОСТИ ====================

/**
 * Калибровка (эмуляция поиска нуля)
 */
void homeAllAxes() {
    std::cout << "\n=== КАЛИБРОВКА МАНИПУЛЯТОРА ===" << std::endl;
    
    // Установка режима калибровки (белый)
    statusLED.setCalibrating();
    
    const char* axisNames[6] = {"Базовая ось (θ1)", "Плечо (θ2)", "Локоть (θ3)", 
                                "Запястье (θ4)", "Поворот кисти (θ5)", "Захват (θ6)"};
    
    for (int axis = 0; axis < 6; axis++) {
        std::cout << "\n" << axisNames[axis] << ": поиск нуля... ";
        
        // Имитация движения к концевому датчику
        for (int i = 0; i < 5; i++) {
            ::delay(150);
            std::cout << ".";
            
            // Обновление индикации прогресса
            float progress = (axis * 5 + i + 1) / 30.0f; // 6 осей * 5 точек
            statusLED.showProgress(progress);
            statusLED.update();
        }
        
        // Имитация отъезда от датчика
        std::cout << " отход ";
        ::delay(300);
        
        currentAngles[axis] = 0.0;
        std::cout << " ✓ найден ноль" << std::endl;
        
        // Проверка аварийной остановки
        if (emergencyStop) {
            std::cout << "\n!!! КАЛИБРОВКА ПРЕРВАНА !!!" << std::endl;
            statusLED.setEmergency();
            return;
        }
    }
    
    isHomed = true;
    std::cout << "\n✓ КАЛИБРОВКА ЗАВЕРШЕНА УСПЕШНО" << std::endl;
    std::cout << "✓ ВСЕ ОСИ УСТАНОВЛЕНЫ В НУЛЕВОЕ ПОЛОЖЕНИЕ" << std::endl;
    
    // Индикация успешной калибровки
    statusLED.setSuccess();
    ::delay(1000);
    statusLED.setWaiting();
}

/**
 * Обработчик экстренной остановки
 */
void emergencyStopHandler() {
    std::cout << "\n\n!!! ЭКСТРЕННАЯ ОСТАНОВКА !!!" << std::endl;
    emergencyStop = true;
    
    // Активация аварийной индикации (мигающий красный)
    statusLED.setEmergency();
    
    // Мигание "светодиода" в консоли
    for (int i = 0; i < 5; i++) {
        std::cout << "[СТОП] ";
        std::cout.flush();
        ::delay(200);
        statusLED.update();
    }
    
    emergencyStop = false;
    std::cout << "\n✓ Аварийная остановка снята" << std::endl;
    
    // Возврат к обычной индикации
    statusLED.setWaiting();
}

/**
 * Переключение режима паузы
 */
void togglePause() {
    systemPaused = !systemPaused;
    
    if (systemPaused) {
        std::cout << "\n=== СИСТЕМА ПРИОСТАНОВЛЕНА ===" << std::endl;
        std::cout << "Используйте команду PAUSE для возобновления работы" << std::endl;
        statusLED.setPause();
    } else {
        std::cout << "\n=== СИСТЕМА ВОЗОБНОВЛЕНА ===" << std::endl;
        statusLED.setWaiting();
    }
}

// ==================== ФУНКЦИИ СВЯЗИ И УПРАВЛЕНИЯ ====================

/**
 * Вывод текущего положения
 */
void getCurrentPosition() {
    float x, y, z;
    forwardKinematics(currentAngles, x, y, z);
    
    std::cout << "\n=== ТЕКУЩЕЕ ПОЛОЖЕНИЕ МАНИПУЛЯТОРА ===" << std::endl;
    
    std::cout << "Координаты инструмента:" << std::endl;
    std::cout << "  X = " << formatFloat(x) << " м" << std::endl;
    std::cout << "  Y = " << formatFloat(y) << " м" << std::endl;
    std::cout << "  Z = " << formatFloat(z) << " м" << std::endl;
    
    std::cout << "\nУглы суставов:" << std::endl;
    for (int i = 0; i < 6; i++) {
        std::cout << "  θ" << (i+1) << " = " << formatFloat(currentAngles[i], 4) 
                  << " рад (" << radToDegStr(currentAngles[i]) << ")" << std::endl;
    }
    
    std::cout << "\nСтатус системы:" << std::endl;
    std::cout << "  Калибровка: " << (isHomed ? "ВЫПОЛНЕНА ✓" : "НЕ ВЫПОЛНЕНА ✗") << std::endl;
    std::cout << "  Аварийный стоп: " << (emergencyStop ? "АКТИВЕН ✗" : "НЕ АКТИВЕН ✓") << std::endl;
    std::cout << "  Режим паузы: " << (systemPaused ? "АКТИВЕН ✓" : "НЕ АКТИВЕН ✗") << std::endl;
    std::cout << "  Индикация: " << 
        (emergencyStop ? "АВАРИЯ (красный)" : 
         systemPaused ? "ПАУЗА (желтый)" : 
         waitingForCommand ? "ОЖИДАНИЕ (синий)" : "РАБОТА (зеленый)") << std::endl;
}

/**
 * Переход в одну из трех позиций
 */
void goToPosition(int posIndex) {
    if (posIndex < 0 || posIndex > 2) {
        std::cout << "ОШИБКА: Доступные позиции: 0, 1, 2" << std::endl;
        statusLED.setError();
        ::delay(500);
        statusLED.setWaiting();
        return;
    }
    
    if (systemPaused) {
        std::cout << "ОШИБКА: Система в режиме паузы!" << std::endl;
        std::cout << "Используйте команду PAUSE для возобновления работы" << std::endl;
        return;
    }
    
    const char* posNames[3] = {"НУЛЕВАЯ (стартовая)", "РАБОЧАЯ 1", "РАБОЧАЯ 2"};
    float* targetAngles = nullptr;
    
    switch(posIndex) {
        case 0:
            targetAngles = (float*)POSITION_0;
            break;
        case 1:
            targetAngles = (float*)POSITION_1;
            break;
        case 2:
            targetAngles = (float*)POSITION_2;
            break;
    }
    
    std::cout << "\n>>> ПЕРЕХОД В ПОЗИЦИЮ " << posIndex << ": " << posNames[posIndex] << std::endl;
    moveToAngles(targetAngles);
}

/**
 * Автоматический цикл перемещений
 */
void autoCycle() {
    std::cout << "\n=== ЗАПУСК АВТОМАТИЧЕСКОГО ЦИКЛА ===" << std::endl;
    
    std::cout << "Шаг 1: Позиция 0 (начальная)" << std::endl;
    goToPosition(0);
    ::delay(1000);
    
    std::cout << "\nШаг 2: Позиция 1 (рабочая)" << std::endl;
    goToPosition(1);
    ::delay(1000);
    
    std::cout << "\nШаг 3: Позиция 2 (рабочая)" << std::endl;
    goToPosition(2);
    ::delay(1000);
    
    std::cout << "\nШаг 4: Возврат в позицию 0" << std::endl;
    goToPosition(0);
    
    std::cout << "\n✓ АВТОМАТИЧЕСКИЙ ЦИКЛ ЗАВЕРШЕН" << std::endl;
}

/**
 * Вывод справки по командам
 */
void printHelp() {
    std::cout << "\n" << std::string(60, '=') << std::endl;
    std::cout << "             СПРАВКА ПО КОМАНДАМ VKR" << std::endl;
    std::cout << std::string(60, '=') << std::endl;
    
    std::cout << "\nОСНОВНЫЕ КОМАНДЫ:" << std::endl;
    std::cout << "  HELP                 - Эта справка" << std::endl;
    std::cout << "  HOME                 - Калибровка маниплятора" << std::endl;
    std::cout << "  STATUS               - Текущее положение и углы" << std::endl;
    std::cout << "  GO 0|1|2             - Переход в позицию 0, 1 или 2" << std::endl;
    std::cout << "  CYCLE                - Автоматический цикл (0→1→2→0)" << std::endl;
    std::cout << "  PAUSE                - Включить/выключить режим паузы" << std::endl;
    std::cout << "  STOP                 - Аварийная остановка" << std::endl;
    std::cout << "  RESET                - Сброс системы" << std::endl;
    std::cout << "  LED_TEST             - Тест световой индикации" << std::endl;
    std::cout << "  EXIT                 - Выход из программы" << std::endl;
    
    std::cout << "\nРАСШИРЕННЫЕ КОМАНДЫ:" << std::endl;
    std::cout << "  MOVE_ANGLES a1 a2 a3 a4 a5 a6" << std::endl;
    std::cout << "              - Движение к заданным углам (в радианах)" << std::endl;
    std::cout << "  MOVE_POS x y z φ θ ψ" << std::endl;
    std::cout << "              - Движение к координатам с ориентацией" << std::endl;
    
    std::cout << "\nСИСТЕМА ИНДИКАЦИИ:" << std::endl;
    std::cout << "  Синий цвет     - Ожидание команды" << std::endl;
    std::cout << "  Зеленый цвет   - Выполнение движения" << std::endl;
    std::cout << "  Желтый цвет    - Режим паузы" << std::endl;
    std::cout << "  Белый цвет     - Калибровка" << std::endl;
    std::cout << "  Красный цвет   - Ошибка" << std::endl;
    std::cout << "  Мигающий красный - Аварийная остановка" << std::endl;
    std::cout << "  Мигающий зеленый - Успешное завершение" << std::endl;
    
    std::cout << "\nПРИМЕРЫ:" << std::endl;
    std::cout << "  GO 1                 - Переход в рабочую позицию 1" << std::endl;
    std::cout << "  MOVE_ANGLES 0 0.5 0.3 0 0 0" << std::endl;
    std::cout << "  MOVE_POS 0.3 0.2 0.4 0 1.57 0" << std::endl;
    
    std::cout << "\n" << std::string(60, '=') << std::endl;
}

/**
 * Тест световой индикации
 */
void testLEDIndication() {
    std::cout << "\n=== ТЕСТ СВЕТОВОЙ ИНДИКАЦИИ ===" << std::endl;
    
    std::cout << "1. Режим ожидания (синий)" << std::endl;
    statusLED.setWaiting();
    ::delay(1000);
    
    std::cout << "2. Режим работы (зеленый)" << std::endl;
    statusLED.setWorking();
    ::delay(1000);
    
    std::cout << "3. Режим паузы (желтый)" << std::endl;
    statusLED.setPause();
    ::delay(1000);
    
    std::cout << "4. Режим калибровки (белый)" << std::endl;
    statusLED.setCalibrating();
    ::delay(1000);
    
    std::cout << "5. Режим ошибки (красный)" << std::endl;
    statusLED.setError();
    ::delay(1000);
    
    std::cout << "6. Аварийный режим (мигающий красный)" << std::endl;
    statusLED.setEmergency();
    for (int i = 0; i < 3; i++) {
        ::delay(500);
        statusLED.update();
    }
    
    std::cout << "7. Режим успеха (мигающий зеленый)" << std::endl;
    statusLED.setSuccess();
    for (int i = 0; i < 3; i++) {
        ::delay(500);
        statusLED.update();
    }
    
    std::cout << "8. Демонстрация прогресса" << std::endl;
    for (int i = 0; i <= 10; i++) {
        statusLED.showProgress(i / 10.0f);
        ::delay(200);
    }
    
    std::cout << "\n✓ ТЕСТ ИНДИКАЦИИ ЗАВЕРШЕН" << std::endl;
    statusLED.setWaiting();
}

/**
 * Обработка команды MOVE_ANGLES
 */
void processMoveAngles(const std::string& params) {
    std::istringstream iss(params);
    float angles[6];
    bool success = true;
    
    for (int i = 0; i < 6; i++) {
        if (!(iss >> angles[i])) {
            success = false;
            break;
        }
    }
    
    if (success) {
        if (systemPaused) {
            std::cout << "ОШИБКА: Система в режиме паузы!" << std::endl;
            return;
        }
        moveToAngles(angles);
    } else {
        std::cout << "ОШИБКА: Неверный формат параметров" << std::endl;
        std::cout << "Используйте: MOVE_ANGLES θ1 θ2 θ3 θ4 θ5 θ6" << std::endl;
        statusLED.setError();
        ::delay(500);
        statusLED.setWaiting();
    }
}

/**
 * Обработка команды MOVE_POS
 */
void processMovePos(const std::string& params) {
    std::istringstream iss(params);
    float coords[6];
    bool success = true;
    
    for (int i = 0; i < 6; i++) {
        if (!(iss >> coords[i])) {
            success = false;
            break;
        }
    }
    
    if (success) {
        if (systemPaused) {
            std::cout << "ОШИБКА: Система в режиме паузы!" << std::endl;
            return;
        }
        moveToCoordinates(coords[0], coords[1], coords[2], 
                         coords[3], coords[4], coords[5]);
    } else {
        std::cout << "ОШИБКА: Неверный формат параметров" << std::endl;
        std::cout << "Используйте: MOVE_POS X Y Z φ θ ψ" << std::endl;
        statusLED.setError();
        ::delay(500);
        statusLED.setWaiting();
    }
}

/**
 * Обработка входящих команд
 */
void processCommand(const std::string& command) {
    if (command.empty()) return;
    
    std::string upperCmd = command;
    std::transform(upperCmd.begin(), upperCmd.end(), upperCmd.begin(), ::toupper);
    
    std::cout << "\n>> " << command << std::endl;
    
    if (upperCmd == "HELP" || upperCmd == "?") {
        printHelp();
        
    } else if (upperCmd == "HOME") {
        homeAllAxes();
        
    } else if (upperCmd == "STATUS" || upperCmd == "GET_POSITION") {
        getCurrentPosition();
        
    } else if (upperCmd.substr(0, 3) == "GO ") {
        int pos = std::stoi(upperCmd.substr(3));
        goToPosition(pos);
        
    } else if (upperCmd == "CYCLE" || upperCmd == "AUTO_CYCLE") {
        if (systemPaused) {
            std::cout << "ОШИБКА: Система в режиме паузы!" << std::endl;
            return;
        }
        autoCycle();
        
    } else if (upperCmd == "PAUSE") {
        togglePause();
        
    } else if (upperCmd == "STOP" || upperCmd == "ESTOP") {
        emergencyStopHandler();
        
    } else if (upperCmd == "RESET") {
        std::cout << "\n>>> СБРОС СИСТЕМЫ <<<" << std::endl;
        isHomed = false;
        emergencyStop = false;
        systemPaused = false;
        for (int i = 0; i < 6; i++) currentAngles[i] = 0;
        statusLED.setWaiting();
        std::cout << "✓ Система сброшена в начальное состояние" << std::endl;
        
    } else if (upperCmd == "LED_TEST") {
        testLEDIndication();
        
    } else if (upperCmd.substr(0, 11) == "MOVE_ANGLES") {
        processMoveAngles(upperCmd.substr(12));
        
    } else if (upperCmd.substr(0, 9) == "MOVE_POS ") {
        processMovePos(upperCmd.substr(9));
        
    } else if (upperCmd == "EXIT" || upperCmd == "QUIT") {
        std::cout << "\nЗавершение работы манипулятора VKR..." << std::endl;
        
        // Анимация выключения
        std::cout << "Выключение световой индикации..." << std::endl;
        for (int i = 0; i < 3; i++) {
            statusLED.setSuccess();
            ::delay(200);
            statusLED.turnOff();
            ::delay(200);
        }
        
        std::cout << "Спасибо за использование!" << std::endl;
        exit(0);
        
    } else {
        std::cout << "ОШИБКА: Неизвестная команда" << std::endl;
        std::cout << "Введите HELP для списка команд" << std::endl;
        statusLED.setError();
        ::delay(500);
        statusLED.setWaiting();
    }
}

// ==================== ГЛАВНАЯ ФУНКЦИЯ ====================

int main() {
    // Инициализация
    std::srand(static_cast<unsigned int>(std::time(nullptr)));
    
    // Приветственное сообщение
    std::cout << "\n" << std::string(70, '=') << std::endl;
    std::cout << "         СИСТЕМА УПРАВЛЕНИЯ 6-ОСЕВЫМ МАНИПУЛЯТОРОМ VKR" << std::endl;
    std::cout << std::string(70, '=') << std::endl;
    
    // Информация о системе
    std::cout << "\nПАРАМЕТРЫ МАНИПУЛЯТОРА:" << std::endl;
    std::cout << "  - Количество осей: 6" << std::endl;
    std::cout << "  - Тип: Робот-манипулятор VKR" << std::endl;
    std::cout << "  - Рабочее пространство: 0.5×0.5×0.5 м" << std::endl;
    std::cout << "  - Точность позиционирования: ±0.1°" << std::endl;
    std::cout << "  - Система индикации: Адресная RGB-лента (12 светодиодов)" << std::endl;
    
    // Запуск световой индикации
    statusLED.startupAnimation();
    
    // Автоматическая калибровка
    std::cout << "\n" << std::string(50, '-') << std::endl;
    std::cout << "Запуск автоматической калибровки..." << std::endl;
    homeAllAxes();
    
    // Переход в стартовую позицию
    std::cout << "\nПереход в стартовую позицию..." << std::endl;
    goToPosition(0);
    
    // Готовность к работе
    std::cout << "\n" << std::string(70, '=') << std::endl;
    std::cout << "        МАНИПУЛЯТОР ГОТОВ К РАБОТЕ!" << std::endl;
    std::cout << "      СВЕТОВАЯ ИНДИКАЦИЯ АКТИВИРОВАНА" << std::endl;
    std::cout << std::string(70, '=') << std::endl;
    
    // Основной цикл обработки команд
    std::string input;
    while (true) {
        std::cout << "\nVKR> ";
        std::getline(std::cin, input);
        
        if (!input.empty()) {
            processCommand(input);
        }
        
        // Обновление световой индикации
        statusLED.update();
        
        // Имитация мигания светодиода в режиме ожидания
        static unsigned long lastBlink = 0;
        if (waitingForCommand && !systemPaused && !emergencyStop && millis() - lastBlink > 1000) {
            // Мягкое мигание в режиме ожидания
            if ((millis() / 1000) % 2 == 0) {
                // Легкое затемнение для эффекта дыхания
                std::cout << "\r[Ожидание команды]   ";
            } else {
                std::cout << "\r[Ожидание команды . ] ";
            }
            std::cout.flush();
            lastBlink = millis();
        }
    }
    
    return 0;
}

#else
// ============= ВЕРСИЯ ДЛЯ ARDUINO =============
// Ваш оригинальный код Arduino остается без изменений
// (Для реальной RGB-ленты потребуется библиотека, например Adafruit_NeoPixel)

#include <Arduino.h>
// ... ваш исходный код Arduino

#endif