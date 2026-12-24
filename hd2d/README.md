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

---

## 8. قواعد الكاميرا وأنواع الحركات (Creatorize)

### 8.1 قواعد الحركة في Creatorize Style Kit (`stylekit/docs/NO_SLOP.md` §4 و`CHECKS.md`)
- **C1 — Easy in/out**: كل حركة تبدأ وتنتهي بهدوء (`smoothstep` / `easeInOutCubic` / `erf` / damped spring). ممنوع بداية خطية أو قطع مفاجئ.
- **C2 — أقل مدة للحركة**: الدفع للأمام (push-in / dolly) **≥ 2.5 ث** · الدورة (orbit) **≥ 4 ث** · ثبات (hold) **≥ 1.5 ث** قبل وبعد أي حركة كبيرة. (الانتقالات ثنائية الأبعاد لها أزمنتها المعتمدة: whip ≥ 0.7 ث، reframe ≥ 1.2 ث.)
- **C3 — السرعة**: ≤ 0.25 × مسافة الموضوع في الثانية · ≤ 20°/ث في الدوران · ≤ 8°/ث في اللقطة القريبة (close-up).
- **C4 — نعومة التسارع**: لا تغيير في السرعة > 50% من الذروة خلال 0.2 ث إلا عند نهايات الحركة المهدّأة؛ ولا قفزة بين إطارين > 3× الوسيط.
- **C5 — حركة واحدة متصلة في اللقطة**: حركة واحدة (أو ثبات ثم حركة)، ممنوع حركتان بينهما توقف ميت.
- **C6 — لا اهتزاز**: الكاميرا المحمولة باليد مسموحة فقط كاختيار معلن: ≤ 0.3° و< 1.5 هرتز، ولا شيء يهتز وهو ساكن.
- **ABRUPT** (فشل تلقائي في `CHECKS.md`): «الكاميرا تبدأ أو تقف أو تقفز بعنف» ⇐ الحل: ease من سكون لسكون خلال **≥ 1.5 ث** (والدفع ≥ 2.5 ث)، أو قطع (cut).
- **ثبات النص**: كل نص يبقى **≥ 1.5 ث** بعد اكتماله (+ 0.3 ث لكل كلمة فوق 5 كلمات).
- **إيقاع القطع**: إرشاد الـ lowpoly: 24–33 قطعة/دقيقة. وصفة «Dread Cuts» في المحرك: قطع حاد عند بداية جملة أو فعل كل **1.2–3.5 ث**، بدون زاويتين متشابهتين وراء بعض، عدسة fov 26–32، وكل لقطة تتحرك (دفع 10–15% أو دوران 10–15°)، وroll 2–5° بيتغير جهته، والسكون التام فقط في الصمت.
- **قاعدة قانون 9 في محرك الكارتون**: الكاميرا «تقف» (park) وقت الحركات الجسدية الكبيرة (نطة، قبضة، رشفة) ثم تكمل.
- ملاحظة: رقم **1.5 ث** في Creatorize هو **أقل مدة مسموحة للحركة** (والدفع 2.5 ث)، وليس «تغيير الكاميرا كل 1.5 ث».

### 8.2 أنواع حركات الكاميرا في محرك الكارتون (`cartoon/engine/camera_moves.js`)
دوال نقية `shot(t) -> { pos, target, fov }`:
- `park(pos, target, fov)` — ثبات تام.
- `push({from, to, t0, t1, ease})` — دفع/انتقال بين وضعين (الافتراضي `outCubic`، وهو الحركة الافتراضية للمحرك).
- `pushIn(shot, {factor, t0, t1, ease})` — دفع للأمام بعامل تقريب (2 = ضعف القرب).
- `orbit(center, {az0, az1, el, dist, t0, t1, facing, fov, ease, height})` — دورة حول الموضوع (الافتراضي `twoHump` يقف عند المواجهة).
- `follow(subject, {offset, lag, fov, lookOffset, samples, jumps})` — يتبع موضوعًا متحركًا بتأخير `lag` ث (مع `jumps` لتغييرات المكان المفاجئة).
- `cut([{t, shot, dissolve}])` — قطع حاد (نادر) أو تلاشي `dissolve` (mix 0..1).
- `chain([{t, shot}])` — حركات متصلة كل قطعة تبدأ من حيث انتهت السابقة.
- `autoPark(shot, parks)` — تجميد زمن الكاميرا وقت الحركات الكبيرة.
- `path(keys)` — كاميرا واحدة مستمرة عبر عدة مفاتيح `{t, pos, target, fov, roll, shake, walk, stop}` (منحنى أحادي بلا تجاوز؛ `stop:true` = سرعة صفر عند المفتاح).
- `frameInfo(shot)` — يحسب `dist, az, el`.

