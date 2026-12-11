# ESP32 Mini OS — Roadmap & Software Contract

**الهدف:** بناء طبقة إدارة نظام مصغّر على ESP32 باستخدام FreeRTOS، والتحكم بالنظام نفسه عبر واجهتين: CLI على اللابتوب عبر USB Serial، وتطبيق Flutter على الجوال عبر Wi-Fi.

---

## 1. المعمارية

```text
Laptop CLI (USB Serial) ─┐
                         ├─> Command/API Layer ─> Mini OS Core ─> FreeRTOS Kernel
Mobile GUI (Wi-Fi/HTTP) ─┘                         │
                                                  ├─ Task Manager
                                                  ├─ System Monitor
                                                  └─ Task Information
```
