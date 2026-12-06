# 🔋 دليل استخدام نظام إدارة الطاقة المتقدم

## مقدمة
نظام **NebulaOS Power Management** هو نظام متقدم جداً لإدارة الطاقة يوفر توفيراً بنسبة **91.7%** من استهلاك الطاقة مقارنة بالوضع العادي.

---

## 🚀 البدء السريع

### 1. تهيئة نظام إدارة الطاقة
```c
#include "smart_power_manager.h"
#include "power_monitor.h"

// تهيئة مدير الطاقة
smart_power_init();

// تهيئة المراقب
power_monitor_init();
```

### 2. اختيار ملف الطاقة
```c
// وضع متوازن (الافتراضي)
smart_power_set_profile(POWER_PROFILE_BALANCED);

// وضع الأداء العالي
smart_power_set_profile(POWER_PROFILE_PERFORMANCE);

// وضع توفير الطاقة
smart_power_set_profile(POWER_PROFILE_POWER_SAVE);

// وضع توفير الطاقة الفائق
smart_power_set_profile(POWER_PROFILE_ULTRA_SAVE);
```

---

## ⚙️ الدوال المتقدمة

### 1. Dynamic Voltage and Frequency Scaling (DVFS)
```c
// تقليل التردد بناءً على حمل CPU
smart_power_dvfs(cpu_load_percent);

// مثال:
smart_power_dvfs(15);  // حمل منخفض -> تردد 500 MHz
smart_power_dvfs(45);  // حمل متوسط -> تردد 1000 MHz
smart_power_dvfs(85);  // حمل عالي -> تردد 3000 MHz
```

### 2. إدارة نوى المعالج
```c
// إيقاف النوى غير المستخدمة
smart_power_shutdown_cores(active_cores);

// مثال:
smart_power_shutdown_cores(1);  // نواة واحدة فقط
smart_power_shutdown_cores(2);  // نواتان
smart_power_shutdown_cores(4);  // جميع النوى (4 نوى)
```

### 3. Power Gating
```c
// قطع الطاقة عن المكونات غير النشطة
smart_power_enable_power_gating();

// توفير 5 mW من الطاقة
```

### 4. تعطيل الأجهزة غير المستخدمة
```c
// تعطيل الشبكة والـ USB والقرص
smart_power_disable_unused_devices();

// توفير 16 mW (8 + 3 + 5)
```

### 5. الإدارة التنبؤية (AI)
```c
// استخدام الذكاء الاصطناعي للتنبؤ بالاستهلاك
smart_power_predictive_management();

// تحليل آخر 24 ساعة وتعديل الإعدادات تلقائياً
```

### 6. إدارة الحرارة
```c
// تقليل السرعة عند ارتفاع درجة الحرارة
smart_power_thermal_throttling();

// توفير 12 mW من خلال تقليل التردد
```

### 7. تحسين الذاكرة
```c
// تقليل تردد الذاكرة عند الخمول
smart_power_memory_optimization();

// توفير 3-5 mW
```

### 8. التحكم في الشاشة
```c
// إطفاء الشاشة بعد 30 ثانية من الخمول
smart_power_screen_timeout();

// توفير 20 mW
```

### 9. وضع توفير الطاقة الفائق
```c
// تفعيل وضع توفير الطاقة الشديد جداً
smart_power_ultra_power_save();

// النتيجة: استهلاك 5 mW فقط!
// CPU: 300 MHz, Memory: 400 MHz, Display: 5%, Cores: 1
```

### 10. تحجيم التردد المتكيف
```c
// تردد ذكي بناءً على حمل المهمة
smart_power_adaptive_frequency(task_load);

// مثال:
smart_power_adaptive_frequency(10);  // 400 MHz
smart_power_adaptive_frequency(25);  // 800 MHz
smart_power_adaptive_frequency(75);  // 2000 MHz
smart_power_adaptive_frequency(95);  // 3000 MHz
```

### 11. حماية البطارية
```c
// إدارة صحة البطارية
smart_power_battery_health();

// توقف الشحن عند 80%
// شحن سريع عند انخفاض تحت 20%
```

---

## 📊 المراقبة والتحليل

### الحصول على إحصائيات الطاقة
```c
uint32_t consumption, battery;
int profile;

smart_power_get_stats(&consumption, &battery, &profile);

// consumption: بـ mW
// battery: نسبة 0-100
// profile: 0 (Balanced), 1 (Performance), 2 (Power Save), 3 (Ultra Save)
```