استخدام المحرك: «الكاميرا نادرًا ما تسكن (4.5% من الإطارات فقط)، تقف وقت الحركة الجسدية الكبيرة، وتقف بقوة (hard stop) بعد الـ whip؛ اللقطات تتصل بحركات متصلة أو dissolves والقطع الحاد نادر.»

### 8.3 الحركات المتاحة في Cartoon Studio (بيانات الفيلم العادي `film.json`)
- **Camera moves (14)**: `push, pull, orbit, orbit-back, slide, slide-back, rise, drop, drift, out, in, low, high, follow`
- **Camera sizes (5)**: `wide, full, medium, close, detail` (+ `focus`: شخصية أو شيء أو `all`)
- **Scene changes (12)**: `whip, whip-back, whip-up, whip-down, dive, passer, smoke, flash, fade, slow-fade, dark, cut`
- صيغة: `"camera": {"move": "push", "size": "medium"}`, أو متعدد: `{"move", "size", "focus", "then": [{"on": "word", "size": "close", "focus": "sam"}]}`.

### 8.4 أنواع كاميرا المحركات/القواعد الأخرى في الـ Style Kit
- **lowpoly (`lib/camera.js` — `cameraRig`) 14 نوعًا**: `push, drift, orbit, dutch, low, high, face, insert, pov, topdown, track, pull, follow` (+ مفاتيح؛ لكل نوع عدسة `baseFov` وإطار `fill`؛ الكاميرا دائمًا تتحرك).
- انتقالات lowpoly: `cut, push, push-*, blinds, flash, mosaic, black, dissolve, ghost` + أوضاع split 7–9 (الفلاشات ≤ 70% أبيض).
- **recon (`S.cameraRig`) 6 أنواع**: `push, drift, arc, crane, rack, hold`. انتقالاته (`TRANS_KINDS`): `cut, dip, dissolve, flash, glitch, black, iris`.
- **collage**: انتقالات بأزمنة ثابتة `TRANS_DUR`: whip 0.85 ث · slide 1.3 ث · move 1.6 ث · push 1.3 ث · pull 2.6 ث.
- **starter**: إحساس الكاميرا عبر `push 0.04`, `punch 0.02`.

### 8.5 تطبيقها على فيلم «الشبح» (المعيار الحالي)
- 27 لقطة في 55.1 ث: المتوسط **2.04 ث**، أقصر 0.78 ث (مشهد 3)، أطول 3.44 ث (مشهد 14)، و3 لقطات تحت 1.5 ث (3، 4، 7).
- للتوافق الصارم مع C2: تُمد/تُحوَّل اللقطات الثلاث إلى ≥ 1.5 ث (أو قطع ثابت بدون حركة داخلية)، وأي push داخل لقطة يبقى ≥ 2.5 ث.

> ملاحظة على الرقم **52**: في Creatorize PBR Studio الرقم 52 يخص **«52+ character specs»**، وفي Cartoon Studio **«52 places»** (أماكن) — لا يوجد كتالوغ باسم «52 كاميرا»؛ الكاميرات هي المذكورة أعلاه (14 حركة في كل محرك من المحركين + presets القواعد).

## 9. أدوات جديدة (جاهزة للاستخدام)

| الملف | الاستخدام |
|---|---|
| `.github/workflows/hd2d-film.yml` | **قالب فيلم HD-2D عام**: `film`, `total_frames`, `voice_wav`, `voice_words`, `out_name`, `plate_per_shard`, `plate_shards`, `chars_shards` — نفس خط أنابيب «الشبح» لكن بدون مسارات مثبتة. |
| `.github/workflows/hd2d-preview.yml` | **معاينة سريعة**: `shots: 5` أو `shots: 1,13,27` أو `times: 12.5,44.0` → يرندر لقطة (لوحة Godot + شخصيات + كابشن) لكل وقت في 2–3 دقائق بدون الفيلم كله. |
| `hd2d/STYLE.md` | **دليل الستايل البصري**: الألوان والإضاءة لكل منطقة، الخطوط وأحجامها، تصميم الشخصيات، الكابشن، وقائمة QA قبل التسليم. |
| `Cartoon Studio/My Cartoons/الشبح - HD-2D/` | أرشيف الفيلم النهائي + ستوري بورد اللقطات لفتحه من التطبيق. |

