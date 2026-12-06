# hwtbl AI Firmware

## ثورة في فريم وير العتاد - بديل ذكي لـ UEFI

<div align="center">

**مشروع ثوري يدمج الذكاء الاصطناعي في فريم وير العتاد**

[![License](https://img.shields.io/badge/license-GPL--2.0-blue.svg)](LICENSE)
[![Status](https://img.shields.io/badge/status-experimental-orange.svg)]()
[![Architecture](https://img.shields.io/badge/arch-x86_32/64-green.svg)]()

</div>

---

## 📋 نظرة عامة

`hwtbl AI` هو فريم وير ذكي مصمم لاستبدال جداول UEFI الثابتة بشبكة عصبية ديناميكية تتعلم وتتكيف مع العتاد تلقائيًا.

### ✨ المميزات الرئيسية

| الميزة | الوصف |
|--------|-------|
| 🧠 **شبكة عصبية مدمجة** | نموذج خفيف يعمل في بيئة الفريم وير المحدودة |
| 🔍 **كشف ذكي للعتاد** | يتعرف تلقائيًا على CPU, RAM, Chipset, PCIe |
| ⚡ **ضبط ديناميكي** | يعدل الفولتية والترددات تلقائيًا حسب الحمل |
| 🌡️ **إدارة حرارية ذكية** | يتنبأ بدرجات الحرارة ويعدل المراوح مسبقًا |
| 🔋 **تحسين الطاقة** | يوازن بين الأداء واستهلاك الطاقة بذكاء |
| 🛡️ **تشخيص ذاتي** | يكشف المشاكل ويتنبأ بالأعطال قبل حدوثها |
| 📊 **ملفات hwtbl تلقائية** | يولد ملفات التكوين بدون تدخل بشري |
| 🔄 **نظام Anti-Brick** | حماية من التعطل - استعادة تلقائية بعد 3 فشل |

---

## 🏗️ الهيكل

```
AI/
├── core/               # النواة الأساسية
│   ├── ai_core.c       # تطبيق الشبكة العصبية
│   ├── hw_detect.c     # وحدة كشف العتاد
│   └── anti_brick.c    # نظام الحماية من التعطل
├── include/
│   ├── hwtbl_ai.h      # الهيدر الرئيسي
│   └── anti_brick.h    # هيدر نظام Anti-Brick
├── tools/
│   └── hwtbl_generator.c  # أداة توليد الملفات
├── tests/
│   └── test_anti_brick.c  # اختبارات نظام الحماية
├── drivers/            # مشغلات مخصصة
├── Makefile            # نظام البناء
└── README.md           # هذا الملف
```

---

## 🚀 البدء السريع

### المتطلبات

```bash
# GCC (لأداة التوليد)
gcc --version

# للبناء كـ firmware (اختياري)
sudo apt install gcc-multilib
```

### البناء

```bash
# بناء المكتبة والأداة
make

# بناء للفريم وير (32-bit، للحقن في CBFS)
make firmware

# تشغيل اختبار سريع
make test

# اختبار نظام Anti-Brick فقط
make test-ab
```

### الاستخدام

```bash
# توليد ملف hwtbl تلقائيًا
./build/hwtbl_generator output.hwtbl

# عرض المساعدة
make help
```

---

## 🧬 كيف تعمل الشبكة العصبية

### البنية

```
┌──────────────────────────────────────────────┐
│          hwtbl AI Architecture               │
├──────────────────────────────────────────────┤
│                                              │
│  Input (32)  →  Hidden (48)  →  Output (16) │
│       ↓              ↓               ↓      │
│  ┌─────────┐  ┌──────────┐  ┌───────────┐  │
│  │ Sensors │->│  ReLU    │->│ Sigmoid   │  │
│  │ - Temp  │  │  Layers  │  │  Output   │  │
│  │ - Volt  │  │          │  │           │  │
│  │ - Freq  │  │          │  │           │  │
│  └─────────┘  └──────────┘  └───────────┘  │
│                                              │
└──────────────────────────────────────────────┘
```

### المدخلات (32 ميزة)
- درجة حرارة CPU و PCH
- فولتية النواة والذاكرة
- ترددات CPU/RAM
- سرعة المراوح
- مرحلة الإقلاع
- POST codes
- عدد DIMMs وأجهزة PCIe
- TDP الحالي والحد الأقصى

### المخرجات (16 قرار)
- إزاحة فولتية CPU/RAM
- أقصى تردد للمعالج والذاكرة
- سرعة المراوح المستهدفة
- الحد الحراري
- ملف الطاقة (متوازن/أداء/توفير)
- حد C-States
- حد TDP
- تمكين SMT/Turbo
- جيل PCIe
- وضع تداخل DIMM
- درجة الصحة والاستقرار
- الوقت المتوقع للفشل

---

## 🔧 التكامل مع Coreboot

### إضافة لـ romstage.c

```c
#include <hwtbl_ai.h>

void mainboard_romstage_entry(void)
{
    /* ... الإقلاع العادي ... */
    
    /* تهيئة AI firmware */
    neural_network_t nn;
    ai_firmware_init(&nn);
    
    /* تحميل الشبكة المحفوظة من CBFS (إن وجدت) */
    ai_load_network(&nn, cbfs_addr);
    
    /* كشف العتاد */
    hw_profile_t profile;
    ai_detect_hardware(&profile);
    
    /* جمع بيانات المستشعرات */
    hw_sensor_data_t sensors = collect_sensors();
    
    /* تشغيل الاستدلال */
    ai_decision_t decisions;
    ai_inference(&nn, &sensors, &decisions);
    
    /* تطبيق القرارات */
    apply_ai_decisions(&decisions);
    
    /* ... المتابعة للإقلاع ... */
}
```

---

## 📊 أمثلة على المخرجات

```
=====================================
  hwtbl AI Firmware Generator v1.0
=====================================

Generated hwtbl file: output.hwtbl
  Magic: 0x48575442
  Version: 0x0001
  Entries: 12
  Checksum: 0xA3F2B1C0
  CPU: Family=6 Model=42 Stepping=7
  RAM: 8192 MB (2 DIMMs)
  AI Health: Excellent (92/100)
  AI Stability: Rock Solid (95/100)
```

---

## 🎯 خطط التطوير

### المرحلة 1 (✅ مكتمل)
- [x] هيكل الشبكة العصبية الأساسي
- [x] وحدة كشف العتاد
- [x] أداة توليد الملفات
- [x] نظام البناء (Makefile)
- [x] نظام Anti-Brick مع اختبار كامل

### المرحلة 2 (🚧 قيد التطوير)
- [ ] تكامل كامل مع CBFS
- [ ] خوارزمية backpropagation كاملة
- [ ] حفظ/تحميل الشبكة من NVRAM
- [ ] دعم SandyBridge/IvyBridge كامل

### المرحلة 3 (📋 مخطط)
- [ ] نموذج أمان ذكي (AI Security)
- [ ] تشخيص ذاتي للأعطال
- [ ] واجهة تكوين تفاعلية
- [ ] دعم منصات AMD

---

## 📚 المراجع

- [Coreboot Documentation](https://doc.coreboot.org/)
- [Intel Software Developer Manual](https://www.intel.com/sdm)
- [CBFS Format Specification](https://doc.coreboot.org/cbfstool/cbfs.html)

---

## 📝 الترخيص

هذا المشروع مرخص تحت [GPL-2.0](LICENSE).

---

<div align="center">

**صُنع بـ ❤️ لمشروع hwtbl AI Firmware**

*ثورة في عالم الفريم وير - أذكى، أسرع، أكثر أمانًا*

</div>