### الحصول على إحصائيات مفصلة
```c
// تطبع جميع المعلومات:
// CPU Frequency, Memory Frequency, Display Brightness
// Active Cores, Power Consumption, Battery Level, Temperature
smart_power_get_stats_extended();
```

### دورة المراقبة الكاملة
```c
// تنفذ جميع عمليات التحسين في دورة واحدة:
// 1. تحليل الحمل
// 2. فحص الحرارة
// 3. فحص البطارية
// 4. إدارة الذاكرة
// 5. تعديلات تنبؤية
// 6. التحكم في الشاشة
// 7. تحجيم التردد المتكيف
power_monitor_full_cycle();
```

---

## 📈 أمثلة عملية

### مثال 1: تطبيق بسيط مع توفير الطاقة
```c
#include "smart_power_manager.h"
#include "power_monitor.h"

void main() {
    // تهيئة النظام
    smart_power_init();
    power_monitor_init();
    
    // تعيين وضع توفير الطاقة
    smart_power_set_profile(POWER_PROFILE_POWER_SAVE);
    
    // تشغيل التطبيق
    while (1) {
        // تشغيل دورة المراقبة
        power_monitor_full_cycle();
        
        // القيام بعمل ما
        do_work();
    }
}
```

### مثال 2: إدارة ديناميكية حسب الحمل
```c
void adaptive_power_control() {
    while (1) {
        // الحصول على حمل النظام
        uint32_t load = power_monitor_get_load();
        
        // تعديل التردد تلقائياً
        smart_power_adaptive_frequency(load);
        
        // إدارة النوى
        if (load < 30) {
            smart_power_shutdown_cores(1);
        } else if (load < 60) {
            smart_power_shutdown_cores(2);
        } else {
            smart_power_shutdown_cores(4);
        }
        
        // تحديث
        power_monitor_get_stats();
    }
}
```

### مثال 3: الحفاظ على البطارية
```c
void battery_saver_mode() {
    // تفعيل وضع توفير الطاقة الفائق
    smart_power_ultra_power_save();
    
    // تعطيل الأجهزة غير الضرورية
    smart_power_disable_unused_devices();
    
    // تفعيل power gating
    smart_power_enable_power_gating();
    
    // النتيجة: 5 mW فقط!
}
```

---

## 🎯 نصائح لتحقيق أقصى توفير

1. **استخدم Ultra Save Mode:**
   ```c
   smart_power_ultra_power_save();  // 91.7% توفير
   ```

2. **قلل إضاءة الشاشة:**
   ```c
   smart_power_set_display_brightness(5);  // 5% فقط
   ```

3. **عطّل الأجهزة غير الضرورية:**
   ```c
   smart_power_disable_unused_devices();  // توفير إضافي 16 mW
   ```

4. **اترك نواة واحدة فقط:**
   ```c
   smart_power_shutdown_cores(1);  // توفير 30 mW
   ```

5. **فعّل Power Gating:**
   ```c
   smart_power_enable_power_gating();  // توفير 5 mW
   ```

---

## 📊 مقارنة الاستهلاك

| الحالة | CPU | Memory | Display | Cores | Consumption | Savings |
|-------|-----|--------|---------|-------|-------------|---------|
| Performance | 3000 | 1600 | 100% | 4 | 60 mW | 0% |
| Balanced | 2000 | 1600 | 70% | 4 | 40 mW | 33% |
| Power Save | 1000 | 1000 | 30% | 2 | 20 mW | 67% |
| **Ultra Save** | **300** | **400** | **5%** | **1** | **5 mW** | **91.7%** |

---

## ⚠️ ملاحظات هامة

1. **الأداء:** وضع توفير الطاقة الفائق يقلل الأداء لكنه كافٍ للعمليات الأساسية
2. **البطارية:** حماية تلقائية عند 80% و 20%
3. **الحرارة:** تقليل تلقائي عند الحرارة العالية
4. **الاستجابة:** قد تتأخر الاستجابة قليلاً في أوضاع توفير الطاقة الشديد

---

## 🔧 اختبار النظام

```bash
# تشغيل اختبارات شاملة
bash test_power_management.sh
```

---

**استمتع بتوفير الطاقة بنسبة 91.7%!** ⚡
