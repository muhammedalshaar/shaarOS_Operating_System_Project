/* تحديد نقطة البداية التي كتبناها في ملف الأسمبلي */
ENTRY(_start)

SECTIONS
{
    /* نظام GRUB يفضل تحميل النواة عند الميغابايت الأول في الذاكرة */
    . = 1M;

    /* دمج أكواد التنفيذ */
    .text BLOCK(4K) : ALIGN(4K)
    {
        *(.multiboot)
        *(.text)
    }

    /* دمج البيانات الثابتة المتغيرات */
    .rodata BLOCK(4K) : ALIGN(4K)
    {
        *(.rodata)
    }

    /* دمج البيانات المتغيرة */
    .data BLOCK(4K) : ALIGN(4K)
    {
        *(.data)
    }

    /* دمج الذاكرة العشوائية (Stack) */
    .bss BLOCK(4K) : ALIGN(4K)
    {
        *(COMMON)
        *(.bss)
    }
}