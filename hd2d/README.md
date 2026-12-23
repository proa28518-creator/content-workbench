# HD-2D Pipeline — ما تعلمناه من فيلم «الشبح»

هذا الملف يحفظ كل خطوات وحدود ودروس خط الـ HD-2D حتى نستخدمه في أي فيلم جاي.
الفكرة: **Godot 4.8 يرسم الخلفية (الأماكن) ثلاثية الأبعاد فقط**، و**محرك الكارتون الموجود
(`creatorize-pbr-studio`) يرسم الشخصيات بخلفية شفافة**، ثم نركّب الطبقتين + الصوت بـ ffmpeg.
النتيجة النهائية: 1080×1920، 30 إطار/ثانية، ستايل HD-2D (خلفيات 3D + شخصيات كارتون).

---

## 1. النتيجة المرجعية

| الشيء | المسار |
|---|---|
| الفيلم النهائي (55.1 ث · 1653 إطار · 1080×1920 · h264 + AAC) | `out/phantom_hd2d.mp4` |
| النسخة المسطحة القديمة للمقارنة | `out/phantom_short.mp4` |
| ورقة الزمن الكاملة (30 عيّنة) | `out/hd2d_timeline.jpg` |
| اختبار الـ 5 ث المعتمد | `out/hd2d_test.mp4` |

- 27 مشهد · 8 أماكن · 24 شخصية بتصميم جديد · 22 جملة صوت بالكلمات الأصلية.

## 2. الملفات المهمة

| المسار | الوظيفة |
|---|---|
| `godot-hd2d/main.gd` | مشهد Godot كامل: الحارة + 8 مناطق (x = 0, 30, 60, 90, 120, 150, 180, 210) + كاميرا + مؤثرات + إضاءة. |
| `godot-hd2d/project.godot` | إعدادات المشروع (1080×1920، opengl3). |
| `films/phantom-hd2d/camera.json` | 27 مشهد: `{fps:30, duration:55.1, frames:1653, shots:[{t0,t1,keys:[{pos,fov,target}]}]}` — يُنسخ فوق `godot-hd2d/camera.json` عند الرندر. |
| `films/phantom-hd2d/film.json` | فيلم محرك الكارتون: 27 مشهد، `captions:false`، بدون `world/set` (الخلفية تأتي من Godot). |
| `films/phantom-hd2d/cast/*.json` | 24 شخصية بتصميم جديد (`greta_hd.json` → `id:"greta"`، `applicant_hd.json` → `townsperson` ...). |
| `films/phantom-hd2d/hats/fedora.js` | قبعة الفيدورا المضافة لمحرك الكارتون (`fleet/cartoon/engine/hats/fedora.js`). |
| `films/phantom/voice/` | `vo_trimmed.wav` + `words.json` (22 جملة / 143 كلمة) — نفس صوت وكلمات النسخة القديمة. |
| `hd2d/host.html` | صفحة محرك الكارتون الشفافة + التوقيت + **كتابة الكلمات العربية** فوق الفريم (`captions:false` في film.json حتى لا تتكرر). |
| `hd2d/render_shard.mjs` | يرندر طبقة الشخصيات PNG شفافة: `--film --out --workers --shards --shard` أو `--stills=...`. |
| `hd2d/patch_stage.mjs` | يعدّل `cartoon/lib/stage.js` في نسخة المحرك داخل CI ليخرج خلفية شفافة (لا نعدّل مستودع المحرك يدويًا أبدًا). |
| `.github/workflows/hd2d-phantom.yml` | الـ workflow الكامل: plate (8 shards) + chars (20 shards) + merge. |
| `.github/workflows/hd2d-test.yml` | اختبار الـ 5 ث المعتمد (مرجع سريع للإعداد). |

## 3. قواعد العالم والإحداثيات

- المحور +Y فوق، الأرض عند y=0. الكاميرا تنظر نحو `-Z`.
- كل منطقة (set) عند `x = 0, 30, 60, ..., 210`، والكاميرا بتتحرك في `x` بينهم (لعبة `at:[x,z]` في film.json لم تتغير عن الفيلم القديم).
- الجدار الخلفي عند `z ≈ -4.5` (غير مُزاح مع x — كل منطقة لها جدارها الخاص في نطاق x بتاعها).
- مشهد 1–2: الحارة (x≈0)، 3–5: منطقة 30، 6–8: 60، 9–10: 90، 11–12: 120، 13–16: 150، 17–21: 180، 22–27: 210.

## 4. خطوات الرندر (يدويًا / مرجع)

