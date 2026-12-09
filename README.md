# Fayl tizimi utilitasi: katalogni rekursiv aylanish va nusxalash

- **F.I.Sh:** Beknazarov Ilyos
- **Guruh:** SRM003-2
- **Mavzu:** Fayl tizimi — katalogni rekursiv aylanish, fayl va kataloglarni nusxalash utilitasi

## Qisqa tavsif

Ushbu dastur C tilida yozilgan bo‘lib, operatsion tizimning fayl tizimi bilan ishlash imkoniyatlarini (`opendir`, `readdir`, `stat`, `mkdir`, buferli `fread`/`fwrite`) namoyish etadi. Dastur ham buyruqlar qatori (CLI) orqali, ham interaktiv menyu rejimida ishlaydi.

### Imkoniyatlari:
1. **Katalogni rekursiv aylanish (`scan`)** — papka va fayllarni daraxt ko‘rinishida chiqaradi, ruxsatlar va hajmni (`stat`) o‘qiydi, eng katta faylni hamda kengaytmalar bo‘yicha statistikani hisoblaydi.
2. **Rekursiv nusxalash (`copy`)** — alohida faylni yoki butun katalogni ichki papkalari bilan 8 KB bufer orqali nusxalaydi.
3. **Rekursiv qidirish (`find`)** — katalog ichidan nomi yoki kengaytmasiga ko‘ra fayl va papkalarni topadi.

## Loyiha tuzilmasi

```text
.
├── src/
│   ├── main.c       # CLI argumentlar va interaktiv menyu
│   ├── fs_ops.h     # Ma'lumot tuzilmalari va funksiya prototiplari
│   └── fs_ops.c     # Rekursiv aylanish, nusxalash va qidirish logikasi
├── Makefile
└── README.md
```

## Kompilyatsiya qilish

`Makefile` yordamida:
```bash
make
```

Yoki to‘g‘ridan-to‘g‘ri `gcc` bilan:
```bash
gcc -Wall -Wextra -std=c11 -O2 src/main.c src/fs_ops.c -o fsutil
```

## Ishga tushirish

Interaktiv menyu rejimida:
```bash
./fsutil
```

Buyruqlar qatori (CLI) orqali:
```bash
./fsutil scan .
./fsutil copy manba_papka manzil_papka
./fsutil find . .c
```