### 9.1 اختبار القالب (Regression test)
فيلم اختبار صغير جاهز داخل الريبو: `films/hd2d-template-test/` (3 لقطات · 5.8 ث · 174 إطار · منطقتا الحارة وDNA-LABOR)
لتجربة أي تعديل على القالب بسرعة قبل فيلم كامل:

```
gh workflow run hd2d-film.yml \
  -f film=hd2d-template-test -f total_frames=174 -f out_name=hd2d_template_test \
  -f plate_per_shard=59 -f plate_shards=3 -f chars_shards=4
```

آخر تشغيل تحقق: **success** — 174 إطار، 27 ميجا؟ لا: ~7.6 MB، 3 مفاتيح لقطات، وأوراق مراجعة بدون مربعات سودا.

## 10. فيلم «بنطلونات انفجرت» (ثاني فيلم HD-2D — 2026-12)

- النهائي: `out/pants_hd2d.mp4` (60.56 ث · 1829 إطار · 1080×1920 · h264 + AAC) — مؤرشف في `Cartoon Studio/My Cartoons/بنطلونات انفجرت/`.
- المشروع: `films/pants-hd2d/` (34 لقطة، 5 شخصيات، 14 ممثل) + `godot-pants/` (7 مناطق: 240 صالة، 270 ساحة الغسيل، 300 المرعى، 330 اللبن، 360 المكتب، 390 حقل الرش، 420 الدكان) + سكربتات `.github/workflows/hd2d-pants*.yml`.
- دروس جديدة:
  - **الكاميرا على الممثلين الحاضرين في المكان كله**: تُحسب من `cast[k].at` لكل الموجودين في المنطقة (مش المتكلم بس) — ده اللي منع قصّ الجار/التاجر/الزوجة في حافة الكادر.
  - **حافة الكادر 9:16**: العرض المرئي ≈ 0.55 × المسافة × tan(fov/2) — ضع اللافتات والأدوات داخل ±0.5 × نصف العرض عند الحيطة.
  - **Label3D جوّه الحيطة مش بيبان**: حيطة الغرفة سمكها 0.12 عند `ROOM_ZB`، فلازم النص عند `ROOM_ZB + 0.16` على الأقل، والارتفاع الحقيقي للحرف = `font_size × pixel_size` (خليه ≥ 0.25 م للافتات الكبيرة).
  - **التلال**: `SphereMesh` مفلطح (`scale.y = h/(2r)`, `scale.z = 0.55`) بدل `CylinderMesh` بـ 3–8 أضلاع (اللي كانت بتطلع أهرامات).
  - **الخلفيات الخارجية**: كاميرا على 3.2 م وتصويب لأسفل 8° (الهدف `ty = cy − tan(8°)(cz−tz)`) — الأفق عند ثلث الكادر مش نصه.
  - **استخراج key frames**: ffmpeg أحياناً يفشل في `-ss` واحد؛ الـworkflow بيجرّب أوقات بديلة ويملأ أي لقطة ناقصة من جارتها قبل تجميع الأوراق.
  - **`-shortest` مع الصوت**: الفيلم بيتقصّ على طول الصوت (60.56 مش 60.96) — طبيعي، بس اعرف إن آخر 0.4 ث من اللقطة الأخيرة مش هتظهر.

