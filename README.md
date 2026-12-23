# content-workbench

مساحة عمل **خاصة** للمحتوى الجديد (شورتات)، تحت حساب `proa28518-creator`.

## الفكرة

تحضير المحتوى قبل الريندر، باتباع الخطوات الخمس بالترتيب:

1. بناء البيئة
2. الكاميرات
3. تعزيز البيئة بالبلندر عبر أداة Blender Forge MCP
4. التلميع
5. التنظيف

وبعدها الريندر على GitHub Actions (20 shard) وتجميع الفريمات في MP4.

## الهيكل

| المسار | المحتوى |
|---|---|
| `scenes/` | ملفات الفيلم والمشاهد (`film.mjs`, `set.js`, ...) |
| `voice/` | الصوت (`vo_trimmed.wav`) وتوقيتات الكلمات (`words.json`) |
| `storyboard/` | السيناريو والستوري بورد |
| `assets/` | صور/خطوط/أصول تملكها أنت، مع ملفات التراخيص |
| `frames/` | فريمات الريندر (مستبعدة من Git) |
| `out/` | مخرجات MP4 (مستبعدة من Git) |

## الأدوات والقواعد

- **Creatorize Style Kit**: قواعدها مطبّقة على النسخة المحلية في `~/projects/extracted-style/`. لا يتم رفع محرك Creatorize أو قوالبها المحمية إلى هذا الريبو.
- **Blender Forge v9.1.0**: 8 hubs / 98 action / 48 skill، متاح عبر MCP في جلسة AntiGem.
- **HD-2D pipeline**: اختبار فيلم «الشبح» كامل بستايل HD-2D (خلفيات Godot 4.8 3D + شخصيات محرك الكارتون الشفافة + ffmpeg) على GitHub Actions. كل الخطوات والدروس في [hd2d/README.md](hd2d/README.md)، والمخرجات النهائية: `out/phantom_hd2d.mp4` (55.1 ث، 1080×1920، 30fps، بصوت وكتابة عربية).
- **الريندر**: الـ workflow المرجعي `Creatorize PBR Fleet Render (20 Shards)` موجود في `creatorize-pbr-studio`؛ وسكربتات HD-2D في `.github/workflows/hd2d-phantom.yml`.

## ملاحظات

- لا ترفع مفاتيح أو `.env` أو أصول غير مرخّصة.
- كل أصل من خارج المحرك يحتاج سطر ترخيص في `assets/CREDITS.json`.