### 4.1 خلفية Godot (على Linux x86_64 — لا تعمل محليًا على الموبايل)
```bash
# Godot 4.8 مستقر + برامج الرسم البرمجية
curl -fL -o godot.zip https://github.com/godotengine/godot/releases/download/4.8-stable/Godot_v4.8-stable_linux.x86_64.zip
unzip -q -o godot.zip && mv Godot_v4.8-stable_linux.x86_64 godot && chmod +x godot
sudo apt-get install -y xvfb libgl1-mesa-dri libglx-mesa0 libegl-mesa0 mesa-utils fonts-dejavu-core
cp /usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf godot-hd2d/
cp films/phantom-hd2d/camera.json godot-hd2d/camera.json

# شارد من 207 إطار (8 شاردات = 1653 إطار):
T0=... COUNT=207
TEST_START="$T0" LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe \
  xvfb-run -a -s "-screen 0 1280x1024x24" \
  ./godot --path godot-hd2d --rendering-driver opengl3 \
    --resolution 1080x1920 \
    --write-movie "$PWD/out/plate/local/plate.png" \
    --fixed-fps 30 --quit-after "$COUNT"
# Godot يرقّم من plate00000000.png محليًا → أعد التسمية إلى الفريم العام plate%08d.png (بداية الشارد + الرقم).
```

### 4.2 طبقة الشخصيات الشفافة (20 شارد متداخلة)
داخل نسخة `fleet` (clone من `creatorize-pbr-studio`):
```bash
mkdir -p fleet/cast fleet/voice
cp films/phantom-hd2d/film.json fleet/film.json
cp films/phantom-hd2d/camera.json fleet/camera.json
cp films/phantom-hd2d/cast/*.json fleet/cast/
cp films/phantom-hd2d/hats/fedora.js fleet/cartoon/engine/hats/fedora.js
cp films/phantom/voice/vo_trimmed.wav fleet/voice/
cp films/phantom/voice/words.json fleet/voice/
cp -r hd2d fleet/hd2d
node hd2d/patch_stage.mjs
CZ_BROWSER=<chrome> node hd2d/render_shard.mjs --film=film.json --out=../out/chars --workers=2 --shards=20 --shard=i
# ينتج f_%05d.png (خلفية شفافة + الشخصية + الكتابة العربية).
```

### 4.3 الدمج
```bash
# محرك الكارتون يطلع 1661 إطار (55.37 ث) بينما لوحة Godot 1653 إطار (55.1 ث) → نقص آخر الإطارات:
for f in $(ls out/chars/f_*.png | tail -n +1654); do rm -f "$f"; done

ffmpeg -y -framerate 30 -i out/plate/plate%08d.png -framerate 30 -i out/chars/f_%05d.png \
  -i films/phantom/voice/vo_trimmed.wav \
  -filter_complex "[0:v][1:v]overlay=format=auto,format=yuv420p[v]" \
  -map "[v]" -map 2:a -c:v libx264 -preset slow -crf 16 -pix_fmt yuv420p \
  -c:a aac -b:a 192k -shortest -movflags +faststart out/phantom_hd2d.mp4
```

### 4.4 الـ workflow على GitHub Actions
تشغيل: `gh workflow run hd2d-phantom.yml --ref master` (≈ 4–7 دقائق).
- `plate` × 8 (كل واحد 207 إطار، timeout 45 د) → يرفع `plate-0..7`.
- `chars` × 20 → يرفع `chars-0..19`.
- `merge` (يحتاج الاثنين): يثبّت ffmpeg بـ apt، ينزّل الـ artifacts بـ `path: out` + `merge-multiple: true`، يقص الـ chars، **يتأكد أن 1653 + 1653 موجودين بما فيهم آخر إطار**، يرمّز الفيديو، يعمل أوراق QA (`out/sheets/{timeline,plate,chars,shots_1/7/13/19/25}.jpg`) و`out/keys/shot_01..27.jpg`، ثم يرفع artifact واحد `phantom-hd2d`.

تنزيل الناتج محليًا:
```bash
TOKEN=$(gh auth token)
curl -sL -H "Authorization: Bearer $TOKEN" -o a.zip \
  "https://api.github.com/repos/proa28518-creator/content-workbench/actions/artifacts/<ID>/zip"
unzip -q -o a.zip -d out/runN
```

## 5. الدروس والمزالق (كل واحدة حصلت فعلًا)