### نسخة v3 (56 لقطة) — دروس إضافية
- **الكابشن**: `hd2d/host.html` بقى عند `H * 0.855` بحجم `W * 0.104` — تحت الأرجل/على الأرضية بدل 0.70 اللي كان بيغطي الإيماءات.
- **السما الخارجية**: جدار واحد unshaded بتدرّج محسوب بالارتفاع العالمي (y) بدل طبقات — مفيش أي خط/فاصل؛ وعرض 46 بس لكل منطقة عشان مناطق الحقول (390/450) ما تغطّيش على بعض.
- **جودة**: `msaa_3d=2` (4x) في `godot-pants/project.godot`.
- **`_load_camera`**: لازم `var data = JSON.parse_string(...)` بدون `:=` (تحذير Variant يُعامَل كخطأ في GDScript).
- **مؤثرات خلف طبقة الشخصيات**: أي هالة/لهب في طبق Godot بيتغطى لو الشخصية فوقه — حطّ اللهب/الدخان/البخار كأعمدة puffs جانبية وفوق الرأس (`_puffs`, `_flame`) مش في نص الجسم.
- **جدول الإخراج**: `films/pants-hd2d/story.py` هو مصدر الحقيقة للقطعات (56 لقطة) → يولّد `camera.json` + `film.json`.

### v4 — تصميم صوت من بنك `cartoon-core-bundle` (2026-12-24)
- الباندل: `/data/user/0/ai.antigem/files/home/projects/cartoon-core-bundle/` (`01-rules/cartoon-backup/extracted/`: محرك الكارتون، `proplib` 656 بروب، `sfx/lib/earshot` 505 + `lowpoly/library/sfx` 322 مؤثر، `stylekit`, `skill/cartoon-shorts`).
- `films/pants-hd2d/sfx_mix.py`: 115 حدث صوتي (بدون Voice-over) × أوقات الـ56 لقطة → `voice/mix_vo_sfx.wav` (‎-16.2 LUFS، true peak ‎-0.1) — هو الافتراضي في `voice_wav` للـworkflows.
- ريسر 2.20 ث من earshot يبدأ 47.00 وينتهي على الانفجار 49.20؛ بوم + سب-دروب + هيت + قصاصات في 49.20.
- للـremux بدون رندر: `ffmpeg -i video.mp4 -i voice/mix_vo_sfx.wav -map 0:v -map 1:a -c:v copy -c:a aac -b:a 192k -shortest out.mp4`.
- `ffmpeg 9.1` على الجهاز: مفيش `-filter_complex_script` → استخدم `-filter_complex "$(cat file)"`.
- تراخيص: earshot (MIT, Leon Lin) وlowpoly sfx (CC0).

### v4 — بروبس `proplib` + بوست-بروسيس (2026-12-24)
- 22 بروب webp من `proplib/sprites` اتحوّلوا PNG (حد أقصى 640px) في `godot-pants/props/` — الـworkflow بيبعت `godot-pants/` كله للـGodot.
- `_sprite()` في `zones_pants.gd`: `Sprite3D` billboard بإضاءة unshaded، طوله بالمتر، قاعدته على الأرض (`base_y`) — استُبدلت بيه الشجر/الشجيرات/أكوام القش في المرعى والحقل، الدجاج والأكياس والعربة في الساحة، اللبن/البراميل/الساعة في المخزن والدكان، والنباتات في الصالة والمكتب. زهور الرجورت البطولية في المرعى بقت شجيرات gorse صفراء (جيلين: الأول يختفي 51.55 والثاني يظهر للختام).
- `_build_post()` / `_apply_post(px)`: CanvasLayer فوق الطبق — `ColorRect` ضرب (multiply) بتلوين دافي/بارد لكل منطقة حسب `x` + فينييت ناعم (`_vig_tex` 256×256).
- `_motes()`: ذرات غبار/ pollen متوهجة (additive billboard) عائمة في كل مكان، بتتحرك مع `dust_nodes`.
- **تنبيه `add_child` مزدوج**: في GDScript كان في `ERROR: Can't add child ... already has a parent` من عقد `_cow_3d`/عربة قديمة — أي `Node3D` بيتعمل `add_child(self)` جوه helper مش يتضاف تاني لـ rack/parent. اتصلحت و`grep -c ERROR` في لوج اللقطة بقى 0.
- لقطات المعاينة: `gh workflow run hd2d-pants-preview.yml -f shots=17,18,22,29,31,34,53,55,56` ثم نزّل `hd2d-preview`.
- النتيجة النهائية: `out/final7/pants_hd2d.mp4` (62.1 MB، 60.56 ث، 1829 إطار، 1080×1920، h264 + AAC 24 kHz mono، ‎-16.2 LUFS) — الأرشيف اتحدّث في `Cartoon Studio/My Cartoons/بنطلونات انفجرت/`.