1. **لا يوجد رندر محلي**: الموبايل aarch64 ولا يوجد Godot، وWebGL في كروم الموبايل غير صالح. الحل الوحيد: GitHub Actions (لينكس x86_64) مع OpenGL برمجي (`LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe`) + `xvfb-run`.
2. **تنزيل Godot يعلق أحيانًا** → استخدم حلقة curl + `unzip -tq` للتحقق وإعادة المحاولة حتى 6 مرات (كان سبب فشل shard 7 في أول dry run).
3. **artifacts بالـ `merge-multiple`**: لأن جذر الـ upload هو `out/`، لازم `path: out` وقت التنزيل حتى تستقر في `out/plate` و`out/chars` (بدونها تروح لأماكن متداخلة).
4. **ffmpeg غير مثبّت افتراضيًا في job الـ merge** → `sudo apt-get install -y ffmpeg`.
5. **عدد الإطارات مختلف**: محرك الكارتون 1661 إطار، Godot 1653 → نقص آخر 8 إطارات ونتحقق بـ اختبار صارم قبل الـ encode.
6. **الاختبار السريع بدون رندر كامل**: شغّل Godot لعدد قليل من الإطارات (`--quit-after COUNT`) أو استخدم `--stills=...` لمحرك الكارتون لفحص لحظات محددة.
7. **`seek` خارج الإطارات المتاحة يجمّد آخر صورة**: في dry run ناقص، المفاتيح 25–27 طلعت بخلفية مجمّدة — لا تحكم على مشهد من صورة لم تُرندر فعليًا.
8. **contrib `path` في artifact**: دائمًا ارفع logs وملفات QA في نفس الـ artifact لتشخيص أي فشل من الجهاز من غير إعادة تشغيل.
9. **التسمية العربية/الألمانية**: الخط DejaVu Sans Bold يُنسخ داخل `godot-hd2d/` وقت CI (`fonts/dejavu-core`). النصوص على الجدران هي `Label3D` بترتيب من فوق الطبقة اللوحية (`z` أقل من الجدار). اختبر القراءة من صورة key وليس من الكود.

## 6. دروس التصميم البصري (ما يبدو احترافيًا)

- **لوحات العناوين (اللافتات) يجب أن تبقى كاملة داخل الكادر في كل اللقطات**: احسب نطاق x الظاهر على الجدار لكل مشهد (الكاميرا + fov) وضع اللافتة في تقاطع النطاقات، أو صغّرها. لافتة مقصوصة في منتصف كلمة تبدو خطأ.
- **في الشبح**:
  - منطقة 30: لافتة «3 COUNTRIES» نُقلت لـ x=31.25 وعرض 2.3 (كانت في المنتصف وتُقص في مشهد 3/4).
  - منطقة 180: لافتة «STERIL-LABOR» عند 181.0 بعرض 4.2، وبوستر «BAUMWOLLE-TUPFER» عند 180.05 بعرض 3.8، ونص العنوان font 35 حتى لا يغطيه طرف المسحة العملاقة (x≈181.3 عند y≈4.3). شارة STERILE شمال أعلى البوستر.
  - منطقة 210: لافتة «SWAB PACKING» وبوستر التعبئة انتقلوا لعمود واحد عند x=211.18 (العنوان font 34، الخطوات الثلاث 0.49 عرض، المرايا/اللمبات على 209.2 و213.0) حتى لا تُقص في مشاهد 22–27.
- **الشخصيات**: كل شخصية لازم تختلف في الخلفية (الملامح/اللون/العمر) + الهدوم + الإكسسوار (قبعة/نضارة/طرحة/دقن) — لا تعتمد على إعادة نفس القالب. قبعة الفيدورا ثبّتت هوية المفتش.
- **الاضاءة**: تباين دافئ/بارد لكل منطقة (حارة ليلية نيون، مختبر أزرق، معمل معقّم سماوي، إلخ) + halos نابضة + بخار/غبار + ظلال ملامسة.
- **الكتابة على الجدران** بالألمانية للعوالم الأوروبية + الإنجليزية للعناوين الرئيسية، والكابشن بالعربية في المنتصف السفلي.
- **التكوين 9:16**: الشخصيات عادة في النصف السفلي (رأس عند 45–55% من فوق) واللافتات في الأعلى — اختبر أن الرأس لا يغطي كلمة مهمة في اللافتة.
- **اعتماد المستخدم**: النسخة v4 (مفتش فيدورا + زعيم بدقن وبدلة عاجية في حارة ليلية) هي الستايل المعتمد لبقية الفيلم.

## 7. سير العمل المقترح لأي فيلم HD-2D جديد

1. جهّز `films/<new>/film.json` (بدون set) + `camera.json` + `cast/*.json` + الصوت.
2. عدّل `godot-hd2d/main.gd` (مناطق جديدة على x = 30k، انسخ نمط `_build_zone_xx`).
3. اختبار: انسخ `hd2d-phantom.yml` وعدّل `TOTAL_FRAMES`, `film.json`, `vocals`, مسارات القص.
4. شغّل → نزّل artifact → راجع `sheets/timeline.jpg` + `keys/shot_xx.jpg` (بالذات أول وآخر لقطة لكل منطقة).
5. لو فيه لافتة مقصوصة أو تعارض: صحّح إحداثياتها في `main.gd`، اعمل commit/push، أعد التشغيل (≈ 5 دقائق).
6. انسخ الناتج إلى `out/phantom_hd2d.mp4` واحتفظ بأوراق QA، ثم نظّف `out/run*` (كل واحد ~100MB).
